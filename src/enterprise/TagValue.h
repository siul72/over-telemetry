//
// Created by lukit on 11/9/25.
//

#ifndef OVERTELEMETRY_TAGVALUE_H
#define OVERTELEMETRY_TAGVALUE_H

#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct Vec3;
struct GPS5Sample;
struct GPS9Sample;

template <typename  T> class TagValue {
    double timestamp_;
    T value_;
    std::vector<std::string> units_;

public:


    TagValue(double ts, T  val, std::vector<std::string> units) :timestamp_(ts), value_(std::move(val)), units_(std::move(units)) {}


    [[nodiscard]] double timestamp() const { return timestamp_; }
    [[nodiscard]] const T& value() const { return value_; }
    [[nodiscard]] const std::vector<std::string>& units() const { return units_; }

    // Flatten value into a vector<double> for generic export
    [[nodiscard]] std::vector<double> values() const {
        if constexpr (std::is_same_v<T, double>) {
            return { value_ };
        } else if constexpr (std::is_same_v<T, Vec3>) {
            return { value_.x, value_.y, value_.z };
        } else if constexpr (std::is_same_v<T, GPS5Sample>) {
            return { value_.lat, value_.lon, value_.alt, value_.speed, value_.course };
        } else if constexpr (std::is_same_v<T, GPS9Sample>) {
            return {    value_.lat, value_.lon, value_.alt, value_.speed2D, value_.speed3D,
                value_.days_since_2000, value_.secs_since_midnight, static_cast<double>(value_.dop),
                static_cast<double>(value_.fix)};

        } else {
            return {}; // fallback
        }
    }
};



#endif //OVERTELEMETRY_TAGVALUE_H