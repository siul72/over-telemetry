
#ifndef OVERTELEMETRY_COMMON_H
#define OVERTELEMETRY_COMMON_H

#include <QObject>
#include <QVariant>  // not just forward declaration
#include <unordered_map>

struct TelemetryKeyHelper {
    Q_GADGET
public:
    enum class TelemetryKey {
        Latitude,
        Longitude,
        Altitude,
        Speed2D,
        Speed3D,
        Course,
        HeartRate,
        Cadence,
        AccelX,
        AccelY,
        AccelZ,
        Slope,
        Unknown, Coordinates
    };
    Q_ENUM(TelemetryKey)
};



#endif //OVERTELEMETRY_COMMON_H