#include "VideoOverlay.h"
#include <QDebug>

VideoOverlay::VideoOverlay(const QString& videoFile,
                           const QString& telemetryFile,
                           QObject* parent)
    : QObject(parent),
      videoFile(videoFile),
      telemetryFile(telemetryFile) {}

bool VideoOverlay::applyOverlay(const QString& outputFile) const
{
    qDebug() << "[Stub] Applying overlay from telemetry file"
             << telemetryFile
             << "onto video"
             << videoFile
             << "-> output:" << outputFile;
    return true; // always succeed for now
}
