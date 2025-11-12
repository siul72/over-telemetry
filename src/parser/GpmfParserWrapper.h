//
// Created by lukit on 11/7/25.
//

#ifndef OVER_TELEMETRY_GPMFPARSERWRAPPER_H
#define OVER_TELEMETRY_GPMFPARSERWRAPPER_H
#pragma once
extern "C" {
    #include "GPMF_parser.h"
    #include "GPMF_utils.h"
    #include <libavformat/avformat.h>
}

#include <string>
#include <vector>
#include <iostream>

#include "enterprise/Tag.h"

// --- Utility helpers ---
// Convert a FourCC uint32_t into a readable string
static inline std::string fourccToString(uint32_t fourcc) {
    char s[5];
    s[0] = (fourcc >> 24) & 0xFF;
    s[1] = (fourcc >> 16) & 0xFF;
    s[2] = (fourcc >> 8)  & 0xFF;
    s[3] = (fourcc)       & 0xFF;
    s[4] = '\0';
    return {s};
}

// Convert GPMF_SampleType enum into a one-character string
static inline std::string sampleTypeToString(GPMF_SampleType type) {
    return std::string(1, static_cast<char>(type));
}


class GpmfParserWrapper {
    public:

        explicit GpmfParserWrapper(const std::string& inputFile);
        [[nodiscard]] bool extractToCsv(const std::string& outputDir);
        [[nodiscard]] bool extractToGpfx(const std::string& outputFile) const;

    private:
    int gpmdStreamIndex;
    std::string inputFile;
    std::vector<Tag> extractTags();
    AVFormatContext* openMP4File(size_t* mp4size);
    uint32_t getNumberGPMFPayloads(AVFormatContext* fmtCtx)  ;
    AVFormatContext* openMP4File(size_t& mp4size);
    std::vector<uint32_t> getPayload(AVFormatContext* fmtCtx, int streamIndex, size_t& payloadSize, double& in_time, double& out_time) const;

};


#endif //OVER_TELEMETRY_GPMFPARSERWRAPPER_H