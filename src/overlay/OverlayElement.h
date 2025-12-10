//
// Created by lukit on 12/1/25.
//

#ifndef OVERTELEMETRY_OVERLAYELEMENT_H
#define OVERTELEMETRY_OVERLAYELEMENT_H

// OverlayElement.h
#pragma once

#include <QString>
#include <QRect>
#include <QPoint>
#include "OverlayCommon.h"   // your existing icon wrapper
#include "enterprise/Common.h"

struct OverlayElement
{
    TelemetryKeyHelper::TelemetryKey key;
    QRect rect;              // bounding rectangle
    OverlayIcon icon;        // loaded icon
    QString iconPath;      // original file path (for FFmpeg filtergraph "movie=")
    QPoint iconPos;          // position inside rect
    QString valueText;       // dummy or telemetry value
    quint64 valueFontSize;
    QString fontPath;
    QPoint valuePos;         // position of value
    QString unitText;        // units string
    quint64 unitFontSize;
    QPoint unitPos;          // position of units
    QString bgColor;         // background color (hex string)
    uint64_t shadow {0};          // text shadow flag
    bool visible {true};     // visibility flag
};

#endif //OVERTELEMETRY_OVERLAYELEMENT_H