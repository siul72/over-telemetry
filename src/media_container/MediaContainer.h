//
// Created by lukit on 11/24/25.
//

#pragma once
#ifndef OVERTELEMETRY_MEDIACONTAINER_H
#define OVERTELEMETRY_MEDIACONTAINER_H


#include <QList>
#include <QObject>
#include <QString>

#include "CodecInit.h"
#include "FrameDecimator.h"
#include "FrameScaler.h"
#include "TelemetrySynchronizer.h"
#include "../overlay/OverlayWidget.h"
#include "overlay/OverlayPipeline.h"
#include "overlay/VideoOverlay.h"


extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>

}

struct PreviewPolicy {
    int maxW = 1280;
    int maxH = 720;
    int minW = 640;
    int minH = 360;
    // add allowed codecs/pix_fmts if needed
};

class MediaContainer final : public QObject {
    Q_OBJECT

public:
    explicit MediaContainer(QObject *parent = nullptr);
    static void probeStream(const AVCodecContext* inCodecCtx, const AVStream* inStream);
    bool openSource(const QString& filename);
    // Initialize output context and create audio/video streams
    void initOutput(RenderMode render_mode, VideoCodec video_codec, const QString& filename);
    // Handle packets (video encode, audio copy)
    void handlePacket(AVPacket* pkt, int64_t& frame_index);
    // Finalize and close output
    void finalize() const;

    //setters
    void setInputContext(AVFormatContext* in_format_context)
    {
        inFmtCtx_ = in_format_context;
    };
    OverlayPipeline* pipeline_;
    TelemetrySynchronizer* telemetry_sync_ = nullptr;
    //getters
    [[nodiscard]] AVFormatContext* inputCtx() const { return inFmtCtx_; }
    [[nodiscard]] AVFormatContext* outputCtx() const { return outFmtCtx_; }
    [[nodiscard]] AVStream* videoInStream() const { return videoInStream_; }
    [[nodiscard]] AVStream* videoOutStream() const { return videoOutStream_; }
    [[nodiscard]] AVStream* audioOutStream() const { return audioOutStream_; }
    [[nodiscard]] OverlayPipeline* createWidgetOverlay(const QList<OverlayWidget>& widgets) const;
    [[nodiscard]] OverlayPipeline* createSampleOverlay() const;

    signals:
        void errorOccurred(const QString& message);
        void progressUpdated(int frameIndex, int totalFrames);

private:
    AVFormatContext* inFmtCtx_ = nullptr;
    AVFormatContext* outFmtCtx_ = nullptr;

    // Video
    int videoInIndex_ = -1;
    AVStream* videoInStream_ = nullptr;
    AVStream* videoOutStream_ = nullptr;
    AVCodecContext* inCodecCtx_ = nullptr;
    AVCodecContext* outCodecCtx_ = nullptr;

    // Audio
    int audioInIndex_ = -1;
    AVStream* audioInStream_ = nullptr;
    AVStream* audioOutStream_ = nullptr;
    int64_t audioNextPts_ = 0;
    int64_t audioNextDts_ = 0;
    FrameScaler* scaler = nullptr;
    FrameDecimator* frame_decimator_ = nullptr;


    static int findPreviewStream(const AVFormatContext* av_format_context);
    void setupVideo(RenderMode render_mode, VideoCodec video_codec);
    void setupAudio();
    void handleVideo(AVPacket* pkt, const int64_t& frame_index) const;




    void handleAudio(AVPacket* pkt);

};



#endif //OVERTELEMETRY_MEDIACONTAINER_H