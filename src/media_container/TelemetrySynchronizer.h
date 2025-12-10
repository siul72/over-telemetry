
#ifndef OVERTELEMETRY_TELEMETRYSYNCHRONIZER_H
#define OVERTELEMETRY_TELEMETRYSYNCHRONIZER_H


#include <map>
#include <QString>

#include "overlay/VideoOverlay.h"

extern "C" {
#include <libavutil/frame.h>
#include <libavutil/dict.h>
#include <libavformat/avformat.h>
}

class TelemetrySynchronizer {
public:
    enum Mode { SyncPTS, SyncFrameIndex };

    TelemetrySynchronizer(const QMap<double, TelemetryFrame>& timeline,
                          AVStream* inStream,int64_t* frame_index,
                          Mode mode);
    static QString variantToString(TelemetryKeyHelper::TelemetryKey key, const QVariant& v);

    // Update metadata for a frame, using either PTS or frameIndex
    void updateFrameMetadata(AVFrame* frame);

private:
    const QMap<double, TelemetryFrame>& timeline_;
    QMap<double, TelemetryFrame>::const_iterator it_{};
    AVStream* inStream_;
    Mode mode_;
    double fps_;
    int64_t* frame_index = nullptr;
    double offset_;
};






#endif //OVERTELEMETRY_TELEMETRYSYNCHRONIZER_H