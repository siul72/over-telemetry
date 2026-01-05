//
// Created by lukit on 11/20/25.
//

#ifndef OVERTELEMETRY_OVERLAYRENDER_H
#define OVERTELEMETRY_OVERLAYRENDER_H

#include <QtCore>

#include "OverlayTrack.h"
#include "media_container/TelemetrySynchronizer.h"

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>

#include <freetype/freetype.h>
#include <libavutil/frame.h>

}

#include "media_container/CodecInit.h"
#include "overlay/VideoOverlay.h"
#include "LayoutCommon.h"
#include "../overlay/OverlayWidget.h"

class OverlayRender final : public QObject
{
    QList<OverlayWidget> widgets_;
    QList<OverlayTrack> tracks_;
    QString xml_file_path;
    RectStyle style;
    static WidgetType parseWidgetType(const QString& typeStr);
    void parseLayout();
    void overlayPlacement(AVFrame* currentFrame, const TelemetryFrame* telemetry_frame);

    void blendPixel(uint8_t* dst, RGBA color, double alpha);
    void drawRectangle(AVFrame* frame, int x, int y, int w, int h, RGBA fillColor, RGBA borderColor,
                       int borderThickness);
    static RGBA parseColor(const QString& hex);
    void drawIcon(const AVFrame* frame, int x, int y, const OverlayIcon& icon);
    void drawText(const AVFrame* frame, int x, int y, const std::string& text, RGBA color, FT_Face face, int fontSize);
    static OverlayIcon loadImageFFmpeg(const QString& path);
    FT_Library ftLibrary{};
    FT_Face fontFace{};
    QString output_file_;
    AVFormatContext* outFmtCtx{};
    AVCodecContext* outCodecCtx{};
    AVStream* outStream{};

    void initEncoder(const AVCodecContext* inCodecCtx);
    void encodeCurrentFrame(const AVFrame* current_frame);
    void closeEncoder();
     static void printProgressBar(int64_t current, int64_t total, const QElapsedTimer& timer);
    static void rgbToYuv(uint8_t R, uint8_t G, uint8_t B, uint8_t& Y, uint8_t& U, uint8_t& V);
    static void parseHexColor(const std::string& hex, uint8_t& R, uint8_t& G, uint8_t& B);

public:
    explicit OverlayRender(QString  output_file, QString  xmlLayoutTemplate, QObject* parent = nullptr);
    void render(const QString& outputFile, const QMap<double, TelemetryFrame>& timeline) const;
    static int renderPreviewTest(RenderMode render_mode, VideoCodec video_codec, const QString& inputFile, const QString& outputFile);
    static int runOverlayFinalTest(VideoCodec video_codec, const std::string& inputFile, const std::string& outputFile);
    static int runOverlayTestH264(const std::string& inputFile, const std::string& outputFile);
    static void overlayPlacement(const AVFrame* frame);
    static void drawSolidSquare(AVFrame* frame, const std::string& hexColor, int squareSize, int posX, int posY);
    static OverlayIcon loadIcon(const QString& path);

};


#endif //OVERTELEMETRY_OVERLAYRENDER_H