//
// Created by lukit on 11/25/25.
//

#ifndef OVERTELEMETRY_CODEC_INIT_H
#define OVERTELEMETRY_CODEC_INIT_H
#include <QMap>
#include <qstringbuilder.h>
#include <stdexcept>

#include "overlay/VideoOverlay.h"

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/pixdesc.h>
}

enum class VideoCodec {
    H264,
    H265,
    Unknown
};

// Codec types
struct H264Codec {};
struct H265Codec {};

struct CodecProfile {
    int width;
    int height;
    AVPixelFormat pix_fmt;
    AVRational time_base;
    int gop_size;
    int max_b_frames;
    int keyint_min;
    bool useCRF;              // true = CRF mode, false = bitrate mode
    int crfValue;             // valid if useCRF
    int bitRate;              // valid if !useCRF

    QMap<QString, QString> options; // preset, tune, etc.
};


struct ProfileKey {
    VideoCodec codec;
    RenderMode mode;

    bool operator<(const ProfileKey& other) const {
        if (codec != other.codec) return codec < other.codec;
        return mode < other.mode;
    }
};



class CodecInitializer: QObject {
public:

    explicit CodecInitializer(QObject* parent = nullptr);
    AVCodecContext* initCodec(RenderMode render_mode, VideoCodec codec,
                                     const AVStream* out_stream,  const AVStream* in_stream) const;
    static bool needsResample(const AVCodecContext& in_codec, const AVCodecContext& out_codec);

private:
    QMap<ProfileKey, CodecProfile> profileRegistry;
    void initProfiles();

};


#endif //OVERTELEMETRY_CODEC_INIT_H