//
// Created by lukit on 11/7/25.
//

#ifndef OVERTELEMETRY_VIDEOOVERLAY_H
#define OVERTELEMETRY_VIDEOOVERLAY_H

#pragma once
#include <QObject>
#include <QString>

class VideoOverlay : public QObject {
    Q_OBJECT
public:
    explicit VideoOverlay(const QString& videoFile,
                          const QString& telemetryFile,
                          QObject* parent = nullptr);

    // Stubbed method – always returns true for now
    bool applyOverlay(const QString& outputFile) const;

private:
    QString videoFile;
    QString telemetryFile;
};


#endif //OVERTELEMETRY_VIDEOOVERLAY_H