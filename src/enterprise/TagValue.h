//
// Created by lukit on 11/9/25.
//

#ifndef OVERTELEMETRY_TAGVALUE_H
#define OVERTELEMETRY_TAGVALUE_H

#pragma once
#include <string>

class TagValue {
public:
    double relativeTimestamp;   // e.g. 0.0, 0.01, 0.02
    double value;               // decoded numeric value
    std::string valueType;      // e.g. "float64", "int32"

    TagValue(double relativeTimestamp,
             double value,
             const std::string& valueType);
};



#endif //OVERTELEMETRY_TAGVALUE_H