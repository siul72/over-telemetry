//
// Created by lukit on 11/9/25.
//

#ifndef OVERTELEMETRY_TAG_H
#define OVERTELEMETRY_TAG_H

#pragma once
#include <string>
#include <vector>
#include "TagValue.h"

class Tag {
public:
    std::string fourCC;         // e.g. "ACCL", "GPS5"
    std::string type;           // GPMF type code (e.g. 'f', 'L')
    double sampleRateHz = 0.0;  // Samples per second

    std::vector<TagValue> values; // Each sample as a TagValue

    Tag(const std::string& fourCC,
        const std::string& type,
        double sampleRateHz,
        const std::vector<TagValue>& values);
};



#endif //OVERTELEMETRY_TAG_H