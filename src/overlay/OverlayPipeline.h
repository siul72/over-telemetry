//
// Created by lukit on 11/25/25.
//

#ifndef OVERTELEMETRY_OVERLAYPIPELINE_H
#define OVERTELEMETRY_OVERLAYPIPELINE_H
#include <QString>
extern "C" {
#include <libavutil/frame.h>
#include <libavfilter/avfilter.h>
#include <libavfilter/buffersink.h>
#include <libavfilter/buffersrc.h>
#include <libavutil/pixdesc.h>
}
struct OverlayText {
    QString text;
    int x;
    int y;
    int fontsize;
    QString fontcolor;   // e.g. "white", "yellow", "red@0.5"
    QString fontfile;    // optional: path to .ttf
};

class OverlayPipeline {
public:
    OverlayPipeline(int width, int height, AVRational timeBase, int pixFmt);
    ~OverlayPipeline();

    void addText(const OverlayText& text);
    void buildGraph();
    void pushFrame(AVFrame* frame) const;
    AVFrame* pullFrame() const;

private:

    AVFilterGraph* graph_{};
    AVFilterContext* mainSrcCtx_{};
    AVFilterContext* sinkCtx_{};
    std::vector<OverlayText> texts_;
    int width_;
    int height_;
    AVRational timeBase_;

    int pix_fmt_;
};


#endif //OVERTELEMETRY_OVERLAYPIPELINE_H