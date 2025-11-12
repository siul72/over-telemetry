//
// Created by lukit on 11/9/25.
//

#include "TagValue.h"

TagValue::TagValue(double ts, double val, std::string type): timestamp_(ts), value_(val), type_(std::move(type)) {}
