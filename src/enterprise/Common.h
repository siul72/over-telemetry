//
// Created by lukit on 11/18/25.
//

#ifndef OVERTELEMETRY_COMMON_H
#define OVERTELEMETRY_COMMON_H

#include <QObject>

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