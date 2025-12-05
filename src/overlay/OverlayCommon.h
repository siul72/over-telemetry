
#ifndef OVERTELEMETRY_OVERLAYCOMMON_H
#define OVERTELEMETRY_OVERLAYCOMMON_H

#include <vector>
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



#endif //OVERTELEMETRY_OVERLAYCOMMON_H