
find_package(Qt6 REQUIRED COMPONENTS Core Test)
# Parser tests
add_executable(ParserTests
        ParserTests.cpp
        ../src/parser/GpmfParserWrapper.cpp
)
target_link_libraries(ParserTests Qt6::Core Qt6::Test)
add_test(NAME ParserTests COMMAND ParserTests)

# Overlay tests
add_executable(OverlayTests
        OverlayTests.cpp
        ../src/overlay/VideoOverlay.cpp
)
target_link_libraries(OverlayTests Qt6::Core Qt6::Test)
add_test(NAME OverlayTests COMMAND OverlayTests)


