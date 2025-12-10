
#include "TelemetrySynchronizer.h"


TelemetrySynchronizer::TelemetrySynchronizer(const QMap<double, TelemetryFrame>& timeline,
                          AVStream* inStream,int64_t* frame_index,
                          Mode mode)
    : timeline_(timeline),
      inStream_(inStream),
      mode_(mode),
      fps_(0.0),
      offset_(0.0),
frame_index(frame_index)
{
    it_ = timeline_.cbegin();

    if (inStream_) {
        fps_ = av_q2d(av_guess_frame_rate(nullptr, inStream_, nullptr));
        if (fps_ <= 0.0) fps_ = 25.0;// fallback
        fps_ = 25.0;
    }

    // Align first video second with first telemetry Unix timestamp
    if (!timeline_.isEmpty()) {
        const double first_unix = timeline_.firstKey();
        constexpr double firstVideoSec = 0.0; // assume first frame starts at 0
        offset_ = first_unix - firstVideoSec;
    }
}

QString TelemetrySynchronizer::variantToString(const TelemetryKeyHelper::TelemetryKey key,
                                               const QVariant& v) {
    switch (key) {
    case TelemetryKeyHelper::TelemetryKey::Speed3D:
    case TelemetryKeyHelper::TelemetryKey::Speed2D:
        //return QString::number(v.toDouble(), 'f', 2);
        return QString("%1").arg(v.toDouble(), 5, 'f', 2, QChar('0'));


    case TelemetryKeyHelper::TelemetryKey::HeartRate:
    case TelemetryKeyHelper::TelemetryKey::Cadence:
        return QString::number(v.toInt());

    case TelemetryKeyHelper::TelemetryKey::Altitude:
        //return QString::number(v.toDouble(), 'f', 3);
        return QString("%1").arg(v.toDouble(), 5, 'f', 1, QChar('0'));

    case TelemetryKeyHelper::TelemetryKey::Coordinates: {
            // assuming you stored it as QPair<double,double>
            auto coords = v.value<QPair<double,double>>();
            return QString("%1,%2")
                .arg(QString::number(coords.first, 'f', 7), QString::number(coords.second, 'f', 7));
    }

    default:
        return v.toString();
    }
}


void TelemetrySynchronizer::updateFrameMetadata(AVFrame* frame) {
    if (timeline_.isEmpty() || !frame) return;

    double ts_sec = 0.0;
    if (mode_ == SyncPTS && frame->pts != AV_NOPTS_VALUE) {
        ts_sec = static_cast<double>(frame->pts) * av_q2d(inStream_->time_base);
    } else {
        ts_sec = static_cast<double>(*frame_index) / fps_;
    }

    // Convert to Unix domain
    const double ts_unix = ts_sec + offset_;

    // Advance iterator until we reach the closest telemetry entry
    while (it_ != timeline_.cend()) {
        auto next = std::next(it_);
        if (next == timeline_.cend() || next.key() > ts_unix) break;
        ++it_;
    }

    // If video starts after telemetry, skip ahead to first matching key
    if (it_ == timeline_.cend()) {
        qDebug() << "No telemetry entry found for ts_unix=" << ts_unix;
        return;
    }

    const TelemetryFrame& telemetry_frame = it_.value();
    for (const auto& [telemetry_key, variant_value] : telemetry_frame) {
        QString value_str = variantToString(telemetry_key, variant_value);
        av_dict_set(&frame->metadata, TelemetryKeyHelper::toString(telemetry_key).toUtf8().constData(),
                    value_str.toUtf8().constData(), 0);
    }



}
