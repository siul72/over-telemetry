
#include "OverlayPipeline.h"
#include "layout/LayoutHelps.h"

extern "C" {
#include <libavfilter/avfilter.h>
#include <libavfilter/buffersrc.h>
#include <libavfilter/buffersink.h>
#include <libavutil/pixdesc.h>
}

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

inline int scaleToRect(double rel, int rectDim) {
    return static_cast<int>(std::ceil(rel * rectDim));
}

QString OverlayPipeline::buildIconFilter(const OverlayElement& el, const QString& outLabel)
{
    // --- Icon overlay ---
    QString icon_filter = "";
/*
    if (!el.iconPath.isEmpty())
    {
        const QString ffmpegPath = LayoutHelps::resolveResourcePath(el.iconPath);
        icon_filter += QString("movie=%1[icon_%2];[%2_box][icon_%2]overlay=x=%3:y=%4[%2_icon];") .arg(ffmpegPath) .arg(outLabel) .arg(el.iconPos.x()) .arg(el.iconPos.y());
    } else {
        // If no icon, just pass through
        icon_filter += QString("[%1_box]null[%1_icon];").arg(outLabel);
    }*/

    // --- Icon overlay ---
    if (!el.iconPath.isEmpty()) {
        const QString ffmpegPath = LayoutHelps::resolveResourcePath(el.iconPath);

        int iconBoxH = static_cast<int>(el.rect.height() * 0.9);
        // Width auto-calculated to preserve aspect ratio
        // (-2 tells FFmpeg to keep aspect ratio and round to even)
        icon_filter  += QString("movie=%1,scale=-2:%2:force_original_aspect_ratio=decrease,setsar=1[icon_%3];"
                        "[%3_box][icon_%3]overlay=x=%4:y=%5[%3_icon];")
                    .arg(ffmpegPath)
                    .arg(iconBoxH)
                    .arg(outLabel)
                    .arg(el.iconPos.x())
                    .arg(el.iconPos.y());
    } else {
        icon_filter  += QString("[%1_box]null[%1_icon];").arg(outLabel);
    }


    return icon_filter;
}

QString OverlayPipeline::makeFilterForElement(const OverlayElement& el, const QString& inLabel,  const QString& outLabel)
{
    // --- Rectangle background ---
    const auto color = el.bgColor.isEmpty() ? "0x000000AA" : el.bgColor;
    QString desc = QString("[%1]drawbox=x=%2:y=%3:w=%4:h=%5:color=%6:t=fill[%7_box];")
                   .arg(inLabel)
                   .arg(el.rect.x())
                   .arg(el.rect.y())
                   .arg(el.rect.width())
                   .arg(el.rect.height())
                   .arg(color, outLabel);

    // --- Icon overlay ---
    desc += buildIconFilter(el, outLabel);

    // --- Value text (from metadata) ---
    desc += QString("[%1_icon]drawtext=text='%{metadata\\:%2}':x=%3:y=%4:"
        "fontcolor=white:fontsize=%5:fontfile=%6[%1_val];")
                .arg(outLabel)
                .arg(TelemetryKeyHelper::toString(el.key))   // dynamic metadata key
                .arg(el.valuePos.x())
                .arg(el.valuePos.y())
                .arg(el.valueFontSize).arg(el.fontPath);

    // --- Units text ---
    desc += QString("[%1_val]drawtext=text='%2':x=%3:y=%4"
        ":fontcolor=yellow:fontsize=%5:fontfile=%6[%1];")
                .arg(outLabel, el.unitText)
                .arg(el.unitPos.x())
                .arg(el.unitPos.y()).arg(el.unitFontSize).arg(el.fontPath);

    return desc;
}

void OverlayPipeline::buildWidgetGraph()
{
    const AVFilter* bufferSrc  = avfilter_get_by_name("buffer");
    const AVFilter* bufferSink = avfilter_get_by_name("buffersink");
    const char* pixFmtName     = av_get_pix_fmt_name(static_cast<AVPixelFormat>(pix_fmt_));
    if (!pixFmtName)
        throw std::runtime_error("Unknown pixel format");

    const QString args = QString("video_size=%1x%2:pix_fmt=%3:time_base=%4/%5:pixel_aspect=1/1")
                   .arg(width_)
                   .arg(height_)
                   .arg(pixFmtName)
                   .arg(timeBase_.num)
                   .arg(timeBase_.den);

    if (avfilter_graph_create_filter(&mainSrcCtx_, bufferSrc, "in",
                                     args.toUtf8().constData(), nullptr, graph_) < 0)
        throw std::runtime_error("Could not create buffer source");

    if (avfilter_graph_create_filter(&sinkCtx_, bufferSink, "out",
                                     nullptr, nullptr, graph_) < 0)
        throw std::runtime_error("Could not create buffer sink");

    // Build filter description string
    QString filterDesc;
    QString lastLabel  = "in";
    int idx = 0;
    if (elements_.length() <= 0)
    {
        throw std::runtime_error("overlay template is empty");
    }
    for (const OverlayElement& el : elements_) {
        QString tmpLabel = (idx == elements_.size() - 1)
                           ? "out"
                           : QString("tmp%1").arg(idx);
        filterDesc += makeFilterForElement(el, lastLabel, tmpLabel);
        lastLabel   = tmpLabel;
        ++idx;
    }

    if (elements_.isEmpty()) {
        filterDesc += "[out]"; // pass-through
    }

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

    // ✅ Debug print
    //filterDesc = "[in]drawbox=x=10:y=10:w=50:h=20:color=red[out]";

    qDebug().noquote() << "Final filterDesc:" << filterDesc;
    qDebug() << "Length:" << filterDesc.length();


    if (avfilter_graph_parse_ptr(graph_, filterDesc.toUtf8().constData(),
                                 &inputs, &outputs, nullptr) < 0)
        throw std::runtime_error("Could not parse filter graph");

    if (avfilter_graph_config(graph_, nullptr) < 0)
        throw std::runtime_error("Could not configure filter graph");

    //char* dump = avfilter_graph_dump(graph_, nullptr);
    //qDebug().noquote() << dump;
    //av_free(dump);

    //AVFilterLink* srcOut = mainSrcCtx_->outputs[0];
    //AVFilterLink* sinkIn = sinkCtx_->inputs[0];
    //qDebug() << "Decoder time_base:" << timeBase_.num << "/" << timeBase_.den;
    //qDebug() << "BufferSrc out time_base:" << srcOut->time_base.num << "/" << srcOut->time_base.den;
    //qDebug() << "BufferSink in time_base:" << sinkIn->time_base.num << "/" << sinkIn->time_base.den;


    avfilter_inout_free(&inputs);
    avfilter_inout_free(&outputs);

}

