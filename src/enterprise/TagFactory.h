//
// Created by lukit on 11/14/25.
//

#ifndef OVERTELEMETRY_COMMON_H
#define OVERTELEMETRY_COMMON_H

#include <GPMF_common.h>
#include <GPMF_parser.h>
#include <unordered_map>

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
using GPS5Value = TagValue<GPS5Sample>;
/*
HERO13 changes, otherwise supports All HERO12 metadata
FourCC	Property	approximate frequency (Hz)	SIUN or UNIT	Comment
GPS9	lat, long, alt, 2D speed, 3D speed, days since 2000, secs since midnight (ms precision), DOP, fix (0, 2D or 3D)
Frequency 10 Hz
Units: deg, deg, m, m/s, m/s,-,s,-,-	GPS returns for HERO13
LOGS	health logs	---	---	GoPro internal
*/
// GPS9 (lat, lon, alt, speed2D, spee3D, days, secs, dop, fix)
struct GPS9Sample {
    double lat, lon, alt, speed2D, speed3D;
    double days_since_2000;
    double secs_since_midnight;
    int16_t dop;
    int16_t fix;
};
using GPS9Value = TagValue<GPS9Sample>;

// Matches TYPE descriptor: lllllllSS
struct GPS9Raw {
    int32_t lat;       // raw latitude
    int32_t lon;       // raw longitude
    int32_t alt;       // raw altitude
    int32_t speed2D;   // raw 2D speed
    int32_t speed3D;   // raw 3D speed
    int32_t days;      // days since 2000-01-01
    int32_t secs;      // seconds since midnight
    int16_t dop;       // dilution of precision
    int16_t fix;       // fix status
};

struct Scale {
    std::vector<double> fields;   // one scale factor per field
};

// Hardcoded GPS9 scalers
inline Scale gps9Scale()
{
    return Scale{
            {
                10000000.0, // lat
                10000000.0, // lon
                1000.0,    // alt
                100.0,     // speed2D
                100.0,     // speed3D
                1.0,       // days
                1000.0,    // secs
                100.0,     // dop
                1.0        // fix
            }
    };
}


// Scale cache keyed by FourCC
struct ScaleCache {
    std::unordered_map<uint32_t, Scale> cache;

    const Scale& getOrParse(GPMF_stream& gs, uint32_t key, uint32_t fields) {
        auto it = cache.find(key);
        if (it != cache.end()) {
            return it->second;
        }


        Scale scale;
        scale.fields.resize(fields, 1.0);

        // Push into SCAL tag
        if (GPMF_OK == GPMF_FindNext(&gs, GPMF_KEY_SCALE, GPMF_RECURSE_LEVELS)) {
            uint32_t scalSamples = GPMF_Repeat(&gs);

            uint32_t elems  = GPMF_ElementsInStruct(&gs); // number of scalers per sample

            char type       = GPMF_Type(&gs);

            uint32_t total = elems * scalSamples;

            if (type == GPMF_TYPE_UNSIGNED_LONG || type == GPMF_TYPE_SIGNED_LONG ||
           type == GPMF_TYPE_SIGNED_SHORT || type == GPMF_TYPE_UNSIGNED_SHORT)
            {
                std::vector<int32_t> scalRaw(total);
                uint32_t bytes = total * sizeof(int32_t);

                if (GPMF_OK == GPMF_FormattedData(&gs, scalRaw.data(), bytes, 0, scalSamples))
                {
                    if (total == 1)
                    {
                        auto s = static_cast<double>(scalRaw[0]);
                        std::fill(scale.fields.begin(), scale.fields.end(), s);
                    }
                    else
                    {
                        for (uint32_t i = 0; i < fields && i < total; ++i)
                            scale.fields[i] = static_cast<double>(scalRaw[i]);

                        for (uint32_t i = total; i < fields; ++i)
                            scale.fields[i] = scale.fields[total - 1];
                    }
                }
            }

        }

        cache[key] = scale;
        return cache[key];
    }
};

#endif //OVERTELEMETRY_COMMON_H