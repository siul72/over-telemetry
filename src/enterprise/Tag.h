//
// Created by lukit on 11/9/25.
//

#ifndef OVERTELEMETRY_TAG_H
#define OVERTELEMETRY_TAG_H

#pragma once
#include <string>
#include <vector>
#include "TagValue.h"

template <typename  T> class Tag {
    std::string fourcc_;
    uint32_t type_;
    double sample_rate_;
    std::vector<TagValue<T>> values_;

    public:
    Tag(std::string fourcc, uint32_t type, double sampleRate):fourcc_(std::move(fourcc)), type_(type),
    sample_rate_(sampleRate) {};

    void addValue(const TagValue<T>& val) { values_.push_back(val); }
    [[nodiscard]] const std::string& name() const { return fourcc_; }
    [[nodiscard]] const uint32_t& type() const { return type_; }
    [[nodiscard]] double sampleRate() const { return sample_rate_; }
    [[nodiscard]] const std::vector<TagValue<T>>& values() const { return values_; }
    [[nodiscard]] bool isEmpty() const {   return values_.empty();}
};



#endif //OVERTELEMETRY_TAG_H