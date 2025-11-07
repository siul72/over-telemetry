#include "GpmfParserWrapper.h"
#include <iostream>

extern "C" {
#include "GPMF_parser.h"
}

GpmfParserWrapper::GpmfParserWrapper(const std::string& videoFile)
    : inputFile(videoFile) {}

bool GpmfParserWrapper::extractToCsv(const std::string& outputDir) {
    GPMF_stream gs;
    if (GPMF_Init(&gs, nullptr, 0) == GPMF_OK) {
        // iterate samples, write CSV
        GPMF_ResetState(&gs);
        return true;
    }
    return false;
}

bool GpmfParserWrapper::extractToGpfx(const std::string& outputFile) {
    std::cout << "[Stub] Extracting telemetry from " << inputFile
              << " to GPFX file " << outputFile << std::endl;
    return true; // always succeed for now
}
