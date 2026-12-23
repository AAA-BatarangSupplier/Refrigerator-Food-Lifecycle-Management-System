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
add_library(food_models STATIC
    models/custom_period_item.cpp
    models/custom_period_item.h
    models/date_rules.h
    models/food_item.cpp
    models/food_item.h
    models/homemade_cooked_item.cpp
    models/homemade_cooked_item.h
    models/opened_packaged_item.cpp
    models/opened_packaged_item.h
    models/package_expiry.cpp
    models/package_expiry.h
    models/periodic_reminder_item.cpp
    models/periodic_reminder_item.h
    models/reminder_plan.h
    models/sealed_packaged_item.cpp
    models/sealed_packaged_item.h
)
target_include_directories(food_models PUBLIC models)
target_link_libraries(food_models PUBLIC Qt6::Core)
if(MSVC)
    target_compile_options(food_models PUBLIC /utf-8)
endif()

add_library(inventory STATIC
    services/alert_manager.h
    services/alert_manager.cpp
    services/priority_engine.h
    services/priority_engine.cpp
    services/reminder_manager.h
    services/reminder_manager.cpp
    services/refrigerator.cpp
    services/refrigerator.h
)
target_include_directories(inventory PUBLIC services)
target_link_libraries(inventory PUBLIC food_models)

add_library(storage STATIC
    services/tag_manager.h
    services/tag_manager.cpp
    storage/data_manager.cpp
    storage/data_manager.h
    storage/inventory_json.cpp
    storage/inventory_json.h
)
target_include_directories(storage PUBLIC storage)
target_link_libraries(storage PUBLIC inventory)

add_library(food_ui STATIC
    ui/theme.h
    ui/theme.cpp
    ui/inventory_overview.h
    ui/inventory_overview.cpp
    ui/main_window.h
    ui/dialogs/tag_manager_dialog.h
    ui/dialogs/tag_manager_dialog.cpp
    ui/main_window.cpp
    ui/reminder_center_page.h
    ui/reminder_center_page.cpp
    ui/dialogs/batch_dialog.h
    ui/dialogs/batch_dialog.cpp
    ui/dialogs/delete_dialog.h
    ui/dialogs/delete_dialog.cpp
    ui/dialogs/open_package_dialog.h
    ui/dialogs/open_package_dialog.cpp
    ui/dialogs/food_form_dialog.h
    ui/dialogs/food_form_dialog.cpp
)
target_link_libraries(food_ui PUBLIC storage Qt6::Widgets)
target_include_directories(food_ui PUBLIC ui)

include(CTest)
if(BUILD_TESTING)
    add_executable(food_tests tests/food_tests.cpp)
    target_link_libraries(food_tests PRIVATE food_models)
    add_test(NAME food_models COMMAND food_tests)
    add_executable(refrigerator_tests tests/refrigerator_tests.cpp)
    target_link_libraries(refrigerator_tests PRIVATE inventory)
    add_test(NAME refrigerator COMMAND refrigerator_tests)
    add_executable(storage_tests tests/storage_tests.cpp)
    target_link_libraries(storage_tests PRIVATE storage)
    add_test(NAME storage_roundtrip COMMAND storage_tests)
    add_executable(food_form_tests tests/food_form_tests.cpp)
    target_link_libraries(food_form_tests PRIVATE food_ui)
    add_test(NAME food_form COMMAND food_form_tests)
    add_executable(batch_dialog_tests tests/batch_dialog_tests.cpp)
    target_link_libraries(batch_dialog_tests PRIVATE food_ui)
    add_test(NAME batch_dialogs COMMAND batch_dialog_tests)
    add_executable(reminder_tests tests/reminder_tests.cpp)
    target_link_libraries(reminder_tests PRIVATE food_ui)
    add_test(NAME reminders COMMAND reminder_tests)
    add_executable(tag_tests tests/tag_tests.cpp)
    target_link_libraries(tag_tests PRIVATE food_ui)
    add_test(NAME tags_and_filters COMMAND tag_tests)
    set_tests_properties(food_form batch_dialogs reminders tags_and_filters PROPERTIES TIMEOUT 30
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=$<TARGET_FILE_DIR:Qt6::Core>/../plugins;PATH=$<TARGET_FILE_DIR:Qt6::Core>")
    set_tests_properties(food_models refrigerator storage_roundtrip PROPERTIES
        ENVIRONMENT "PATH=$<TARGET_FILE_DIR:Qt6::Core>")
endif()

qt_add_executable(RefrigeratorManager WIN32 main.cpp)
target_link_libraries(RefrigeratorManager PRIVATE food_ui)
if(MSVC)
    target_compile_options(RefrigeratorManager PRIVATE /utf-8)
    add_custom_command(TARGET RefrigeratorManager POST_BUILD
        COMMAND "$<TARGET_FILE_DIR:Qt6::Core>/windeployqt.exe"
            --no-translations --no-compiler-runtime "$<TARGET_FILE:RefrigeratorManager>"
        VERBATIM)
endif()
