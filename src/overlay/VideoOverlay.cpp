#include "VideoOverlay.h"
#include <QDebug>
#include <utility>

VideoOverlay::VideoOverlay(QString  videoFile, QObject* parent)
    : QObject(parent),
      parser_(GpmfParserWrapper::getInstance()),
      videoFile(std::move(videoFile)), video_info_()
{
}

bool VideoOverlay::applyOverlay(const QString& outputFile) const
{
    qDebug() << "[Stub] Applying overlay from telemetry file"
             << telemetryFile
             << "onto video"
             << videoFile
             << "-> output:" << outputFile;
    return true; // always succeed for now
}


VideoInfo VideoOverlay::probeVideo() {

    VideoInfo info{};
    auto fmtCtx = parser_.getFormatContext();
    if (avformat_find_stream_info(fmtCtx, nullptr) < 0) {
        qWarning("Could not find stream info");
        avformat_close_input(&fmtCtx);
        return info;
    }

    // Find the first video stream
    int videoStreamIndex = -1;
    for (unsigned int i = 0; i < fmtCtx->nb_streams; i++) {
        if (fmtCtx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            videoStreamIndex = i;
            break;
        }
    }

    if (videoStreamIndex == -1) {
        qWarning("No video stream found");
        avformat_close_input(&fmtCtx);
        return info;
    }

    const AVStream* videoStream = fmtCtx->streams[videoStreamIndex];

    // Frame rate
    const AVRational fr = videoStream->avg_frame_rate;
    if (fr.num != 0 && fr.den != 0) {
        info.frameRate = av_q2d(fr);
    } else {
        info.frameRate = 0.0;
    }

    // Resolution
    info.width  = videoStream->codecpar->width;
    info.height = videoStream->codecpar->height;

    // Duration (seconds)
    if (fmtCtx->duration != AV_NOPTS_VALUE) {
        info.duration = fmtCtx->duration / static_cast<double>(AV_TIME_BASE);
    } else {
        info.duration = 0.0;
    }

    avformat_close_input(&fmtCtx);
    video_info_ = info;
    return info;
}

TelemetryKey VideoOverlay::mapTagToKey(const std::string& tagName) const {
    if (tagName == "GPS9.lat" || tagName == "GPS5.lat") return TelemetryKey::Latitude;
    if (tagName == "GPS9.lon" || tagName == "GPS5.lon") return TelemetryKey::Longitude;
    if (tagName == "GPS9.alt" || tagName == "GPS5.alt") return TelemetryKey::Altitude;
    if (tagName == "GPS9.speed2D" || tagName == "GPS5.speed") return TelemetryKey::Speed2D;
    if (tagName == "GPS9.speed3D") return TelemetryKey::Speed3D;
    if (tagName == "GPS5.course") return TelemetryKey::Course;
    if (tagName == "HR.bpm") return TelemetryKey::HeartRate;
    if (tagName == "CAD.rpm") return TelemetryKey::Cadence;
    if (tagName == "ACCL.x") return TelemetryKey::AccelX;
    if (tagName == "ACCL.y") return TelemetryKey::AccelY;
    if (tagName == "ACCL.z") return TelemetryKey::AccelZ;
    return TelemetryKey::Unknown;
}

void VideoOverlay::buildTimeline() {


    double frameInterval = 1.0 / video_info_.frameRate;
    for (int frameIndex = 0; frameIndex < video_info_.duration * video_info_.frameRate; ++frameIndex) {
        double frameTime = frameIndex * frameInterval;
        TelemetryFrame frameData;

        for (const TagVariantPtr tag : parser_.getTagList()) {
            //auto sample = interpolateSample(tag, frameTime);
            //TelemetryKey key = mapTagToKey(tag->name());
            //frameData[key] = sample;
        }

        timeline[frameTime] = std::move(frameData);
    }
}


