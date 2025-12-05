//
// Created by lukit on 11/21/25.
//

#ifndef OVERTELEMETRY_LAYOUTHELPS_H
#define OVERTELEMETRY_LAYOUTHELPS_H
#include "../overlay/OverlayWidget.h"
#include "enterprise/Common.h"


class LayoutHelps
{
    public:
    static TelemetryKeyHelper::TelemetryKey mapWidgetTypeToKey(WidgetType type);
    static QString escapeForDrawtext(const QString& s);
    static QString normalizeColor(const QString& color);
    static QString resolveResourcePath(const QString& resourcePath);
    static QString resolveFontFile(const QString& family);
};


#endif //OVERTELEMETRY_LAYOUTHELPS_H