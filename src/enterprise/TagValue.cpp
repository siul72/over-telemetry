//
// Created by lukit on 11/9/25.
//

#include "TagValue.h"

TagValue::TagValue(double relativeTimestamp,
                   double value,
                   const std::string& valueType)
    : relativeTimestamp(relativeTimestamp),
      value(value),
      valueType(valueType) {}
