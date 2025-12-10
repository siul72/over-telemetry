//
// Created by lukit on 11/24/25.
//

#include "MediaContainer.h"
#include <stdexcept>
#include <iostream>
#include "CodecInit.h"
#include "layout/LayoutHelps.h"
#include "layout/OverlayRender.h"
#include "overlay/OverlayPipeline.h"

extern "C" {
#include <libavutil/pixdesc.h>
}


MediaContainer::MediaContainer(QObject *parent) : QObject(parent), pipeline_(nullptr)
{
}

void MediaContainer::probeStream(const AVCodecContext* inCodecCtx, const AVStream* inStream) {
    qDebug() << "=== Stream Probe ===\n";
    qDebug()<< "Codec: " << avcodec_get_name(inCodecCtx->codec_id) << "\n";
    qDebug()<< "Resolution: " << inCodecCtx->width << "x" << inCodecCtx->height << "\n";
    qDebug()<< "Pixel Format: "
        << av_get_pix_fmt_name(inCodecCtx->pix_fmt) << "\n";
    qDebug()<< "Framerate: "
        << inCodecCtx->framerate.num << "/" << inCodecCtx->framerate.den << "\n";
    qDebug()<< "Time Base: "
        << inStream->time_base.num << "/" << inStream->time_base.den << "\n";
    qDebug()<< "Duration (stream): " << inStream->duration << "\n";
    qDebug() << "==========================\n";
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

void MediaContainer::initOutput(const RenderMode render_mode, const VideoCodec video_codec, const QString& filename) {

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

    setupVideo(render_mode, video_codec);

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

int MediaContainer::findPreviewStream(const AVFormatContext* av_format_context)
{
    int bestIdx = -1;
    int bestPixels = INT_MAX;
    int foundIndex = -1;
    for (unsigned i = 0; i < av_format_context->nb_streams; ++i) {
        PreviewPolicy policy;
        const AVStream* st = av_format_context->streams[i];
        if (st->codecpar->codec_type != AVMEDIA_TYPE_VIDEO) continue;
        int w = st->codecpar->width;
        int h = st->codecpar->height;
        if (w <= 0 || h <= 0) continue;

        bool withinMax = (w <= policy.maxW && h <= policy.maxH);
        bool aboveMin  = (w >= policy.minW && h >= policy.minH);
        if (withinMax && aboveMin) {
            if (int pixels = w * h; pixels < bestPixels) {
                bestPixels = pixels;
                bestIdx = static_cast<int>(i);
            }
        } else
        {
            qDebug() << "found video stream " << i;
            foundIndex = i;
        }
    }
    if (bestIdx == -1)
    {
        qDebug() << "apply not optimal preview stream " << foundIndex;
        bestIdx = foundIndex;
    }
    return bestIdx;
}

void MediaContainer::setupVideo(const RenderMode render_mode, const VideoCodec video_codec) {

    videoOutStream_ = avformat_new_stream(outFmtCtx_, nullptr);
    if (!videoOutStream_) throw std::runtime_error("Failed to allocate video stream");

    if (inFmtCtx_) {
        if (render_mode == RenderMode::Export)
        {
            videoInIndex_ = av_find_best_stream(inFmtCtx_, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
            if (videoInIndex_ < 0) throw std::runtime_error("No video stream found");
        } else
        {
            videoInIndex_  = findPreviewStream(inFmtCtx_);
        }

        videoInStream_ = inFmtCtx_->streams[videoInIndex_];
        const AVCodec* decoder = avcodec_find_decoder(videoInStream_->codecpar->codec_id);
        inCodecCtx_ = avcodec_alloc_context3(decoder);
        if (avcodec_parameters_to_context(inCodecCtx_, videoInStream_->codecpar) < 0)
            throw std::runtime_error("Failed to copy codec parameters");
        if (avcodec_open2(inCodecCtx_, decoder, nullptr) < 0)
            throw std::runtime_error("Failed to open decoder");
    }
    const CodecInitializer codec_initializer(this);
    outCodecCtx_ = codec_initializer.initCodec(render_mode, video_codec, videoOutStream_, videoInStream_);

    // Detect if resampling is needed
    if (!scaler && CodecInitializer::needsResample(*inCodecCtx_, *outCodecCtx_)) {
        scaler = new FrameScaler(
            inCodecCtx_->width,
            inCodecCtx_->height,
            static_cast<AVPixelFormat>(inCodecCtx_->pix_fmt),
            outCodecCtx_->width,
            outCodecCtx_->height,
            outCodecCtx_->pix_fmt
        );
    } else
    {
        scaler = nullptr;
    }

    const double input_fps = av_q2d(videoInStream_->r_frame_rate);
    const double output_fps = 1.0 * outCodecCtx_->time_base.den / outCodecCtx_->time_base.num;
    frame_decimator_ = new FrameDecimator(input_fps, output_fps);

    probeStream(inCodecCtx_, videoInStream_);
    probeStream(outCodecCtx_, videoOutStream_);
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
    // 1. Send packet to decoder
    if (avcodec_send_packet(inCodecCtx_, pkt) < 0) {
        av_packet_unref(pkt);
        return;
    }
    av_packet_unref(pkt);
    AVFrame* in_frame = av_frame_alloc();

    // 2. Receive decoded frames
    while (avcodec_receive_frame(inCodecCtx_, in_frame) == 0) {

        // --- FRAME RATE DECIMATION (50 → 24) ---
        if (!frame_decimator_->keep()) {
            av_frame_unref(in_frame);
            continue;
        }

        // --- SCALE FIRST ---
        AVFrame* scaled = scaler ? scaler->scale(in_frame) : av_frame_clone(in_frame);
        //av_frame_unref(in_frame);
        //--- Update metadata
        telemetry_sync_->updateFrameMetadata(scaled);
        const AVDictionaryEntry* tag = nullptr;
        while ((tag = av_dict_get(scaled->metadata, "", tag, AV_DICT_IGNORE_SUFFIX))) {
            qDebug() << "Frame metadata:" << tag->key << "=" << tag->value;
        }

        // --- OVERLAY ---
        pipeline_->pushFrame(scaled);
        AVFrame* out_frame = pipeline_->pullFrame();
        if (out_frame == nullptr)
        {
            out_frame = scaled;
        } else
        {
            av_frame_free(&scaled);
        }

        if (!out_frame)
            continue;

        // --- REWRITE PTS TO 24 FPS TIMELINE ---
        const int64_t new_pts = frame_decimator_->nextOutputPts();  // 0,1,2,3...
        out_frame->pts = av_rescale_q(new_pts,
                                     AVRational{1,24},
                                     outCodecCtx_->time_base);

        // Force I-frame for first frame, else auto
        out_frame->pict_type = (frame_index == 0)
                                ? AV_PICTURE_TYPE_I
                                : AV_PICTURE_TYPE_NONE;
        // --- ENCODE ---
        if (avcodec_send_frame(outCodecCtx_, out_frame) == 0) {
            AVPacket* outPkt = av_packet_alloc();
            while (avcodec_receive_packet(outCodecCtx_, outPkt) == 0) {
                av_packet_rescale_ts(outPkt,
                                     outCodecCtx_->time_base,
                                     videoOutStream_->time_base);

                outPkt->stream_index = videoOutStream_->index;
                av_interleaved_write_frame(outFmtCtx_, outPkt);
                av_packet_unref(outPkt);
            }
            av_packet_free(&outPkt);
        }
        av_frame_free(&out_frame);
    }
    av_frame_free(&in_frame);
}

OverlayPipeline* MediaContainer::createSampleOverlay() const
{
    // Send packet to decoder
    const auto pipeline= new OverlayPipeline(outCodecCtx_->coded_width, outCodecCtx_->coded_height,
        videoInStream_->time_base, outCodecCtx_->pix_fmt);
    // Register text widgets_ once

    pipeline->addText({LayoutHelps::escapeForDrawtext("speed3D   :  123  km/h"), 1, 1, 12, "white", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"});
    pipeline->addText({LayoutHelps::escapeForDrawtext("elevation:  1200 m ASL"), 1, 14, 12, "red", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"});
    // Build the filter graph
    //pipeline.buildWidgetGraph();
    pipeline->buildTextGraph();
    return pipeline;
}

OverlayPipeline* MediaContainer::createWidgetOverlay(const QList<OverlayWidget>& widgets) const
{
    const int W = outCodecCtx_->coded_width;
    const int H = outCodecCtx_->coded_height;

    const auto pipeline = new OverlayPipeline(W, H, videoInStream_->time_base,  outCodecCtx_->pix_fmt);

    // Track last positions per side
    uint64_t lastTopX    = 0;
    uint64_t lastBottomX = 0;
    uint64_t lastLeftY   = 0;
    uint64_t lastRightY  = 0;
    uint64_t constY    = 0;

    for (const OverlayWidget& widget : widgets)
    {
        if (!widget.visible)
            continue;

        // Convert relative to absolute

        const uint64_t w = static_cast<int>(std::ceil(widget.relWidth  * W));
        const uint64_t h = static_cast<int>(std::ceil(widget.relHeight * H));
        uint64_t x, y;

        if (widget.position == "top") {

            if (widget.order == 1) {
                x = static_cast<int>(std::ceil(widget.relX * W));
                constY = y = static_cast<int>(std::ceil(widget.relY * H));
            } else {
                x = lastTopX + widget.margin;
                y = constY;
            }
            lastTopX = x + w + widget.padding;
        }
        else if (widget.position == "bottom") {
            y = H - h - widget.margin; // constant
            if (widget.order == 1) {
                x = static_cast<int>(std::ceil(widget.relX * W));
            } else {
                x = lastBottomX + widget.margin;
            }
            lastBottomX = x + w + widget.padding;
        }
        else if (widget.position == "left") {
            x = static_cast<int>(std::ceil(widget.relX * W));
            if (widget.order == 1) {
                y = static_cast<int>(widget.relY * H);
            } else {
                y = lastLeftY + widget.margin;
            }
            lastLeftY = y + h + widget.padding;
        }
        else if (widget.position == "right") {
            x = W - w - widget.margin; // constant
            if (widget.order == 1) {
                y = static_cast<int>(std::ceil(widget.relY * H));
            } else {
                y = lastRightY + widget.margin;
            }
            lastRightY = y + h + widget.padding;
        } else
        {
            continue;
        }

        // Add to pipeline (simplified)
        pipeline->addWidget(widget, static_cast<int>(x), static_cast<int>(y),
            static_cast<int>(w), static_cast<int>(h));
    }

    pipeline->buildWidgetGraph();
    return pipeline;
}

/*

void MediaContainer::handleVideo(AVPacket* pkt, const int64_t& frame_index) const
{
    // Send packet to decoder
    OverlayPipeline pipeline(outCodecCtx_->coded_width, outCodecCtx_->coded_height,
        videoInStream_->time_base, inCodecCtx_->pix_fmt);
    // Register text widgets_ once
    pipeline.addText({"speed3D  123 km/h", 50, 100, 50, "white", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"});
    pipeline.addText({"elevation 456 m", 50, 200, 50, "yellow", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"});
    // Build the filter graph
    pipeline.buildWidgetGraph();

    if (avcodec_send_packet(inCodecCtx_, pkt) == 0) {
        av_packet_unref(pkt);

        AVFrame* frame_ = av_frame_alloc();
        // Receive decoded frames
        while (avcodec_receive_frame(inCodecCtx_, frame_) == 0) {
            frame_ = scaler ? scaler->scale(frame_) : frame_;
            pipeline.pushFrame(frame_);
            AVFrame* out_frame = pipeline.pullFrame();
            av_frame_unref(frame_);
            if (!out_frame) {
                // If filter graph didn’t produce a frame, skip
                continue;
            }
            // Rescale PTS from input to output time_base
            int64_t dstPts = (out_frame->pts != AV_NOPTS_VALUE)
                                 ? av_rescale_q(out_frame->pts, videoInStream_->time_base, outCodecCtx_->time_base)
                                 : frame_index;
            out_frame->pts = dstPts;

            // Force I-frame for first frame, else auto
            out_frame->pict_type = (frame_index == 0)
                                    ? AV_PICTURE_TYPE_I
                                    : AV_PICTURE_TYPE_NONE;

            // Send frame to encoder
            if (avcodec_send_frame(outCodecCtx_, out_frame) == 0) {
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
            av_frame_unref(out_frame);

        }
    } else {
        av_packet_unref(pkt);
    }
}
*/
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


