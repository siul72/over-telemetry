//
// Created by lukit on 11/7/25.
//

#ifndef OVERTELEMETRY_VIDEOOVERLAY_H
#define OVERTELEMETRY_VIDEOOVERLAY_H

#pragma once
#include "VideoInfo.h"
#include "enterprise/Common.h"
#include "parser/GpmfParserWrapper.h"

using TelemetryKey = TelemetryKeyHelper::TelemetryKey;
using TelemetryFrame = std::unordered_map<TelemetryKey, QVariant>;


class VideoOverlay final : public QObject {
    Q_OBJECT
public:

    explicit VideoOverlay(QString videoFile, QObject* parent = nullptr);

    // Stubbed method – always returns true for now
    [[nodiscard]] bool applyOverlay(const QString& outputFile) const;
    [[nodiscard]] static TelemetryKey mapTagToKey(const std::string& tagName);
    void buildTimeline();

    // Type alias for one frame’s telemetry snapshot
    [[nodiscard]] QMap<double, TelemetryFrame> timeline() const { return timeline_; }

private:
    GpmfParserWrapper& parser_;
    QString videoFile;
    QString telemetryFile;
    // Timeline: ordered by frame timestamp
    QMap<double, TelemetryFrame> timeline_;

};


#endif //OVERTELEMETRY_VIDEOOVERLAY_H