
#ifndef OVERTELEMETRY_OVERLAYCOMMON_H
#define OVERTELEMETRY_OVERLAYCOMMON_H

#include <vector>
#include <sstream>
#include "layout/LayoutCommon.h"

struct OverlayImage {
    int width;
    int height;
    std::vector<RGBA> pixels; // row-major RGBA
};

struct OverlayIcon
{
    int width;
    int height;
    std::vector<RGBA> pixels;
};// row-major RGBA

class OverlayHelper
{

    public:
        static std::vector<std::string> buildAltitudePalette() {
                std::vector<std::string> palette;
                constexpr int steps = 4000 / 100; // 40 bands
                for (int i = 0; i <= steps; ++i) {
                    const double t = static_cast<double>(i) / steps; // normalized 0..1

                    // Example gradient: green → brown
                    const int r = static_cast<int>(0 + (139 - 0) * t);
                    const int g = static_cast<int>(128 + (69 - 128) * t);
                    const int b = static_cast<int>(0 + (19 - 0) * t);

                    std::ostringstream oss;
                    oss << "rgb(" << r << "," << g << "," << b << ")";
                    palette.push_back(oss.str());
                }
                return palette;
            }

        static std::string altitudeToColor(double altitude) {
            static std::vector<std::string> palette = buildAltitudePalette();
            if (altitude < 0) altitude = 0;
            if (altitude > 4000) altitude = 4000;
            int band = static_cast<int>(std::round(altitude / 100.0));
            if (band >= static_cast<int>(palette.size())) band = palette.size() - 1;
            return palette[band];
        }

    // Helper: map speed to thickness
    static int speedToThickness(const double speed) {
            return 1 + std::min(static_cast<int>(speed / 10.0), 4); // 1..5 px
        }


    // Helper: map speed to color (blue slow → red fast)
    static std::string speedToColor(double speed) {
            double t = std::min(speed / 50.0, 1.0); // normalize 0..1
            int r = int(255 * t);
            int g = int(0);
            int b = int(255 * (1.0 - t));
            std::ostringstream oss;
            oss << "rgb(" << r << "," << g << "," << b << ")";
            return oss.str();
        }

};


#endif //OVERTELEMETRY_OVERLAYCOMMON_H