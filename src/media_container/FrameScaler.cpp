#include "FrameScaler.h"
#include <stdexcept>
#include "CodecInit.h"

extern "C" {
#include <libavutil/pixdesc.h>
#include <libswscale/swscale.h>
#include <libavutil/opt.h>   // <-- needed for av_opt_set_int


    }

FrameScaler::FrameScaler(int srcW, int srcH, AVPixelFormat srcFmt,
                         int dstW, int dstH, AVPixelFormat dstFmt)
{
    sws = sws_getContext(srcW, srcH, srcFmt,
                         dstW, dstH, dstFmt,
                         SWS_BILINEAR, nullptr, nullptr, nullptr);
    if (!sws)
        throw std::runtime_error("sws_getContext failed");

    this->dstW = dstW;
    this->dstH = dstH;
    this->dstFmt = dstFmt;
    // ✅ Fix deprecated yuvj420p warning
    // Tell FFmpeg that the source is full-range (JPEG)
    // and the destination is limited-range (MPEG)
    av_opt_set_int(sws, "src_range", 1, 0); // full range input
    av_opt_set_int(sws, "dst_range", 0, 0); // limited range output
}

AVFrame* FrameScaler::scale(const AVFrame* src) const
{

    AVFrame* dst = av_frame_alloc();
    dst->format = dstFmt;
    dst->width  = dstW;
    dst->height = dstH;

    if (av_frame_get_buffer(dst, 32) < 0)
        throw std::runtime_error("av_frame_get_buffer failed");

    sws_scale(sws,
              src->data, src->linesize,
              0, src->height,
              dst->data, dst->linesize);

    dst->pts = src->pts;
    return dst;
}



