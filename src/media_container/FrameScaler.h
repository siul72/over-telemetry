//
// Created by lukit on 11/26/25.
//

#ifndef OVERTELEMETRY_SCALER_H
#define OVERTELEMETRY_SCALER_H
#include "CodecInit.h"


extern "C" {
#include <libavutil/pixfmt.h>
#include <libswscale/swscale.h>
#include <libavutil/opt.h>
}

class FrameScaler {
public:
    FrameScaler(int srcW, int srcH, AVPixelFormat srcFmt,
                int dstW, int dstH, AVPixelFormat dstFmt);

    AVFrame* scale(const AVFrame* src) const;


private:
    SwsContext* sws = nullptr;
    int dstW, dstH;
    AVPixelFormat dstFmt;
};



#endif //OVERTELEMETRY_SCALER_H