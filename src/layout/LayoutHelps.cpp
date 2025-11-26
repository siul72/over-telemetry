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

QString LayoutHelps::escapeForDrawtext(const QString& s)
{
    QString out;
    out.reserve(s.size() * 2);

    for (QChar c : s) {
        switch (c.unicode()) {
        case '\\': out += "\\\\"; break;   // escape backslash
        case '\'': out += "\\'";  break;   // escape single quote
        case ':':  out += "\\:";  break;   // escape colon
        case ',':  out += "\\,";  break;   // escape comma
        case '[':  out += "\\[";  break;   // escape [
        case ']':  out += "\\]";  break;   // escape ]
        case '%':  out += "\\%";  break;   // escape printf sequences
        case '=':  out += "\\=";  break;   // escape equals
        default:   out += c;      break;
        }
    }

    return out;
}

