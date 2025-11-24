#ifndef OVERTELEMETRY_GPS9SAMPLE_H
#define OVERTELEMETRY_GPS9SAMPLE_H

/*
HERO13 changes, otherwise supports All HERO12 metadata
FourCC	Property	approximate frequency (Hz)	SIUN or UNIT	Comment
GPS9	lat, long, alt, 2D speed, 3D speed, days since 2000, secs since midnight (ms precision), DOP, fix (0, 2D or 3D)
Frequency 10 Hz
Units: deg, deg, m, m/s, m/s,-,s,-,-	GPS returns for HERO13
LOGS	health logs	---	---	GoPro internal
*/

struct GPS9Sample {
    double lat;       // raw latitude
    double lon;       // raw longitude
    double alt;       // raw altitude
    double speed2D;   // raw 2D speed
    double speed3D;   // raw 3D speed
    double days_since_2000;      // days since 2000-01-01
    double secs_since_midnight;      // seconds since midnight
    int16_t dop;       // dilution of precision
    int16_t fix;       // fix status
};

struct GPS9Raw {
    int32_t lat;       // raw latitude
    int32_t lon;       // raw longitude
    int32_t alt;       // raw altitude
    int32_t speed2D;   // raw 2D speed
    int32_t speed3D;   // raw 3D speed
    int32_t days_since_2000;      // days since 2000-01-01
    int32_t secs_since_midnight;      // seconds since midnight
    int16_t dop;       // dilution of precision
    int16_t fix;       // fix status
};
#endif //OVERTELEMETRY_GPS9SAMPLE_H