//
// Created by lukit on 11/20/25.
//
#pragma once
#ifndef OVERTELEMETRY_OVERLAYWIDGET_H
#define OVERTELEMETRY_OVERLAYWIDGET_H
#include <qdom.h>

#include "OverlayCommon.h"
#include "enterprise/Common.h"
#include "../layout/LayoutCommon.h"

enum class WidgetType : uint8_t {
    Rectangle,   // background box
    Icon,        // static or cached icon
    Text,        // telemetry value as text
    Coordinates, // tuple values like lat/lon
    elevation,    // numeric telemetry
    speed3D,       // numeric telemetry
    HeartRate,   // numeric telemetry
    Cadence,     // numeric telemetry
    Unknown      // fallback
    , Grade, Time, Date, Duration, Distance, AvgSpeed, Temperature, MaxSpeed, Gpx
};

struct OverlayWidget {
    double relX;       // relative position [0.0 - 1.0]
    double relY;
    double relWidth;   // relative size [0.0 - 1.0]
    double relHeight;
    quint64 x, y, width, height;
    QString position;
    QString align;
    WidgetType type;
    QString name;
    QString unit;
    QString iconPath;
    quint64 margin, padding, textShadow;
    QString backgroundColor; // keep hex string
    OverlayIcon icon;
    bool visible {true};
    quint64 order;
};


#endif //OVERTELEMETRY_OVERLAYWIDGET_H