//
// Created by lukit on 11/21/25.
//

#ifndef OVERTELEMETRY_LAYOUTHELPS_H
#define OVERTELEMETRY_LAYOUTHELPS_H
#include "OverlayWidget.h"
#include "enterprise/Common.h"


class LayoutHelps
{
    public:
    static TelemetryKeyHelper::TelemetryKey mapWidgetTypeToKey(WidgetType type);
    static QString escapeForDrawtext(const QString& s);
    static QString resolveFontFile(const QString& family);
};


#endif //OVERTELEMETRY_LAYOUTHELPS_H