void OverlayPipeline::buildTextGraph() {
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

        if (!texts_[i].font_file.isEmpty()) {
            filterDesc += ":fontfile=" + texts_[i].font_file.toStdString();
        }

        filterDesc += "[" + tmpLabel + "]";
        if (i < texts_.size() - 1) filterDesc += ";[" + tmpLabel + "]";
        lastLabel = tmpLabel;
    }

    if (texts_.empty()) {
        filterDesc += "[out]"; // no text overlays, just pass through
    }

    // Debug print
    std::cerr << "FilterDesc: " << filterDesc << std::endl;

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
    if (mainSrcCtx_ == nullptr)
    {
        return;
    }
    if (av_buffersrc_add_frame(mainSrcCtx_, frame) < 0)
        throw std::runtime_error("Error feeding main frame");
}

AVFrame* OverlayPipeline::pullFrame() const
{
    if (sinkCtx_ == nullptr)
    {
        return nullptr;
    }
    AVFrame* filtFrame = av_frame_alloc();
    if (av_buffersink_get_frame(sinkCtx_, filtFrame) >= 0)
        return filtFrame;
    av_frame_free(&filtFrame);
    return nullptr;
}

inline TelemetryKeyHelper::TelemetryKey mapWidgetTypeToKey(const WidgetType type) {
    using TK = TelemetryKeyHelper::TelemetryKey;
    switch (type) {
    case WidgetType::Coordinates: return TK::Coordinates;
    case WidgetType::elevation:   return TK::Altitude;
    case WidgetType::speed3D:     return TK::Speed3D;
    case WidgetType::HeartRate:   return TK::HeartRate;
    case WidgetType::Cadence:     return TK::Cadence;
    case WidgetType::Grade:       return TK::Slope;
    case WidgetType::Distance:    return TK::Unknown;   // you may add Distance later
    case WidgetType::AvgSpeed:    return TK::Speed2D;   // or Speed3D depending on semantics
    case WidgetType::MaxSpeed:    return TK::Speed3D;
    case WidgetType::Temperature: return TK::Unknown;   // add if telemetry provides it
    case WidgetType::Time:        return TK::Unknown;   // handled as overlay text, not telemetry
    case WidgetType::Date:        return TK::Unknown;
    case WidgetType::Duration:    return TK::Unknown;
    case WidgetType::Gpx:         return TK::Unknown;
    default:                      return TK::Unknown;
    }
}

void OverlayPipeline::addWidget(const OverlayWidget& widget, const int x_pos, const int y_pos,
    const int width, const int height)
{
    // Create the bounding rectangle
    const QRect rect(x_pos, y_pos, width, height);

    // Scale icon height relative to rect
    const quint64 iconH = static_cast<int>(rect.height() * 1);   // 80% of rect height
    const quint64 iconX = rect.x() + widget.margin;
    const quint64 iconY = rect.y() + (rect.height() - iconH) / 2;
    const quint64 iconW = (rect.height() * 1);
    // --- Dummy value ---
    const auto valueText = QStringLiteral("00.00");

    const quint64 availableW = rect.width() - iconW;
    constexpr quint64 charCountValue = 4;
    constexpr quint64 charCountUnit = 2;

    const quint64 maxFontSize = availableW / (charCountValue + charCountUnit);


    // --- Compose full widget ---
    OverlayElement element;
    element.key = mapWidgetTypeToKey(widget.type);
    element.rect      = rect;
    element.icon      = widget.icon;
    element.iconPath = widget.iconPath;
    element.iconPos   = QPoint(static_cast<int>(iconX), static_cast<int>(iconY));
    element.valueText = valueText;
    element.valueFontSize = 1 * maxFontSize;
    element.fontPath = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf";
    quint64 valueX = iconX + iconW;
    quint64 valueY = rect.y() + (rect.height() - element.valueFontSize) / 2;
    element.valuePos  = QPoint(static_cast<int>(valueX), static_cast<int>(valueY));
    element.unitText  = widget.unit;
    element.unitFontSize = static_cast<quint64>(0.8 * static_cast<double>(maxFontSize));
    const quint64 valueW = 4 * element.valueFontSize;
    valueX = valueX + valueW;
    valueY = rect.y() + (rect.height() - element.unitFontSize) / 2;
    element.unitPos   = QPoint(static_cast<int>(valueX), static_cast<int>(valueY));
    element.bgColor   = LayoutHelps::normalizeColor(widget.backgroundColor);
    element.shadow    = widget.textShadow;

    // Push into pipeline
    elements_.push_back(element);
}


