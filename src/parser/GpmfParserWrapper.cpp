#include "GpmfParserWrapper.h"

#include <cstring>


GpmfParserWrapper::GpmfParserWrapper(const std::string& inputFile)
    : inputFile(inputFile) {}

AVFormatContext* GpmfParserWrapper::openMP4File(size_t* mp4size) {
    AVFormatContext* fmtCtx = nullptr;
    if (avformat_open_input(&fmtCtx, inputFile.c_str(), nullptr, nullptr) < 0) {
        std::cerr << "Failed to open MP4 file: " << inputFile << "\n";
        return nullptr;
    }

    if (avformat_find_stream_info(fmtCtx, nullptr) < 0) {
        std::cerr << "Could not find stream info\n";
        avformat_close_input(&fmtCtx);
        return nullptr;
    }

    // File size in bytes
    *mp4size = fmtCtx->pb ? avio_size(fmtCtx->pb) : 0;
    return fmtCtx;
}

uint32_t GpmfParserWrapper::getNumberGPMFPayloads(AVFormatContext* fmtCtx)   {
    // Find gpmd track

    for (int i = 0; i < fmtCtx->nb_streams; i++) {
        AVStream* st = fmtCtx->streams[i];
        if (st->codecpar->codec_tag == MKTAG('g','p','m','d')) {
            gpmdStreamIndex = i;
            break;
        }
    }
    if (gpmdStreamIndex < 0) {
        std::cerr << "No gpmd track found\n";
        return 0;
    }

    // Number of packets in gpmd stream
    return fmtCtx->streams[gpmdStreamIndex]->nb_frames;
}

bool GpmfParserWrapper::extractToCsv(const std::string& outputDir) {
    GPMF_stream gs;
    if (GPMF_Init(&gs, nullptr, 0) == GPMF_OK) {
        // iterate samples, write CSV
        GPMF_ResetState(&gs);
        return true;
    }
    return false;
}

bool GpmfParserWrapper::extractToGpfx(const std::string& outputFile) const
{
    std::cout << "[Stub] Extracting telemetry from " << inputFile
              << " to GPFX file " << outputFile << std::endl;
    return true; // always succeed for now
}

std::vector<Tag> GpmfParserWrapper::extractTags() {
    std::vector<Tag> tags;

    size_t mp4size = 0;
    AVFormatContext* mp4 = openMP4File(&mp4size);
    if (!mp4 || gpmdStreamIndex < 0) {
        return tags;
    }

    uint32_t payloads = getNumberGPMFPayloads(mp4);
    uint32_t maxIter = payloads ? payloads : UINT32_MAX;

    for (uint32_t i = 0; i < maxIter; ++i) {
        size_t payloadSize = 0;
        double in_time = 0.0, out_time = 0.0;

        auto payload = getPayload(mp4, gpmdStreamIndex,
                                  payloadSize, in_time, out_time);
        if (payload.empty()) {
            if (payloads == 0) break; // sequential read exhausted
            continue;
        }

        double payloadDuration = out_time - in_time;

        GPMF_stream gs;
        if (GPMF_OK == GPMF_Init(&gs, payload.data(),
                                 static_cast<uint32_t>(payload.size()))) {
            while (GPMF_OK == GPMF_Next(&gs, GPMF_RECURSE_LEVELS)) {
                // Convert FourCC and type using helpers
                std::string fourccString = fourccToString(GPMF_Key(&gs));
                std::string typeString   = sampleTypeToString(GPMF_Type(&gs));

                // Compute sample counts
                uint32_t samples  = GPMF_Repeat(&gs);
                uint32_t elements = GPMF_ElementsInStruct(&gs);
                uint32_t totalSamples = samples * elements;

                // Copy raw data safely
                uint32_t rawSize = GPMF_RawDataSize(&gs);
                std::vector<uint8_t> raw(rawSize);
                if (rawSize > 0) {
                    void* rawPtr = GPMF_RawData(&gs);
                    std::memcpy(raw.data(), rawPtr, rawSize);
                }
                // Decode scaled values (float32)
                std::vector<float> scaled(totalSamples, 0.0f);
                GPMF_SampleType stype = GPMF_Type(&gs);
                //uint32_t targetType = (stype == GPMF_TYPE_DOUBLE) ? GPMF_TYPE_DOUBLE : GPMF_TYPE_FLOAT;

                // Call GPMF_ScaledData correctly
                GPMF_ERR err = GPMF_ScaledData(&gs,
                                               scaled.data(),       // buffer
                                               totalSamples,        // buffer size
                                               0,                   // sample offset
                                               samples,             // number of samples to read
                                               GPMF_TYPE_DOUBLE);
                // Compute sample rate from payload duration
                double sampleRateHz = (payloadDuration > 0.0 && samples > 0)
                                      ? (double)samples / payloadDuration
                                      : 0.0;
                double step = (sampleRateHz > 0.0) ? 1.0 / sampleRateHz : 0.0;

                // Build TagValues with real timestamps
                std::vector<TagValue> tagValues;
                tagValues.reserve(totalSamples);
                for (uint32_t j = 0; j < totalSamples; ++j) {
                    double ts = in_time + j * step;
                    tagValues.emplace_back(ts,
                                           static_cast<double>(scaled[j]),
                                           "float32");
                }

                tags.emplace_back(fourccString, typeString, sampleRateHz, tagValues);
            }
            GPMF_ResetState(&gs);
        }
    }

    avformat_close_input(&mp4);
    return tags;
}

std::vector<uint32_t> GpmfParserWrapper::getPayload(AVFormatContext* fmtCtx, int streamIndex, size_t& payloadSize, double& in_time, double& out_time) const {
    std::vector<uint32_t> buffer;
    payloadSize = 0;
    in_time = 0.0;
    out_time = 0.0;

    AVPacket* pkt = av_packet_alloc();
    if (!pkt) return buffer;

    while (av_read_frame(fmtCtx, pkt) >= 0) {
        if (pkt->stream_index == streamIndex) {
            payloadSize = static_cast<size_t>(pkt->size);

            AVStream* st = fmtCtx->streams[streamIndex];
            if (pkt->pts != AV_NOPTS_VALUE) {
                in_time = pkt->pts * av_q2d(st->time_base);
            }
            out_time = (pkt->pts + pkt->duration) * av_q2d(st->time_base);

            // Align to 32-bit words
            size_t words = payloadSize / 4;
            buffer.resize(words);
            std::memcpy(buffer.data(), pkt->data, words * 4);

            av_packet_unref(pkt);
            break;
        }
        av_packet_unref(pkt);
    }

    av_packet_free(&pkt);
    return buffer;
}
