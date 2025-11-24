//
// Created by lukit on 11/24/25.
//

#pragma once
#ifndef OVERTELEMETRY_MEDIACONTAINER_H
#define OVERTELEMETRY_MEDIACONTAINER_H



#include <QObject>
#include <QString>


extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/pixdesc.h>
}

class MediaContainer final : public QObject {
    Q_OBJECT

public:
    explicit MediaContainer(QObject *parent = nullptr);
    static void probeInputStream(const AVCodecContext* inCodecCtx, const AVStream* inStream);
    bool openSource(const QString& filename);
    // Initialize output context and create audio/video streams
    void initOutput(const QString& filename);
    // Handle packets (video encode, audio copy)
    void handlePacket(AVPacket* pkt, int64_t& frame_index);
    // Finalize and close output
    void finalize() const;
    [[nodiscard]] AVFormatContext* inputCtx() const { return inFmtCtx_; }
    [[nodiscard]] AVFormatContext* outputCtx() const { return outFmtCtx_; }
    [[nodiscard]] AVStream* videoInStream() const { return videoInStream_; }
    [[nodiscard]] AVStream* videoOutStream() const { return videoOutStream_; }
    [[nodiscard]] AVStream* audioOutStream() const { return audioOutStream_; }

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

    void setupVideo(bool useCRF = true, int crfValue = 20, int bitRate = 8000000);

    void setupAudio();

    void handleVideo(AVPacket* pkt, const int64_t& frame_index) const;
    void handleAudio(AVPacket* pkt);
};



#endif //OVERTELEMETRY_MEDIACONTAINER_H