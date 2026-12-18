cmake_minimum_required(VERSION 3.19)
project(EasyTrade LANGUAGES CXX)

# Включаем использование RPATH для установленных бинарников
set(CMAKE_BUILD_WITH_INSTALL_RPATH TRUE)
# Указываем искать библиотеки в папке с исполняемым файлом
set(CMAKE_INSTALL_RPATH "$ORIGIN")

# cmake --build . --target clean

#set(CMAKE_BUILD_TYPE Release)
set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

set(SOURCE_DIR "${CMAKE_SOURCE_DIR}/src")
set(RESOURCE_DIR "${CMAKE_SOURCE_DIR}/res")
set(QML_MODULES "${CMAKE_BINARY_DIR}/qml_modules")
set(QML_IMPORT_PATH "${QML_MODULES}" CACHE STRING "Extra QML Import Paths" FORCE)

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Qml
    Network
    Charts
    WebSockets
    Sql
    Quick
    Xml
)

find_package(Qt6Keychain REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(LUA54 REQUIRED IMPORTED_TARGET lua5.4)
find_package(sol2 REQUIRED)

qt_standard_project_setup()

file(GLOB_RECURSE MY_SOURCES CONFIGURE_DEPENDS RELATIVE ${CMAKE_SOURCE_DIR}
    "${SOURCE_DIR}/*.cpp"
    "${SOURCE_DIR}/*.c"
)

file(GLOB_RECURSE MY_HEADERS CONFIGURE_DEPENDS RELATIVE ${CMAKE_SOURCE_DIR}
    "${SOURCE_DIR}/*.hpp"
    "${SOURCE_DIR}/*.h"
)

list(REMOVE_ITEM MY_SOURCES "src/main.cpp")

add_executable(${PROJECT_NAME}
    src/main.cpp
    ${RESOURCE_DIR}/res.qrc
)



# ==============================================================================
# Автосборка плагина QtCipherSqlitePlugin под текущую версию Qt6
# ==============================================================================
include(ExternalProject)
include(ProcessorCount)
ProcessorCount(NPROC)
if(NPROC EQUAL 0)
    set(NPROC 4)
endif()

find_program(MAKE_PROGRAM NAMES make gmake REQUIRED)
get_target_property(QMAKE_EXECUTABLE Qt6::qmake IMPORTED_LOCATION)

set(SQLCIPHER_DEST_DIR  "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/sqldrivers")
set(SQLCIPHER_PLUGIN    "${SQLCIPHER_DEST_DIR}/libsqlitecipher.so")

ExternalProject_Add(sqlitecipher_plugin
    GIT_REPOSITORY https://github.com/mxrcode/QtCipherSqlitePlugin
    GIT_TAG        main
    UPDATE_DISCONNECTED ON

    CONFIGURE_COMMAND ${QMAKE_EXECUTABLE} CONFIG+=release <SOURCE_DIR>/sqlitecipher.pro
    BUILD_COMMAND     ${MAKE_PROGRAM} -j${NPROC}

    # «Установка» = копирование в bin/sqldrivers рядом с exe
    INSTALL_COMMAND
        ${CMAKE_COMMAND} -E make_directory "${SQLCIPHER_DEST_DIR}"
        COMMAND ${CMAKE_COMMAND} -E copy "<BINARY_DIR>/libsqlitecipher.so" "${SQLCIPHER_DEST_DIR}/"

    BUILD_BYPRODUCTS "${SQLCIPHER_PLUGIN}"
)

add_dependencies(${PROJECT_NAME} sqlitecipher_plugin)

# Установка вместе с приложением (cmake --install .)
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION bin)
install(FILES "${SQLCIPHER_PLUGIN}" DESTINATION bin/sqldrivers)



# Регистрирует C++ классы (с QML_ELEMENT / QML_VALUE_TYPE) в системе QML.
qt_add_qml_module(EasyTradeCore
    URI Application.Core
    VERSION 1.0
    RESOURCE_PREFIX "/qt/qml"
    OUTPUT_DIRECTORY "${QML_MODULES}/Application/Core"
    SOURCES
        ${MY_SOURCES}
        ${MY_HEADERS}
)

# Линкуем бэкенд ТОЛЬКО с системными модулями и движком Qml.
target_link_libraries(EasyTradeCore PRIVATE
    Qt6::Core
    Qt6::Qml
    Qt6::Network
    Qt6::WebSockets
    Qt6::Sql
    Qt6::Xml
    Qt6Keychain::Qt6Keychain
)

target_link_libraries(EasyTradeCore PRIVATE sol2::sol2 PkgConfig::LUA54)

target_include_directories(EasyTradeCore PRIVATE ${LUA54_INCLUDE_DIRS})

target_include_directories(EasyTradeCore PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/Core
    ${CMAKE_SOURCE_DIR}/src/Core/Config
    ${CMAKE_SOURCE_DIR}/src/Core/Tools/DataModels
)

# Делаем из исполняемого файла QML-модуль для интерфейса
qt_add_qml_module(${PROJECT_NAME}
    URI Application.UI
    VERSION 1.0
    RESOURCE_PREFIX "/qt/qml"
    OUTPUT_DIRECTORY "${QML_MODULES}/Application/UI"
    QML_FILES
        res/Main.qml
        res/Views/UserScreen.qml
        res/Views/TradeScreen.qml
        res/Views/SettingsWindow.qml
        res/Views/LogWindow.qml
        res/Views/ApiCreateDialog.qml
        res/Views/InstrumentSelectionWindow.qml
        res/Views/ApiSettingsPage.qml
        res/Views/GeneralSettingsPage.qml
        res/Views/OrderCreateDialog.qml
        res/Views/AmendOrderDialog.qml
        res/Views/ExportDialog.qml
        res/Views/IndicatorWindow.qml
)

# Подключаем внешние UI-поддиректории
add_subdirectory(res)

# Линкуем фронтенд с графикой и Бэкендом
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Charts
    EasyTradeCore
    Theme
    ConfigsComponents
    CustomComponents
    CryptoComponents
)