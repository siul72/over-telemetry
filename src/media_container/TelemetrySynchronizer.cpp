//
// Created by lukit on 12/7/25.
//

#include "TelemetrySynchronizer.h"


TelemetrySynchronizer::TelemetrySynchronizer(const QMap<double, TelemetryFrame>& timeline,
                                             AVStream* inStream, int64_t* frame_index,
                                             Mode mode)
    : timeline_(timeline),
      inStream_(inStream),
       mode_(mode),
      fps_(0.0),
      frame_index(frame_index)
{
    it_ = timeline_.begin();
    if (inStream_) {
        fps_ = av_q2d(av_guess_frame_rate(nullptr, inStream_, nullptr));
        if (fps_ <= 0.0) {
            fps_ = 25.0; // fallback default
        }
    }
}

void TelemetrySynchronizer::updateFrameMetadata(AVFrame* frame) {
    if (timeline_.isEmpty() || !frame) return;

    double tsSec = 0.0;

    if (mode_ == SyncPTS && frame->pts != AV_NOPTS_VALUE) {
        tsSec = frame->pts * av_q2d(inStream_->time_base);
    } else {
        if (frame_index != nullptr)
        {
            tsSec = static_cast<int64_t>(*frame_index) / fps_;
        }

    }

    // Advance iterator only as needed
    while (it_ != timeline_.cend()) {
        auto next = std::next(it_);
        if (next == timeline_.cend() || next.key() > tsSec) break;
        ++it_;
    }

    const TelemetryFrame& tf = it_.value();

    auto speedIt = tf.find(TelemetryKeyHelper::TelemetryKey::Speed3D);
    if (speedIt != tf.end()) {
        bool ok = false;
        const int speedVal = speedIt->second.toInt(&ok);
        if (ok) {
            const QString speedStr = QString("%1").arg(speedVal, 4, 10, QChar('0'));
            av_dict_set(&frame->metadata, "speed", speedStr.toUtf8().constData(), 0);
        }
    }
}
