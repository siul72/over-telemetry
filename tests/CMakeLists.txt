find_package(PkgConfig REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Core Test)

add_test(NAME ParserTests COMMAND ParserTests)
add_test(NAME OverlayTests COMMAND OverlayTests)



pkg_check_modules(FFMPEG REQUIRED IMPORTED_TARGET
        libavformat
        libavcodec
        libavutil
        libswscale
)
pkg_check_modules(GPMF REQUIRED gpmf-parser)
include_directories(${GPMF_INCLUDE_DIRS})
link_directories(${GPMF_LIBRARY_DIRS})
target_include_directories(OverTelemetry PRIVATE ${GPMF_INCLUDE_DIRS})
file(GLOB SRC_FILES *.cpp parser/*.cpp overlay/*.cpp utils/*.cpp)
target_link_libraries(OverTelemetry PRIVATE  PkgConfig::FFMPEG ${GPMF_LIBRARIES} Qt6::Core Qt6::Test)


