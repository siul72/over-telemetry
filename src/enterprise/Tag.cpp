//
// Created by lukit on 11/9/25.
//

#include "Tag.h"

Tag::Tag(const std::string& fourCC,
         const std::string& type,
         double sampleRateHz,
         const std::vector<TagValue>& values)
    : fourCC(fourCC),
      type(type),
      sampleRateHz(sampleRateHz),
      values(values) {}
