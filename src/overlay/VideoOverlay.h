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
#include <QVariant>

struct VideoInfo {
    double frameRate;
    int width;
    int height;
    double duration;
};

using TelemetryKey = TelemetryKeyHelper::TelemetryKey;
using TelemetryFrame = std::unordered_map<TelemetryKey, QVariant>;


class VideoOverlay final : public QObject {
    Q_OBJECT
public:

    explicit VideoOverlay(QString videoFile, QObject* parent = nullptr);

    // Stubbed method – always returns true for now
    [[nodiscard]] bool applyOverlay(const QString& outputFile) const;

    VideoInfo probeVideo();
    [[nodiscard]] static TelemetryKey mapTagToKey(const std::string& tagName);
    void buildTimeline();
    // Type alias for one frame’s telemetry snapshot


private:
    GpmfParserWrapper& parser_;
    QString videoFile;
    QString telemetryFile;
    // Timeline: ordered by frame timestamp
    QMap<double, TelemetryFrame> timeline;
    VideoInfo video_info_;

};


#endif //OVERTELEMETRY_VIDEOOVERLAY_H