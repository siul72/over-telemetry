//
// Created by lukit on 11/9/25.
//

#include "Tag.h"

Tag::Tag(std::string fourcc, std::string type, double sampleRate, std::vector<TagValue> values)
        : fourcc_(std::move(fourcc)),
          type_(std::move(type)),
          sampleRate_(sampleRate),
          values_(std::move(values)) {}
