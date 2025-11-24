//
// Created by lukit on 11/24/25.
//

#include "MediaContainer.h"
#include <stdexcept>
#include <iostream>


#include "layout/OverlayRender.h"


MediaContainer::MediaContainer(QObject *parent):QObject(parent) {}

void MediaContainer::probeInputStream(const AVCodecContext* inCodecCtx, const AVStream* inStream) {
    std::cout << "=== Input Stream Probe ===\n";
    std::cout << "Codec: " << avcodec_get_name(inCodecCtx->codec_id) << "\n";
    std::cout << "Resolution: " << inCodecCtx->width << "x" << inCodecCtx->height << "\n";
    std::cout << "Pixel Format: "
        << av_get_pix_fmt_name(inCodecCtx->pix_fmt) << "\n";
    std::cout << "Framerate: "
        << inCodecCtx->framerate.num << "/" << inCodecCtx->framerate.den << "\n";
    std::cout << "Time Base: "
        << inStream->time_base.num << "/" << inStream->time_base.den << "\n";
    std::cout << "Duration (stream): " << inStream->duration << "\n";
    std::cout << "==========================\n";
}

bool MediaContainer::openSource(const QString& filename) {
    if (avformat_open_input(&inFmtCtx_, filename.toStdString().c_str(), nullptr, nullptr) < 0) {
        emit errorOccurred("Could not open input file");
        return false;
    }
    if (avformat_find_stream_info(inFmtCtx_, nullptr) < 0) {
        emit errorOccurred("Could not find stream info");
        avformat_close_input(&inFmtCtx_);
        return false;
    }

    // Probe: print basic info for test
    //av_dump_format(inFmtCtx_, 0, filename.toStdString().c_str(), 0);

    return true;
}

void MediaContainer::initOutput(const QString& filename) {
    if (avformat_alloc_output_context2(&outFmtCtx_, nullptr, nullptr, filename.toStdString().c_str()) < 0) {
        emit errorOccurred("Could not allocate output context");
        throw std::runtime_error("Could not allocate output context");
    }

    if (!(outFmtCtx_->oformat->flags & AVFMT_NOFILE)) {
        if (avio_open(&outFmtCtx_->pb, filename.toStdString().c_str(), AVIO_FLAG_WRITE) < 0) {
            emit errorOccurred("Could not open output file");
            throw std::runtime_error("Could not open output file");
        }
    }

    setupVideo();
    setupAudio();

    if (avformat_write_header(outFmtCtx_, nullptr) < 0) {
        emit errorOccurred("Error writing header");
        throw std::runtime_error("Error writing header");
    }
}

void MediaContainer::handlePacket(AVPacket* pkt, int64_t& frame_index) {
    if (pkt->stream_index == videoInIndex_) {
        handleVideo(pkt, frame_index);
        ++frame_index;
    } else if (audioInIndex_ >= 0 && pkt->stream_index == audioInIndex_) {
        handleAudio(pkt);
    } else {
        av_packet_unref(pkt);
    }
}

void MediaContainer::finalize() const
{
    av_write_trailer(outFmtCtx_);
    if (!(outFmtCtx_->oformat->flags & AVFMT_NOFILE))
        avio_closep(&outFmtCtx_->pb);
    avformat_free_context(outFmtCtx_);
}

