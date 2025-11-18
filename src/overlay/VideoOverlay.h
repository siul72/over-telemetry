//
// Created by lukit on 11/7/25.
//

#ifndef OVERTELEMETRY_VIDEOOVERLAY_H
#define OVERTELEMETRY_VIDEOOVERLAY_H

#pragma once



extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
}

#include "enterprise/Common.h"
#include "parser/GpmfParserWrapper.h"

#include <QObject>
#include <QString>

struct VideoInfo {
    double frameRate;
    int width;
    int height;
    double duration;
};

// Forward declare your Sample type
struct Sample {
    double value;
    // or a richer struct with lat/lon/alt etc.
};

using TelemetryKey = TelemetryKeyHelper::TelemetryKey;

class VideoOverlay : public QObject {
    Q_OBJECT
public:

    explicit VideoOverlay(QString videoFile, QObject* parent = nullptr);

    // Stubbed method – always returns true for now
    [[nodiscard]] bool applyOverlay(const QString& outputFile) const;

    VideoInfo probeVideo();
    [[nodiscard]] TelemetryKey mapTagToKey(const std::string& tagName) const;
    void buildTimeline();
    // Type alias for one frame’s telemetry snapshot
    using TelemetryFrame = std::unordered_map<TelemetryKey, Sample>;

private:
    GpmfParserWrapper& parser_;
    QString videoFile;
    QString telemetryFile;
    // Timeline: ordered by frame timestamp
    std::map<double, TelemetryFrame> timeline;
    VideoInfo video_info_;

};


#endif //OVERTELEMETRY_VIDEOOVERLAY_H