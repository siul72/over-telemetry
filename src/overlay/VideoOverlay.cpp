#include "VideoOverlay.h"


VideoOverlay::VideoOverlay(QString  videoFile, QObject* parent)
    : QObject(parent),
      parser_(GpmfParserWrapper::getInstance()),
      videoFile(std::move(videoFile)), cfg()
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




TelemetryKey VideoOverlay::mapTagToKey(const std::string& tagName)
{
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

inline TelemetryFrame makeFrame(const GPS9Sample& s) {
    TelemetryFrame frame;

    // Coordinates as a QPair<double,double>
    frame[TelemetryKey::Coordinates] = QVariant::fromValue(QPair<double,double>(s.lat, s.lon));

    // Altitude and speed as scalars
    frame[TelemetryKey::Altitude]  = s.alt;
    frame[TelemetryKey::Speed3D]   = s.speed3D;

    return frame;
}


void VideoOverlay::buildTimeline() {

    parser_.extractTags();

    for (const auto& tagVariant : parser_.getTagList()) {

        std::visit([&](auto& tag) {
            using TagType = std::decay_t<decltype(*tag)>; // deduce type of *tag
            if constexpr (std::is_same_v<TagType, Tag<GPS9Sample>>) {
                // ✅ This branch only compiles for Tag<GPS9Sample>
                qDebug() << "Found GPS9Sample tag";
                for (const auto& sample : tag->values()) {
                    const GPS9Sample& gps = sample.raw(); // or sample.value_ if you expose it
                    TelemetryFrame tf = makeFrame(gps);
                    timeline_[sample.unix_timestamp()] = tf;
                }
            }
            else if constexpr (std::is_same_v<TagType, Tag<GPS5Sample>>) {
                // Handle GPS5Sample similarly
                qDebug() << "Found GPS5Sample tag";
            }
            else {
            // Other tag types (double, Vec3, etc.)
                qDebug() << "Found other tag";
            }
        }, tagVariant);
    }
}



