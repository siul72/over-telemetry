//
// Created by lukit on 11/26/25.
//

#include "FrameDecimator.h"

FrameDecimator::FrameDecimator(const double input_fps, const double output_fps)
        : in_fps_(input_fps),
          out_fps_(output_fps),
          ratio_(input_fps / output_fps),
          accumulator_(0.0),
          outputIndex_(0)
{}

// Decide whether to keep the current input frame
bool FrameDecimator::keep()
{
    accumulator_ += 1.0;

    if (accumulator_ >= ratio_) {
        accumulator_ -= ratio_;
        return true;
    }
    return false;
}