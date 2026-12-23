#include "data_manager.h"
#include "inventory_json.h"
#include <QDir>
#include <QFileInfo>
#include <QLockFile>
#include <QStandardPaths>
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace fs = std::filesystem;

namespace {
QByteArray readBytes(const fs::path& path)
{
    if (!fs::exists(path))
        return {}; // null 表示文件不存在，空文件仍需报错
    std::ifstream input;
    input.exceptions(std::ios::failbit | std::ios::badbit);
    input.open(path, std::ios::binary | std::ios::ate);
    const std::streamoff length = input.tellg();
    if (length <= 0 || length > QByteArray::maxSize())
        throw std::runtime_error("文件为空或长度无效");
    QByteArray bytes(length, Qt::Uninitialized);
    input.seekg(0);
    input.read(bytes.data(), length);
    return bytes;
}

void replaceFile(const fs::path& target, const QByteArray& bytes)
{
    auto temp = target;
    temp += "." + QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString() + ".tmp";
    try {
        std::ofstream output;
        output.exceptions(std::ios::failbit | std::ios::badbit);
        output.open(temp, std::ios::binary | std::ios::trunc);
        output.write(bytes.constData(), bytes.size());
        output.flush();
        output.close();
        fs::rename(temp, target);
    } catch (...) {
        std::error_code ignored;
        fs::remove(temp, ignored);
        throw;
    }
}
}

QString DataManager::defaultPath()
{
    auto dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dir.isEmpty())
        throw std::runtime_error("无法定位应用数据目录");
    return QDir(dir).filePath("refrigerator.json");
}

DataManager::DataManager(QString path) : path_(QFileInfo(path).absoluteFilePath())
{
    try {
        original_ = readBytes(QFileInfo(path_).filesystemFilePath());
        state_ = original_.isNull() ? std::make_unique<InventoryState>() : InventoryJson::decode(original_);
    } catch (const std::exception& ex) {
        throw std::runtime_error(path_.toStdString() + "\n" + ex.what());
    }
}

void DataManager::update(const std::function<void(InventoryState&)>& change)
{
    // 通过同一套反序列化规则创建副本并校验修改后的完整快照。
    auto draft = InventoryJson::decode(InventoryJson::encode(*state_));
    change(*draft);
    auto bytes = InventoryJson::encode(*draft);
    auto checked = InventoryJson::decode(bytes);

    const auto target = QFileInfo(path_).filesystemFilePath();
    fs::create_directories(target.parent_path());
    QLockFile lock(path_ + ".lock");
    if (!lock.tryLock(0))
        throw std::runtime_error("无法锁定库存文件，请检查写入权限或稍后重试");
    if (readBytes(target) != original_)
        throw std::runtime_error("库存文件已被其他程序修改，请重新加载后再试");
    replaceFile(target, bytes);
    original_.swap(bytes);
    state_.swap(checked);
}
