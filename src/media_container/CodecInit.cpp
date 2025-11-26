#include "CodecInit.h"

#include <stdexcept>
#include <QByteArray>
#include <QVariant>

CodecInitializer::CodecInitializer(QObject* parent)
{
    initProfiles();
}

void CodecInitializer::initProfiles() {

    // H.264 Export (UHD)
    const CodecProfile h264Export {
        1920, 1080, AV_PIX_FMT_YUV420P, {1,30},
        50, 2, 1,
        true, 23, 4000000,
        { {"preset","slow"}, {"tune","film"} }
    };

    // H.264 Preview (180p)
    const CodecProfile h264Preview {
        320, 180, AV_PIX_FMT_YUV420P, {1,30},
        30, 0, 1,
        true, 32, 500000,
        { {"preset","ultrafast"}, {"tune","zerolatency"} }
    };

    // H.265 Export
    const CodecProfile h265Export {
        1920, 1080, AV_PIX_FMT_YUV420P, {1,30},
        50, 4, 1,
        true, 28, 4000000,
        { {"preset","slow"}, {"tune","grain"} }
    };

    const CodecProfile h265Preview {
        320, 180,
        AV_PIX_FMT_YUV420P,
        {1, 24},          // 24 fps
        24,               // gop_size = 1 second
        0,                // no B-frames
        1,                // keyint_min
        true, 32, 500000, // CRF mode
        {
            {"preset", "ultrafast"},
            {"tune",   "zerolatency"},
            {"x265-params", "no-sao=1:no-strong-intra-smoothing=1"}
        }
    };

    profileRegistry.insert({VideoCodec::H264, RenderMode::Export}, h264Export);
    profileRegistry.insert({VideoCodec::H264, RenderMode::Preview}, h264Preview);
    profileRegistry.insert({VideoCodec::H265, RenderMode::Export}, h265Export);
    profileRegistry.insert({VideoCodec::H265, RenderMode::Preview}, h265Preview);
}

AVCodecContext* CodecInitializer::initCodec(const RenderMode render_mode,
                                            const VideoCodec codec,
                                            const AVStream* out_stream,
                                            const AVStream* in_stream) const
{
    // --- Lookup profile ---
    const ProfileKey key{codec, render_mode};
    if (!profileRegistry.contains(key))
        throw std::runtime_error("No profile registered for codec/mode");

    const CodecProfile profile = profileRegistry.value(key);

    // --- Find encoder ---
    const AVCodec* encoder = nullptr;
    switch (codec) {
        case VideoCodec::H264: encoder = avcodec_find_encoder(AV_CODEC_ID_H264); break;
        case VideoCodec::H265: encoder = avcodec_find_encoder(AV_CODEC_ID_H265); break;
        default: throw std::runtime_error("Unsupported codec");
    }
    if (!encoder) throw std::runtime_error("Encoder not found");

    // --- Allocate context ---
    AVCodecContext* ctx = avcodec_alloc_context3(encoder);
    if (!ctx) throw std::runtime_error("Could not allocate codec context");

    // --- Resolution / time base ---
    if (render_mode == RenderMode::Export && in_stream) {
        ctx->width     = in_stream->codecpar->width;
        ctx->height    = in_stream->codecpar->height;
        ctx->pix_fmt   = AV_PIX_FMT_YUV420P;
        ctx->time_base = in_stream->time_base;

        if (codec == VideoCodec::H265) {
            ctx->framerate = in_stream->r_frame_rate;
            ctx->time_base = av_inv_q(ctx->framerate);
        }
    } else {
        ctx->width     = profile.width;
        ctx->height    = profile.height;
        ctx->pix_fmt   = profile.pix_fmt;
        ctx->time_base = profile.time_base;
    }

    // --- GOP / B-frames ---
    ctx->gop_size     = profile.gop_size;
    ctx->max_b_frames = profile.max_b_frames;
    ctx->keyint_min   = profile.keyint_min;

    // --- Options dictionary ---
    AVDictionary* opts = nullptr;
    for (auto it = profile.options.begin(); it != profile.options.end(); ++it) {
        av_dict_set(&opts, it.key().toUtf8().constData(),
                          it.value().toUtf8().constData(), 0);
    }

    // --- Unified CRF vs bitrate ---
    if (profile.useCRF) {
        av_dict_set(&opts, "crf",
                    QByteArray::number(profile.crfValue).constData(), 0);
    } else {
        ctx->bit_rate = profile.bitRate;
    }

    // --- Open encoder ---
    const int ret = avcodec_open2(ctx, encoder, &opts);
    av_dict_free(&opts);
    if (ret < 0) {
        char err_buffer[256];
        av_strerror(ret, err_buffer, sizeof(err_buffer));
        throw std::runtime_error(std::string("Could not open encoder: ") + err_buffer);
    }

    // --- Sync parameters back to out_stream ---
    avcodec_parameters_from_context(out_stream->codecpar, ctx);
    return ctx;
}

bool CodecInitializer::needsResample(const AVCodecContext& in_codec, const AVCodecContext& out_codec) {
    return in_codec.width  != out_codec.width  || in_codec.height != out_codec.height ||
        in_codec.pix_fmt != out_codec.pix_fmt;
}


