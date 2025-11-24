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

#include <QDebug>
#include <string>
#include <vector>
#include <iostream>

#include "enterprise/TagFactory.h"
#include "enterprise/Tag.h"
#include "overlay/VideoInfo.h"

// --- Utility helpers ---
using AnyTag = std::variant<
    Tag<double>,
    Tag<Vec3>,
    Tag<GPS9Sample>,
    Tag<GPS5Sample>

    // add more as needed
>;

using TagVariantPtr = std::variant<
    Tag<double>*, Tag<Vec3>*, Tag<GPS5Sample>*, Tag<GPS9Sample>*>;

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
        ~GpmfParserWrapper()
        {
            if (format_context_ != nullptr)
            {
                avformat_close_input(&format_context_);
            }
        }


        static GpmfParserWrapper& getInstance(const std::string& inputFile = "") {
            static std::unique_ptr<GpmfParserWrapper> instance;
            if (!instance) {
                if (inputFile.empty()) {
                    throw std::runtime_error("First call must provide inputFile");
                }
                instance.reset(new GpmfParserWrapper(inputFile));
            }
            return *instance;
        }

        // Delete copy/move to enforce singleton
        GpmfParserWrapper(const GpmfParserWrapper&) = delete;
        GpmfParserWrapper& operator=(const GpmfParserWrapper&) = delete;

        GpmfParserWrapper(GpmfParserWrapper&&) = delete;
        GpmfParserWrapper& operator=(GpmfParserWrapper&&) = delete;


        bool extractToCsv(const std::string& outputFile) ;
        bool extractToGpx(const std::string& outputFile) ;
        void parseTag(std::vector<AnyTag> tags, GPMF_stream& gs, AVStream* av_stream , const std::string& fourcc, std::vector<int32_t>& mrt_offsets, std::vector<std::uint64_t>& pmts_values);
        void extractTags();

        [[nodiscard]] AVFormatContext* getFormatContext()
        {
            if (format_context_ == nullptr)
            {
                openMP4File();
            }
            return format_context_;
        }

        [[nodiscard]] std::vector<TagVariantPtr> getTagList() const {return tag_list_;}
        [[nodiscard]] int getGpmdStreamIndex() const {return gpmd_stream_index_;}
        [[nodiscard]] VideoInfo getVideoInfo() const { return video_info_;}

    private:

    // Private constructor
    explicit GpmfParserWrapper(std::string inputFile);
    VideoInfo video_info_;


    AVFormatContext* format_context_;
    int gpmd_stream_index_;
    std::string inputFile;
    Tag<GPS9Sample> gps9Tag_;
    std::vector<TagVariantPtr> tag_list_;

    void parseMRTS(GPMF_stream& gs, std::vector<int32_t>& mrt_offsets);
    void parsePMTS(GPMF_stream& gs, std::vector<std::uint64_t>& pmts_values);
    void parseGPS5(GPMF_stream& gs, Tag<GPS5Sample>& tag);
    void parseGPS9(GPMF_stream& gs, uint32_t packet_index, uint32_t payload_index);

    void openMP4File();
    uint32_t getNumberGPMFPayloads();
    void extractTelemetry();
    [[nodiscard]] bool isEmpty() const;
    template <class T> bool writeTagToGpx(const Tag<T>* tag, std::ofstream& out);
    template <class T> bool writeTagToCsv(const Tag<T>* tag, const std::string& outputDir);
};


#endif //OVER_TELEMETRY_GPMFPARSERWRAPPER_H