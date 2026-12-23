cmake_minimum_required(VERSION 3.21)
project(RefrigeratorManager VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

if(EXISTS "D:/Qt/6.8.3/msvc2022_64")
    list(APPEND CMAKE_PREFIX_PATH "D:/Qt/6.8.3/msvc2022_64")
endif()
find_package(Qt6 REQUIRED COMPONENTS Core Widgets)
qt_add_executable(RefrigeratorManager WIN32
    main.cpp
    ui/main_window.h
    ui/main_window.cpp
)
target_link_libraries(RefrigeratorManager PRIVATE Qt6::Core Qt6::Widgets)
if(MSVC)
    target_compile_options(RefrigeratorManager PRIVATE /utf-8)
    add_custom_command(TARGET RefrigeratorManager POST_BUILD
        COMMAND "$<TARGET_FILE_DIR:Qt6::Core>/windeployqt.exe"
            --no-translations --no-compiler-runtime "$<TARGET_FILE:RefrigeratorManager>"
        VERBATIM)
endif()

