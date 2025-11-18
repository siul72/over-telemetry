cmake_minimum_required(VERSION 3.16)
project(OverTelemetry LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)

# Enable Qt's automatic moc/uic/rcc handling
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Test)

enable_testing()

# Collect all app sources recursively under src/
file(GLOB_RECURSE SRC_FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
)

add_executable(OverTelemetry ${SRC_FILES}
        src/enterprise/TagFactory.h
        src/enterprise/Common.h
        src/enterprise/GPS9Sample.h
        src/enterprise/scale.h
)

target_include_directories(OverTelemetry PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)
find_package(PkgConfig REQUIRED)
pkg_check_modules(GPMF REQUIRED gpmf-parser)
pkg_check_modules(FFMPEG REQUIRED IMPORTED_TARGET
        libavformat
        libavcodec
        libavutil
        libswscale
)
target_include_directories(OverTelemetry PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        /usr/local/include/gpmf-parser
        /usr/local/include/gpmf-parser/demo
        ${GPMF_INCLUDE_DIRS}
)

target_link_libraries(OverTelemetry
        PRIVATE
        ${GPMF_LIBRARIES}
        PkgConfig::FFMPEG
        gpmf-parser
        Qt6::Core
)
# Add tests separately
add_subdirectory(tests)
