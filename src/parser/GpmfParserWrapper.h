//
// Created by lukit on 11/7/25.
//

#ifndef OVER_TELEMETRY_GPMFPARSERWRAPPER_H
#define OVER_TELEMETRY_GPMFPARSERWRAPPER_H
#pragma once
#include "enterprise/TagFactory.h"

extern "C" {
    #include "GPMF_parser.h"
    #include "GPMF_utils.h"
    #include <libavformat/avformat.h>
}

#include <QDebug>

#include <string>
#include <vector>
#include <iostream>

#include "enterprise/Tag.h"

// --- Utility helpers ---
using AnyTag = std::variant<
    Tag<double>,
    Tag<Vec3>,
    Tag<GPS5Sample>,
    Tag<GPS9Sample>
    // add more as needed
>;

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

static inline std::string keyToString(uint32_t key) {
    char s[5];
    s[3] = (key >> 24) & 0xFF;
    s[2] = (key >> 16) & 0xFF;
    s[1] = (key >> 8)  & 0xFF;
    s[0] = (key)       & 0xFF;
    s[4] = '\0';
    return {s};
}

// Convert GPMF_SampleType enum into a one-character string
static inline std::string sampleTypeToString(GPMF_SampleType type) {
    return std::string(1, static_cast<char>(type));
}


class GpmfParserWrapper {

    public:

        explicit GpmfParserWrapper(std::string  inputFile);

        bool extractToCsv(const std::string& outputFile) ;
        bool extractToGpfx(const std::string& outputFile) ;
        void parseTag(std::vector<AnyTag> tags, GPMF_stream& gs, AVStream* av_stream , const std::string& fourcc, std::vector<int32_t>& mrt_offsets, std::vector<std::uint64_t>& pmts_values);
        void extractTags();
        std::vector<uint32_t> getNextPayload(AVFormatContext* format_context, size_t& payload_size, double& in_time,
                                             double& out_time) const;

    private:

    int gpmdStreamIndex;
    std::string inputFile;
    ScaleCache scaleCache_;
    Tag<GPS9Sample> gps9Tag_;
    using TagVariantPtr = std::variant<Tag<double>*, Tag<Vec3>*, Tag<GPS5Sample>*, Tag<GPS9Sample>*>;
    std::vector<TagVariantPtr> tagList_;

    void parseMRTS(GPMF_stream& gs, std::vector<int32_t>& mrt_offsets);
    void parsePMTS(GPMF_stream& gs, std::vector<std::uint64_t>& pmts_values);
    void parseGPS5(GPMF_stream& gs, Tag<GPS5Sample>& tag);
    void parseGPS9(GPMF_stream& gs, uint32_t packet_index, uint32_t payload_index);

    AVFormatContext* openMP4File(size_t* mp4size);
    uint32_t getNumberGPMFPayloads(AVFormatContext* fmtCtx)  ;
    std::vector<uint32_t> getPayload(AVFormatContext* format_context, size_t& payload_size, double& in_time, double& out_time) const;
    void extractTelemetry(AVFormatContext* format_context);
    template <class T> bool writeTagToGpfx(const Tag<T>* tag, std::ofstream& out);
    template <class T> bool writeTagToCsv(const Tag<T>* tag, const std::string& outputDir);
};


#endif //OVER_TELEMETRY_GPMFPARSERWRAPPER_H