
#ifndef OVERTELEMETRY_TAG_FACTORY_H
#define OVERTELEMETRY_TAG_FACTORY_H
#include <GPMF_common.h>
#include <GPMF_parser.h>
#include "Tag.h"
// Internal Metadata structure and formatting tags
struct GpmfKeys
{
 static constexpr uint32_t OT_GPMF_KEY_GPS9 = MAKEID('G','P','S','9');
 static constexpr uint32_t OT_GPMF_KEY_9GPS = MAKEID('9','G','P','S');
 static constexpr uint32_t OT_GPMF_KEY_MRTS =  MAKEID('M','R','T','S');

};


// Scalar
using AltitudeValue = TagValue<double>;

// 3D vector
struct Vec3 { double x, y, z; };
using GyroValue  = TagValue<Vec3>;
using AccelValue = TagValue<Vec3>;

// GPS5 (lat, lon, alt, speed, course)
struct GPS5Sample {
    double lat, lon, alt, speed, course;
};


#endif //OVERTELEMETRY_TAG_FACTORY_H