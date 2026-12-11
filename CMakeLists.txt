
cmake_minimum_required(VERSION 3.16)

project(EngWriting LANGUAGES CXX)

# C++ 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt 自动处理
set(CMAKE_AUTOMOC ON)

# 查找 Qt6
find_package(Qt6 REQUIRED COMPONENTS Widgets)

# 查找 CURL
find_package(PkgConfig REQUIRED)
pkg_check_modules(CURL REQUIRED IMPORTED_TARGET libcurl)

# 查找 JSON
find_package(nlohmann_json REQUIRED)

# 创建可执行程序
file(GLOB SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

file(GLOB HEADERS
        "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h"
)
set(CMAKE_AUTOUIC_SEARCH_PATHS
        ${CMAKE_CURRENT_SOURCE_DIR}/ui
)
# 创建 Qt 可执行程序
qt_add_executable(EngWriting
        ${SOURCES}
        ${HEADERS}
)

# 头文件目录
target_include_directories(EngWriting
        PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# 链接依赖
target_link_libraries(EngWriting
        PRIVATE
        Qt6::Widgets
        PkgConfig::CURL
        nlohmann_json::nlohmann_json
)
