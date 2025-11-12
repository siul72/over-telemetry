//
// Created by lukit on 11/9/25.
//

#ifndef OVERTELEMETRY_TAGVALUE_H
#define OVERTELEMETRY_TAGVALUE_H

#pragma once
#include <string>

class TagValue {
    double timestamp_;
    double value_;
    std::string type_;

public:


    TagValue(double ts, double val, std::string type);
    [[nodiscard]] double timestamp() const { return timestamp_; }
    [[nodiscard]] double value() const { return value_; }
    [[nodiscard]] const std::string& type() const { return type_; }
};



#endif //OVERTELEMETRY_TAGVALUE_H