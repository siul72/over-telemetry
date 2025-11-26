//
// Created by lukit on 11/26/25.
//

#ifndef OVERTELEMETRY_FRAMEDECIMATOR_H
#define OVERTELEMETRY_FRAMEDECIMATOR_H

#pragma once
#include <cmath>

class FrameDecimator
{
public:
    FrameDecimator(double input_fps, double output_fps);

    // Decide whether to keep the current input frame
    bool keep();

    // Returns the next output PTS index (0,1,2,3...)
    int64_t nextOutputPts(){ return outputIndex_++;}
    [[nodiscard]] double inputFps() const { return in_fps_; }
    [[nodiscard]] double outputFps() const { return out_fps_; }

private:
    double in_fps_;
    double out_fps_;
    double ratio_;
    double accumulator_;
    int64_t outputIndex_;
};


#endif //OVERTELEMETRY_FRAMEDECIMATOR_H