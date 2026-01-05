cmake_minimum_required(VERSION 3.16)
project(OverTelemetry LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)

# Enable Qt's automatic moc/uic/rcc handling
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Test Xml)

enable_testing()

# Collect all app sources recursively under src/
file(GLOB_RECURSE SRC_FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
)
set(CMAKE_AUTORCC ON)
add_executable(OverTelemetry ${SRC_FILES}
        assets/resources.qrc
        src/enterprise/TagFactory.h
        src/enterprise/Common.h
        src/enterprise/GPS9Sample.h
        src/enterprise/scale.h
        src/overlay/VideoInfo.cpp
        src/overlay/VideoInfo.h
        src/overlay/OverlayWidget.h
        src/layout/OverlayRender.cpp
        src/layout/OverlayRender.h
        src/layout/LayoutCommon.h
        src/layout/LayoutHelps.cpp
        src/layout/LayoutHelps.h
        src/media_container/MediaContainer.cpp
        src/media_container/MediaContainer.h
        src/media_container/CodecInit.h
        src/media_container/CodecInit.cpp
        src/overlay/OverlayPipeline.cpp
        src/overlay/OverlayPipeline.h
        src/media_container/FrameScaler.cpp
        src/media_container/FrameScaler.h
        src/media_container/FrameDecimator.cpp
        src/media_container/FrameDecimator.h
        src/overlay/OverlayElement.h
        src/overlay/OverlayCommon.h
        src/enterprise/QtUtils.cpp
        src/enterprise/QtUtils.h
        src/media_container/TelemetrySynchronizer.cpp
        src/media_container/TelemetrySynchronizer.h
        src/layout/OverlayTrack.cpp
        src/layout/OverlayTrack.h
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
        libavfilter
)

find_package(Freetype REQUIRED)

target_include_directories(OverTelemetry PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        /usr/local/include/gpmf-parser
        /usr/local/include/gpmf-parser/demo
        ${GPMF_INCLUDE_DIRS}
        ${FREETYPE_INCLUDE_DIRS}

)

target_link_libraries(OverTelemetry
        PRIVATE
        ${GPMF_LIBRARIES}

        PkgConfig::FFMPEG
        gpmf-parser
        Qt6::Core
        Qt6::Xml
        ${FREETYPE_LIBRARIES}
)


# Add tests separately
add_subdirectory(tests)

