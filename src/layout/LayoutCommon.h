//
// Created by lukit on 11/20/25.
//

#ifndef OVERTELEMETRY_LAYOUTCOMMON_H
#define OVERTELEMETRY_LAYOUTCOMMON_H
#include <cstdint>
#include <vector>

enum class RectStyle {
    Transparent,   // nothing drawn
    FillOnly,      // color fill (can be semi-transparent)
    BorderOnly,    // border with transparent fill
    FillAndBorder  // both fill and border
};

struct RGBA {
    uint8_t r, g, b, a; // alpha for transparency
};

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


#endif //OVERTELEMETRY_LAYOUTCOMMON_H