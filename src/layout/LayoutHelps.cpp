//
// Created by lukit on 11/21/25.
//

#include "LayoutHelps.h"

TelemetryKeyHelper::TelemetryKey LayoutHelps::mapWidgetTypeToKey(WidgetType type) {
    switch (type) {
    case WidgetType::Coordinates: return TelemetryKeyHelper::TelemetryKey::Coordinates;
    case WidgetType::Altitude:    return TelemetryKeyHelper::TelemetryKey::Altitude;
    case WidgetType::Speed:       return TelemetryKeyHelper::TelemetryKey::Speed3D;
    case WidgetType::HeartRate:   return TelemetryKeyHelper::TelemetryKey::HeartRate;
    case WidgetType::Cadence:     return TelemetryKeyHelper::TelemetryKey::Cadence;
    default:                      return TelemetryKeyHelper::TelemetryKey::Unknown;
    }
}