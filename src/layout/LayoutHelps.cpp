//
// Created by lukit on 11/21/25.
//

#include "LayoutHelps.h"

#include <qdir.h>
#include <QFile>
#include <qtemporaryfile.h>


TelemetryKeyHelper::TelemetryKey LayoutHelps::mapWidgetTypeToKey(const WidgetType type) {
    switch (type) {
    case WidgetType::Coordinates: return TelemetryKeyHelper::TelemetryKey::Coordinates;
    case WidgetType::elevation:    return TelemetryKeyHelper::TelemetryKey::Altitude;
    case WidgetType::speed3D:       return TelemetryKeyHelper::TelemetryKey::Speed3D;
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

QString LayoutHelps::normalizeColor(const QString& color)
{
    // Expect input like "#RRGGBBAA"
    if (color.startsWith('#')) {
        return "0x" + color.mid(1); // strip '#' and prepend "0x"
    }
    return color;
}

QString LayoutHelps::resolveResourcePath(const QString& resourcePath)
{
    if (!resourcePath.startsWith(":/"))
        return resourcePath; // already a real path

    QFile res(resourcePath);
    if (!res.open(QIODevice::ReadOnly)) {
        qWarning() << "Failed to open resource:" << resourcePath;
        return {};
    }
    const QByteArray data = res.readAll();
    res.close();

    if (data.isEmpty()) {
        qWarning() << "Resource is empty:" << resourcePath;
        return {};
    }

    // Create a temp file with a unique name
    QTemporaryFile tmp(QDir::tempPath() + "/iconXXXXXX.png");
    tmp.setAutoRemove(false); // keep file for FFmpeg
    if (!tmp.open()) {
        qWarning() << "Failed to create temp file";
        return {};
    }

    tmp.write(data);
    tmp.close();

    return tmp.fileName(); // usable filesystem path
}



