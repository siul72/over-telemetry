

#ifndef OVERTELEMETRY_TAGVALUE_H
#define OVERTELEMETRY_TAGVALUE_H

#pragma once
#include <ctime>
#include <vector>
#include <string>
#include <type_traits>

#include "enterprise/GPS9Sample.h"
struct Vec3;
struct GPS5Sample;


template <typename T>
class TagValue {
    double timestamp_;
    std::time_t unix_timestamp_{};
    T value_;
    std::vector<std::string> units_;
    uint32_t packet_index_, payload_index_;

public:
    TagValue(uint32_t packet_index, uint32_t payload_index, double ts,
             T val, std::vector<std::string> units)
        : timestamp_(ts),
          value_(std::move(val)),
          units_(std::move(units)),
          packet_index_(packet_index),
          payload_index_(payload_index)
    {
        unix_timestamp_ = gps9ToUnixTimestamp();
    }
    const T& raw() const { return value_; }
    [[nodiscard]] std::vector<std::string> units() const { return units_; }
    [[nodiscard]] double timestamp() const { return timestamp_; }
    [[nodiscard]] std::time_t unix_timestamp() const { return unix_timestamp_; }

    // ✅ values() defined inline and const
    [[nodiscard]] std::vector<double> values() const {
        if constexpr (std::is_same_v<T, double>) {
            return { value_ };
        } else if constexpr (std::is_same_v<T, Vec3>) {
            return { value_.x, value_.y, value_.z };
        } else if constexpr (std::is_same_v<T, GPS5Sample>) {
            return { value_.lat, value_.lon, value_.alt,
                     value_.speed, value_.course };
        } else if constexpr (std::is_same_v<T, GPS9Sample>) {
            return { value_.lat, value_.lon, value_.alt,
                     value_.speed2D, value_.speed3D,
                     value_.days_since_2000, value_.secs_since_midnight,
                     static_cast<double>(value_.dop),
                     static_cast<double>(value_.fix) };
        } else {
            return {};
        }
    }

    // ✅ Example of gps9ToUnixTimestamp inline
    [[nodiscard]] double gps9ToUnixTimestamp() const {
        if constexpr (std::is_same_v<T, GPS9Sample>) {
            // Convert days + seconds into a Unix timestamp
            // (adjust epoch offset as needed)
            constexpr int days_to_unix_epoch = 7305; // days between 2000-01-01 and 1970-01-01
            return (value_.days_since_2000 + days_to_unix_epoch) * 86400.0
                   + value_.secs_since_midnight;
        } else {
            return 0.0;
        }
    }
};

#endif //OVERTELEMETRY_TAGVALUE_H