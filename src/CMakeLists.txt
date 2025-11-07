
find_package(PkgConfig REQUIRED)
pkg_check_modules(GPMF REQUIRED gpmf-parser)

include_directories(${GPMF_INCLUDE_DIRS})
link_directories(${GPMF_LIBRARY_DIRS})



file(GLOB SRC_FILES *.cpp parser/*.cpp overlay/*.cpp utils/*.cpp)

add_executable(OverTelemetry ${SRC_FILES}
        overlay/VideoOverlay.h
        overlay/VideoOverlay.cpp)

target_link_libraries(OverTelemetry PRIVATE ${GPMF_LIBRARIES} Qt6::Core)