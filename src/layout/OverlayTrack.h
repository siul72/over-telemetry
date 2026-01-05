
#ifndef OVERTELEMETRY_TRACKWIDGET_H
#define OVERTELEMETRY_TRACKWIDGET_H
#pragma once

#include <vector>
#include <string>
#include <utility>

#include "enterprise/Common.h"

struct Node {
    std::pair<double,double> coord;   // normalized x,y
    double lat;
    double lon;
    double alt;
};

struct LineSegment {
    std::pair<double,double> start;
    std::pair<double,double> end;
    std::string color;  // hex or "rgb(r,g,b)"
    int thickness;
};

struct Circle {
    std::pair<double,double> center;
    double radius;
    std::string color;
    std::string outlineColor;
};

class OverlayTrack {
public:
    OverlayTrack(const std::vector<std::pair<double,double>>& pathPoints,
                const std::vector<double>& speeds,
                const std::pair<double,double>& currentPos,
                double headingDegrees);
    OverlayTrack();

    //dimensions
    double x;
    double y;
    int width;
    int height;
    QString position;
    bool visible;
    int border;
    QString borderColor;
    QString backgroundColor;

    [[nodiscard]] double heading() const { return heading_; }
    void set_path(const QMap<double, std::unordered_map<TelemetryKeyHelper::TelemetryKey, QVariant>>& map);

private:
    void generateTrack();
    std::vector<std::pair<double,double>> path_;
    std::vector<double> speeds_;
    std::pair<double,double> current_pos_;
    double heading_;
    QList<LineSegment> segments_;
    QList<double> altitudes_;
};


#endif //OVERTELEMETRY_TRACKWIDGET_H