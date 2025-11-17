//
// Created by lukit on 11/9/25.
//

#ifndef OVERTELEMETRY_TAGVALUE_H
#define OVERTELEMETRY_TAGVALUE_H
#include <chrono>
#include <ctime>
#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct Vec3;
struct GPS5Sample;
struct GPS9Sample;

template <typename  T> class TagValue {

    double timestamp_;
    std::time_t unix_timestamp_;
    T value_;
    std::vector<std::string> units_;
    uint32_t packet_index_, payload_index_;




public:

    TagValue(const uint32_t packet_index, const uint32_t payload_index, const double ts,
        T  val, std::vector<std::string> units) :
    timestamp_(ts), value_(std::move(val)), units_(std::move(units)),
    packet_index_(packet_index),
    payload_index_(payload_index){}

    [[nodiscard]] double timestamp() const { return timestamp_; }
    [[nodiscard]] double unix_timestamp() const { return unix_timestamp_; }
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

    void gps9ToUnixTimestamp()
    {
        using namespace std::chrono;

        // Base epoch: 2000-01-01 00:00:00 UTC
        std::tm base{};
        base.tm_year = 100; // years since 1900 → 2000
        base.tm_mon  = 0;   // January
        base.tm_mday = 1;

        std::time_t epoch2000 = timegm(&base); // seconds since Unix epoch

        // Convert GPS9 fields
        unix_timestamp_ = epoch2000 + static_cast<std::time_t>(value_.days_since_2000) * 86400   // days → seconds
                            + static_cast<std::time_t>(value_.secs_since_midnight);


    }
};



#endif //OVERTELEMETRY_TAGVALUE_H