
#include "OverlayTrack.h"
#include <algorithm>
#include <cmath>
#include <sstream>

#include "overlay/OverlayCommon.h"


OverlayTrack::OverlayTrack(const std::vector<std::pair<double,double>>& pathPoints,
                           const std::vector<double>& speeds,
                           const std::pair<double,double>& currentPos,
                           double headingDegrees)
    : x(0), y(0), width(0), height(0), visible(false), border(0), path_(pathPoints),
      speeds_(speeds),
      current_pos_(currentPos),
      heading_(headingDegrees)
{
}

OverlayTrack::OverlayTrack() : x(0), y(0), width(0), height(0), visible(false), border(0), heading_(0)
{
}

void OverlayTrack::generateTrack ()
{
    if (path_.size() < 2) return;

    // 2. Compute bounds
    double minLat = path_[0].first, maxLat = path_[0].first;
    double minLon = path_[0].second, maxLon = path_[0].second;
    for (auto& p : path_) {
        minLat = std::min(minLat, p.first);
        maxLat = std::max(maxLat, p.first);
        minLon = std::min(minLon, p.second);
        maxLon = std::max(maxLon, p.second);
    }

    const int drawWidth  = width  - 2 * border;
    const int drawHeight = height - 2 * border;

    // 3. Normalization lambda
    auto normalize = [&](const std::pair<double,double>& c) {
        double nx = border + (c.first  - minLat) / (maxLat - minLat) * drawWidth;
        double ny = border + (c.second - minLon) / (maxLon - minLon) * drawHeight;
        return std::make_pair(nx, ny);
    };

    // 4. Build line segments
    for (size_t i = 1; i < path_.size(); ++i) {
        const auto start = normalize(path_[i-1]);
        const auto end   = normalize(path_[i]);
        const double speed = (i < speeds_.size()) ? speeds_[i] : 0.0;
        const double altitude = (i < altitudes_.size()) ? altitudes_[i] : 0.0;

        LineSegment seg;
        seg.start = start;
        seg.end = end;
        seg.color =  OverlayHelper::altitudeToColor(altitude);
        seg.thickness = OverlayHelper::speedToThickness(speed);
        segments_.push_back(seg);
    }
}

void OverlayTrack::set_path(
    const QMap<double, std::unordered_map<TelemetryKeyHelper::TelemetryKey, QVariant>>& map)
{
    path_.clear();
    speeds_.clear();

    // Iterate over timeline entries in order
    for (auto it = map.constBegin(); it != map.constEnd(); ++it) {
        const auto& telemetry = it.value();

        if (auto coordinates_iterator = telemetry.find(TelemetryKeyHelper::TelemetryKey::Coordinates); coordinates_iterator != telemetry.end())
        {
            const auto coordinates = coordinates_iterator->second.value<QPair<double,double>>();
            double lat = coordinates.first;
            double lon = coordinates.second;
            path_.push_back({lat, lon});
        }

        if (auto speed_it = telemetry.find(TelemetryKeyHelper::TelemetryKey::Speed3D); speed_it != telemetry.end())
        {
            const auto speed = speed_it->second.toDouble();
            speeds_.push_back(speed);
        }

        if (auto alt_it = telemetry.find(TelemetryKeyHelper::TelemetryKey::Altitude); alt_it != telemetry.end())
        {
            const auto altitude = alt_it->second.toDouble();
            altitudes_.push_back(altitude);
        }
    }

    // Optionally set current_pos_ to last point
    if (!path_.empty())
        current_pos_ = path_.back();

    generateTrack();
}
