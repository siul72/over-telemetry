
#ifndef OVERTELEMETRY_COMMON_H
#define OVERTELEMETRY_COMMON_H

#include <QObject>
#include <QVariant>  // not just forward declaration
#include <unordered_map>

#pragma once

#include <QString>
#include <QMetaEnum>

class TelemetryKeyHelper {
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
        Coordinates,
        Unknown
    };
    Q_ENUM(TelemetryKey)

    // Convert enum to string using Qt's meta-object system
    static QString toString(TelemetryKey key) {
        const QMetaObject &mo = TelemetryKeyHelper::staticMetaObject;
        const int index = mo.indexOfEnumerator("TelemetryKey");
        const QMetaEnum metaEnum = mo.enumerator(index);
        return QString::fromLatin1(metaEnum.valueToKey(static_cast<int>(key)));
    }

    // Optional: convert string back to enum
    static TelemetryKey fromString(const QString &str) {
        const QMetaObject &mo = TelemetryKeyHelper::staticMetaObject;
        const int index = mo.indexOfEnumerator("TelemetryKey");
        const QMetaEnum metaEnum = mo.enumerator(index);
        int value = metaEnum.keyToValue(str.toLatin1().constData());
        if (value == -1) return TelemetryKey::Unknown;
        return static_cast<TelemetryKey>(value);
    }


};


#endif //OVERTELEMETRY_COMMON_H