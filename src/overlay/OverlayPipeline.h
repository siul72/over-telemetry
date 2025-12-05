//
// Created by lukit on 11/25/25.
//

#ifndef OVERTELEMETRY_OVERLAYPIPELINE_H
#define OVERTELEMETRY_OVERLAYPIPELINE_H
#include <QString>

#include "OverlayElement.h"
#include "OverlayWidget.h"

extern "C" {
#include <libavutil/frame.h>
#include <libavfilter/avfilter.h>


}

#include <iostream>
#include <stdexcept>

struct OverlayText {
    QString text;
    int x;
    int y;
    int fontsize;
    QString fontcolor;   // e.g. "white", "yellow", "red@0.5"
    QString font_file;    // optional: path to .ttf
};

class OverlayPipeline {
public:
    OverlayPipeline(int width, int height, AVRational timeBase, int pixFmt);

    ~OverlayPipeline();

    void addText(const OverlayText& text);
    void buildWidgetGraph();
    void buildTextGraph();

    static QString makeFilterForElement(const OverlayElement& el, const QString& inLabel, const QString& outLabel);
    void pushFrame(AVFrame* frame) const;
    [[nodiscard]] AVFrame* pullFrame() const;
    void addWidget(const OverlayWidget& widget, int x_pos, int y_pos, int width, int height);

private:

    AVFilterGraph* graph_{};
    AVFilterContext* mainSrcCtx_{};
    AVFilterContext* sinkCtx_{};
    std::vector<OverlayText> texts_;
    int width_;
    int height_;
    AVRational timeBase_;
    QList<OverlayElement> elements_;
    static QString buildIconFilter(const OverlayElement& el, const QString& outLabel);

    int pix_fmt_;
};


#endif //OVERTELEMETRY_OVERLAYPIPELINE_H