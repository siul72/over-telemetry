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
    std::string fourcc_;
    std::string type_;
    double sampleRate_;
    std::vector<TagValue> values_;

    public:
        Tag(std::string fourcc, std::string type, double sampleRate, std::vector<TagValue> values);

        [[nodiscard]] const std::string& name() const { return fourcc_; }
        [[nodiscard]] const std::string& type() const { return type_; }
        [[nodiscard]] double sampleRate() const { return sampleRate_; }
        [[nodiscard]] const std::vector<TagValue>& values() const { return values_; }
};



#endif //OVERTELEMETRY_TAG_H