void MediaContainer::setupVideo(const bool useCRF ,  const int crfValue  ,  const int bitRate) {
    if (!inFmtCtx_) {
        // Fresh config: create new video stream with defaults
        videoOutStream_ = avformat_new_stream(outFmtCtx_, nullptr);
        if (!videoOutStream_) throw std::runtime_error("Failed to allocate video stream");
        const AVCodec* encoder = avcodec_find_encoder(AV_CODEC_ID_H264);
        if (!encoder) throw std::runtime_error("libx264 encoder not found");
        outCodecCtx_ = avcodec_alloc_context3(encoder);
        outCodecCtx_->width     = 1920;
        outCodecCtx_->height    = 1080;
        outCodecCtx_->pix_fmt   = AV_PIX_FMT_YUV420P;
        outCodecCtx_->time_base = AVRational{1, 30};

        // GOP / B-frames
        outCodecCtx_->gop_size     = 50; // one keyframe per second at 50 fps
        outCodecCtx_->max_b_frames = 2;
        outCodecCtx_->keyint_min   = 1;

        AVDictionary* opts = nullptr;
        av_dict_set(&opts, "preset", "slow", 0);
        av_dict_set(&opts, "tune", "film", 0);

        if (useCRF) {
            // Quality mode
            av_dict_set(&opts, "crf", std::to_string(crfValue).c_str(), 0);
            // Do NOT set bit_rate in CRF mode
        } else {
            // Bitrate mode
            outCodecCtx_->bit_rate = bitRate;
            // Do NOT set crf in bitrate mode
        }

        const int ret = avcodec_open2(outCodecCtx_, encoder, &opts);
        av_dict_free(&opts);
        if (ret < 0) {
            char err_buffer[256];
            av_strerror(ret, err_buffer, sizeof(err_buffer));
            throw std::runtime_error(std::string("Could not open libx264 encoder: ") + err_buffer);
        }

        avcodec_parameters_from_context(videoOutStream_->codecpar, outCodecCtx_);
        return;
    }

    videoInIndex_ = av_find_best_stream(inFmtCtx_, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
    if (videoInIndex_ < 0) throw std::runtime_error("No video stream found");
    videoInStream_ = inFmtCtx_->streams[videoInIndex_];

    const AVCodec* decoder = avcodec_find_decoder(videoInStream_->codecpar->codec_id);

    inCodecCtx_ = avcodec_alloc_context3(decoder);
    if (avcodec_parameters_to_context(inCodecCtx_, videoInStream_->codecpar) < 0)
        throw std::runtime_error("Failed to copy codec parameters");
    if (avcodec_open2(inCodecCtx_, decoder, nullptr) < 0)
        throw std::runtime_error("Failed to open decoder");

    // Create output stream + encoder
    videoOutStream_ = avformat_new_stream(outFmtCtx_, nullptr);
    const AVCodec* encoder = avcodec_find_encoder(AV_CODEC_ID_H264);
    outCodecCtx_ = avcodec_alloc_context3(encoder);
    outCodecCtx_->width     = videoInStream_->codecpar->width;
    outCodecCtx_->height    = videoInStream_->codecpar->height;
    outCodecCtx_->pix_fmt   = AV_PIX_FMT_YUV420P;
    outCodecCtx_->time_base = videoInStream_->time_base;

    // Pixel format (libx264 supports yuvj420p)
    outCodecCtx_->pix_fmt = inCodecCtx_->pix_fmt;

    // Framerate and time base
    AVRational srcFps = (inCodecCtx_->framerate.num > 0)
                        ? inCodecCtx_->framerate
                        : av_guess_frame_rate(inFmtCtx_, videoInStream_, nullptr);
    if (srcFps.num == 0) srcFps = {50, 1};
    outCodecCtx_->framerate = srcFps;
    outCodecCtx_->time_base = av_inv_q(srcFps);
    videoOutStream_->time_base   = outCodecCtx_->time_base;

    // GOP / B-frames
    outCodecCtx_->gop_size     = 50; // one keyframe per second at 50 fps
    outCodecCtx_->max_b_frames = 2;
    outCodecCtx_->keyint_min   = 1;

    AVDictionary* opts = nullptr;
    av_dict_set(&opts, "preset", "slow", 0);
    av_dict_set(&opts, "tune", "film", 0);

    if (useCRF) {
        // Quality mode
        av_dict_set(&opts, "crf", std::to_string(crfValue).c_str(), 0);
        // Do NOT set bit_rate in CRF mode
    } else {
        // Bitrate mode
        outCodecCtx_->bit_rate = bitRate;
        // Do NOT set crf in bitrate mode
    }

    const int ret = avcodec_open2(outCodecCtx_, encoder, &opts);
    av_dict_free(&opts);
    if (ret < 0) {
        char err_buffer[256];
        av_strerror(ret, err_buffer, sizeof(err_buffer));
        throw std::runtime_error(std::string("Could not open libx264 encoder: ") + err_buffer);
    }

    if (avcodec_parameters_from_context(videoOutStream_->codecpar, outCodecCtx_) < 0)
        throw std::runtime_error("Could not copy codec parameters");

    probeInputStream(inCodecCtx_, videoInStream_);
}


void MediaContainer::setupAudio() {
    if (!inFmtCtx_) return; // no source, skip
    audioInIndex_ = av_find_best_stream(inFmtCtx_, AVMEDIA_TYPE_AUDIO, -1, -1, nullptr, 0);
    if (audioInIndex_ < 0) return;
    audioInStream_ = inFmtCtx_->streams[audioInIndex_];
    audioOutStream_ = avformat_new_stream(outFmtCtx_, nullptr);
    if (!audioOutStream_) throw std::runtime_error("Failed to allocate audio stream");
    if (avcodec_parameters_copy(audioOutStream_->codecpar, audioInStream_->codecpar) < 0)
        throw std::runtime_error("Failed to copy audio codec parameters");
    audioOutStream_->codecpar->codec_tag = 0;
    audioOutStream_->time_base = audioInStream_->time_base;

}

void MediaContainer::handleVideo(AVPacket* pkt, const int64_t& frame_index) const
{
    // Send packet to decoder

    if (avcodec_send_packet(inCodecCtx_, pkt) == 0) {
        av_packet_unref(pkt);

        AVFrame* frame_ = av_frame_alloc();
        // Receive decoded frames
        while (avcodec_receive_frame(inCodecCtx_, frame_) == 0) {
            // ✅ Apply overlay directly on decoded frame
            //OverlayRender::overlayPlacement(frame_);
            OverlayRender::drawSolidSquare(frame_, "#FF0000", 50, 0, 0);    // red square top-left
            OverlayRender::drawSolidSquare(frame_, "#00FF00", 50, 50, 0); // green square at (200,100)
            OverlayRender::drawSolidSquare(frame_, "#0000FF", 100, 0, 50); // blue square at (500,300)

            // Rescale PTS from input to output time_base
            int64_t dstPts = (frame_->pts != AV_NOPTS_VALUE)
                                 ? av_rescale_q(frame_->pts, videoInStream_->time_base, outCodecCtx_->time_base)
                                 : frame_index;
            frame_->pts = dstPts;

            // Force I-frame for first frame, else auto
            frame_->pict_type = (frame_index == 0)
                                    ? AV_PICTURE_TYPE_I
                                    : AV_PICTURE_TYPE_NONE;

            // Send frame to encoder
            if (avcodec_send_frame(outCodecCtx_, frame_) == 0) {
                AVPacket* outPkt = av_packet_alloc();
                while (avcodec_receive_packet(outCodecCtx_, outPkt) == 0) {
                    // Rescale timestamps to output stream
                    av_packet_rescale_ts(outPkt,
                                         outCodecCtx_->time_base,
                                         videoOutStream_->time_base);
                    outPkt->stream_index = videoOutStream_->index;

                    // Write to muxer
                    av_interleaved_write_frame(outFmtCtx_, outPkt);
                    av_packet_unref(outPkt);
                }
                av_packet_free(&outPkt);
            }

            av_frame_unref(frame_);
            //++frame_index;
        }
    } else {
        av_packet_unref(pkt);
    }
}

void MediaContainer::handleAudio(AVPacket* pkt) {
    av_packet_make_refcounted(pkt);

    if (pkt->pts == AV_NOPTS_VALUE) pkt->pts = audioNextPts_;
    if (pkt->dts == AV_NOPTS_VALUE) pkt->dts = audioNextDts_;
    if (pkt->duration <= 0) pkt->duration = 1024; // AAC default frame size

    audioNextPts_ = pkt->pts + pkt->duration;
    audioNextDts_ = pkt->dts + pkt->duration;

    av_packet_rescale_ts(pkt, audioInStream_->time_base, audioOutStream_->time_base);
    pkt->stream_index = audioOutStream_->index;

    if (av_interleaved_write_frame(outFmtCtx_, pkt) < 0) {
        emit errorOccurred("Error writing audio packet");
    }

    av_packet_unref(pkt);
}


