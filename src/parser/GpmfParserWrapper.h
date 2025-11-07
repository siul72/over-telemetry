//
// Created by lukit on 11/7/25.
//

#ifndef OVER_TELEMETRY_GPMFPARSERWRAPPER_H
#define OVER_TELEMETRY_GPMFPARSERWRAPPER_H
#pragma once
#include <string>


class GpmfParserWrapper {
    public:
        explicit GpmfParserWrapper(const std::string& videoFile);

        // Stubbed methods – return true for now
        bool extractToCsv(const std::string& outputDir);
        bool extractToGpfx(const std::string& outputFile);

    private:
        std::string inputFile;
};


#endif //OVER_TELEMETRY_GPMFPARSERWRAPPER_H