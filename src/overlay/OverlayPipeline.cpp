//
// Created by lukit on 11/25/25.
//

#include "OverlayPipeline.h"

#include <iostream>
#include <stdexcept>


OverlayPipeline::OverlayPipeline(int width, int height, AVRational timeBase, int pixFmt)
    : graph_(avfilter_graph_alloc()),
      mainSrcCtx_(nullptr),
      sinkCtx_(nullptr),
      width_(width),
      height_(height),
      timeBase_(timeBase), pix_fmt_(pixFmt)
{
    if (!graph_) throw std::runtime_error("Could not allocate filter graph");
}

OverlayPipeline::~OverlayPipeline() {
    if (graph_) avfilter_graph_free(&graph_);
}

void OverlayPipeline::addText(const OverlayText& text) {
    texts_.push_back(text);
}

void OverlayPipeline::buildGraph() {
    const AVFilter* bufferSrc = avfilter_get_by_name("buffer");
    const AVFilter* bufferSink = avfilter_get_by_name("buffersink");
    const char* pixFmtName = av_get_pix_fmt_name(static_cast<AVPixelFormat>(pix_fmt_));
    if (!pixFmtName) throw std::runtime_error("Unknown pixel format");
    char args[256];

    snprintf(args, sizeof(args),
         "video_size=%dx%d:pix_fmt=%s:time_base=%d/%d:pixel_aspect=1/1",
         width_, height_, pixFmtName,
         timeBase_.num, timeBase_.den);

    if (avfilter_graph_create_filter(&mainSrcCtx_, bufferSrc, "in", args, nullptr, graph_) < 0)
        throw std::runtime_error("Could not create buffer source");

    if (avfilter_graph_create_filter(&sinkCtx_, bufferSink, "out", nullptr, nullptr, graph_) < 0)
        throw std::runtime_error("Could not create buffer sink");

    // Build filter description string
    std::string filterDesc = "[in]";
    std::string lastLabel = "in";

    for (size_t i = 0; i < texts_.size(); ++i) {
        std::string tmpLabel = (i == texts_.size() - 1) ? "out" : "tmp" + std::to_string(i);

        filterDesc += "drawtext=text='" + texts_[i].text.toStdString() +
                      "':x=" + std::to_string(texts_[i].x) +
                      ":y=" + std::to_string(texts_[i].y) +
                      ":fontsize=" + std::to_string(texts_[i].fontsize) +
                      ":fontcolor=" + texts_[i].fontcolor.toStdString();

        if (!texts_[i].fontfile.isEmpty()) {
            filterDesc += ":fontfile=" + texts_[i].fontfile.toStdString();
        }

        filterDesc += "[" + tmpLabel + "]";
        if (i < texts_.size() - 1) filterDesc += ";[" + tmpLabel + "]";
        lastLabel = tmpLabel;
    }

    if (texts_.empty()) {
        filterDesc += "[out]"; // no text overlays, just pass through
    }

    // Debug print
    //std::cerr << "FilterDesc: " << filterDesc << std::endl;

    AVFilterInOut* inputs  = avfilter_inout_alloc();
    AVFilterInOut* outputs = avfilter_inout_alloc();

    inputs->name        = av_strdup("out");
    inputs->filter_ctx  = sinkCtx_;
    inputs->pad_idx     = 0;
    inputs->next        = nullptr;

    outputs->name       = av_strdup("in");
    outputs->filter_ctx = mainSrcCtx_;
    outputs->pad_idx    = 0;
    outputs->next       = nullptr;

    if (avfilter_graph_parse_ptr(graph_, filterDesc.c_str(), &inputs, &outputs, nullptr) < 0)
        throw std::runtime_error("Could not parse filter graph");

    if (avfilter_graph_config(graph_, nullptr) < 0)
        throw std::runtime_error("Could not configure filter graph");

    avfilter_inout_free(&inputs);
    avfilter_inout_free(&outputs);
}


void OverlayPipeline::pushFrame(AVFrame* frame) const
{
    if (av_buffersrc_add_frame(mainSrcCtx_, frame) < 0)
        throw std::runtime_error("Error feeding main frame");
}

AVFrame* OverlayPipeline::pullFrame() const
{
    AVFrame* filtFrame = av_frame_alloc();
    if (av_buffersink_get_frame(sinkCtx_, filtFrame) >= 0)
        return filtFrame;
    av_frame_free(&filtFrame);
    return nullptr;
}
