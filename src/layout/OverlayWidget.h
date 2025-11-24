//
// Created by lukit on 11/20/25.
//
#pragma once
#ifndef OVERTELEMETRY_OVERLAYWIDGET_H
#define OVERTELEMETRY_OVERLAYWIDGET_H
#include "enterprise/Common.h"
#include "LayoutCommon.h"

enum class WidgetType : uint8_t {
    Rectangle,   // background box
    Icon,        // static or cached icon
    Text,        // telemetry value as text
    Coordinates, // tuple values like lat/lon
    Altitude,    // numeric telemetry
    Speed,       // numeric telemetry
    HeartRate,   // numeric telemetry
    Cadence,     // numeric telemetry
    Unknown      // fallback
    , Grade, Time, Date, Duration, Distance, AvgSpeed, Temperature, MaxSpeed, Gpx
};

struct OverlayWidget {
    int x, y, width, height;
    std::string position;
    std::string align;
    WidgetType type;
    std::string name;
    std::string unit;
    std::string iconPath;
    int margin;
    int padding;
    int textShadow;
    std::string backgroundColor; // keep hex string
    OverlayIcon icon;
    bool visible {true};

};


#endif //OVERTELEMETRY_OVERLAYWIDGET_H