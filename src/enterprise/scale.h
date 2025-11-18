//
// Created by lukit on 11/18/25.
//

#ifndef OVERTELEMETRY_SCALE_H
#define OVERTELEMETRY_SCALE_H

// Scale.h
#pragma once
#include <vector>

struct Scale {
    std::vector<double> fields;

    Scale(std::initializer_list<double> init) : fields(init) {}
};


#endif //OVERTELEMETRY_SCALE_H