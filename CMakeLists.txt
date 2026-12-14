cmake_minimum_required(VERSION 3.16)

project(ROMS VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql PrintSupport)

qt_standard_project_setup()

set(PROJECT_SOURCES
    src/main.cpp

    # Database
    src/database/DatabaseManager.h
    src/database/DatabaseManager.cpp

    # Models
    src/models/User.h
    src/models/MenuItem.h
    src/models/InventoryItem.h
    src/models/Employee.h
    src/models/SaleRecord.h

    # UI
    src/ui/StyleSheet.h
    src/ui/ImageLoader.h
    src/ui/LoginDialog.h
    src/ui/LoginDialog.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/DashboardWidget.h
    src/ui/DashboardWidget.cpp
    src/ui/MenuWidget.h
    src/ui/MenuWidget.cpp
    src/ui/BillingWidget.h
    src/ui/BillingWidget.cpp
    src/ui/InventoryWidget.h
    src/ui/InventoryWidget.cpp
    src/ui/EmployeeWidget.h
    src/ui/EmployeeWidget.cpp
)

if(WIN32)
    list(APPEND PROJECT_SOURCES assets/roms.rc)
endif()

qt_add_executable(ROMS
    MANUAL_FINALIZATION
    ${PROJECT_SOURCES}
)

target_include_directories(ROMS PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_link_libraries(ROMS PRIVATE
    Qt6::Widgets
    Qt6::Sql
    Qt6::PrintSupport
)

if(WIN32)
    target_link_libraries(ROMS PRIVATE gdiplus)
endif()

set_target_properties(ROMS PROPERTIES
    WIN32_EXECUTABLE TRUE
)

qt_finalize_executable(ROMS)

# Automatically deploy Qt runtime DLLs, SQLite driver, PrintSupport & image plugins
if(WIN32 AND TARGET Qt6::windeployqt)
    add_custom_command(TARGET ROMS POST_BUILD
        COMMAND "$<TARGET_FILE:Qt6::windeployqt>"
                --release
                --compiler-runtime
                --no-translations
                --no-system-d3d-compiler
                --no-opengl-sw
                "$<TARGET_FILE:ROMS>"
        COMMENT "Deploying standalone Qt Release runtime, SQLite driver, and plugins..."
    )
endif()