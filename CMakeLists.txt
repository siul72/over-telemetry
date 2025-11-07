cmake_minimum_required(VERSION 3.16)
project(OverTelemetry LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)

# Enable Qt's automatic moc/uic/rcc handling
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Test)

enable_testing()
add_subdirectory(src)
add_subdirectory(tests)

