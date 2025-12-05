
#ifndef OVERTELEMETRY_LAYOUTCOMMON_H
#define OVERTELEMETRY_LAYOUTCOMMON_H
#include <cstdint>


enum class RectStyle {
    Transparent,   // nothing drawn
    FillOnly,      // color fill (can be semi-transparent)
    BorderOnly,    // border with transparent fill
    FillAndBorder  // both fill and border
};

struct RGBA {
    uint8_t r, g, b, a; // alpha for transparency
};


#endif //OVERTELEMETRY_LAYOUTCOMMON_H