//
// Created by lukit on 11/20/25.
//

#include "OverlayRender.h"
#include "parser/GpmfParserWrapper.h"
#include <QDomDocument>
#include <QFile>
#include <utility>
#include <QDebug>
#include <libavutil/frame.h>
#include "LayoutCommon.h"
#include  <ft2build.h>


#include "media_container/MediaContainer.h"
#include "media_container/TelemetrySynchronizer.h"

#include  FT_FREETYPE_H

WidgetType OverlayRender::parseWidgetType(const QString& typeStr) {
    if (typeStr == "position")   return WidgetType::Coordinates;
    if (typeStr == "grade")      return WidgetType::Grade;
    if (typeStr == "speed")      return WidgetType::speed3D;
    if (typeStr == "elevation")  return WidgetType::elevation;
    if (typeStr == "time")       return WidgetType::Time;
    if (typeStr == "date")       return WidgetType::Date;
    if (typeStr == "duration")   return WidgetType::Duration;
    if (typeStr == "cadence")    return WidgetType::Cadence;
    if (typeStr == "heartrate")  return WidgetType::HeartRate;
    if (typeStr == "distance")   return WidgetType::Distance;
    if (typeStr == "avgspeed")   return WidgetType::AvgSpeed;
    if (typeStr == "maxspeed")   return WidgetType::MaxSpeed;
    if (typeStr == "temperature")return WidgetType::Temperature;
    if (typeStr == "gpx")        return WidgetType::Gpx;
    return WidgetType::Unknown;
}
void OverlayRender::parseLayout() {

    if (xml_file_path.isEmpty()) {
        // Use the current working directory
        const QString dir = QDir::currentPath();
        //const QString dir = QCoreApplication::applicationDirPath();
        // todo: the filepath needs to change to template, the packaging should care about it
        xml_file_path = QDir(dir).filePath("src/layout/template/full.xml");
    }

    QFile file(xml_file_path);
    if (!file.open(QIODevice::ReadOnly))
    {
        qDebug() << "file not found!";
        return;
    }
    QDomDocument doc;
    doc.setContent(&file);
    const QDomNodeList nodes = doc.elementsByTagName("widget");
    for (int i=0; i<nodes.count(); ++i) {
        QDomElement w = nodes.at(i).toElement();
        OverlayWidget ow;

        ow.relX = w.attribute("x").toFloat();
        ow.relY = w.attribute("y").toFloat();
        ow.relWidth = w.attribute("width").toFloat();
        ow.relHeight = w.attribute("height").toFloat();

        ow.position = w.attribute("position");
        ow.order = w.attribute("order").toInt();
        ow.align = w.attribute("align");
        ow.type  = parseWidgetType(w.attribute("type"));
        ow.name  = w.elementsByTagName("name").at(0).toElement().text ();
        ow.visible = (w.attribute("visible", "true") == "true");
        ow.unit  = w.elementsByTagName("unit").isEmpty() ? "" :
                       w.elementsByTagName("unit").at(0).toElement().text();
        ow.iconPath = w.elementsByTagName("icon").isEmpty() ? "" :
                          w.elementsByTagName("icon").at(0).toElement().text();
        ow.margin = w.elementsByTagName("margin").at(0).toElement().text().toInt();
        ow.padding = w.elementsByTagName("padding").at(0).toElement().text().toInt();
        ow.textShadow = w.elementsByTagName("text-shadow").at(0).toElement().text().toInt();
        ow.backgroundColor = w.elementsByTagName("background-color").at(0).toElement().text();
        ow.icon = loadIcon(ow.iconPath);
        widgets_.push_back(ow);
    }
}
void OverlayRender::overlayPlacement(AVFrame* currentFrame, const TelemetryFrame* telemetry_frame)
{
    for (const OverlayWidget& ow : widgets_)
    {
        if (!ow.visible) continue;
        // Compute placement rectangle
        const int left   = ow.x;
        const int top    = ow.y;
        int right  = ow.x + ow.width;
        int bottom = ow.y + ow.height;

        // Fill background color (RGBA parsed from hex string)
        drawRectangle(currentFrame, left, top, ow.width, ow.height, parseColor(ow.backgroundColor),
                      parseColor(ow.backgroundColor), 0);


        if (ow.icon.width > 0) {
            drawIcon(currentFrame, ow.x + 5, ow.y + 5, ow.icon);
        }

        // Map widget type → telemetry key
        TelemetryKeyHelper::TelemetryKey key;
        switch (ow.type) {
        case WidgetType::speed3D:       key = TelemetryKey::Speed3D; break;
        case WidgetType::elevation:    key = TelemetryKey::Altitude; break;
        case WidgetType::Coordinates: key = TelemetryKey::Coordinates; break;
        case WidgetType::Cadence:     key = TelemetryKey::Cadence; break;
        case WidgetType::HeartRate:   key = TelemetryKey::HeartRate; break;
        //case WidgetType::Distance:    key = TelemetryKeyHelper::TelemetryKey::Distance; break;
        //case WidgetType::AvgSpeed:    key = TelemetryKeyHelper::TelemetryKey::AvgSpeed; break;
        //case WidgetType::MaxSpeed:    key = TelemetryKeyHelper::TelemetryKey::MaxSpeed; break;
        //case WidgetType::Temperature: key = TelemetryKeyHelper::TelemetryKey::Temperature; break;
        default: continue; // Unknown type → skip
        }
        // Lookup telemetry value
        auto itVal = telemetry_frame->find(key);
        if (itVal == telemetry_frame->end()) continue;

        // Render text (just the value, no type label)
        QString text;
        if (key == TelemetryKey::Coordinates) {
            auto coords = itVal->second.value<QPair<double,double>>();
            text = QString("%1, %2").arg(coords.first).arg(coords.second);
        } else {
            text = QString::number(itVal->second.toDouble(), 'f', 1);
            if (!ow.unit.isEmpty()) text += " " + ow.unit;
        }

        drawText(currentFrame, ow.x + 40, ow.y + 20,
                 text.toStdString(), {255,255,255,255}, fontFace, 24);
    }

}
void OverlayRender::blendPixel(uint8_t* dst, const RGBA color, const double alpha) {
    dst[0] = static_cast<uint8_t>(dst[0] * (1.0 - alpha) + color.r * alpha);
    dst[1] = static_cast<uint8_t>(dst[1] * (1.0 - alpha) + color.g * alpha);
    dst[2] = static_cast<uint8_t>(dst[2] * (1.0 - alpha) + color.b * alpha);
}
void OverlayRender::drawRectangle(AVFrame* frame, int x, int y, int w, int h, RGBA fillColor, RGBA borderColor,
                                  int borderThickness)
{
    for (int j = y; j < y+h; ++j) {
        for (int i = x; i < x+w; ++i) {
            const bool isBorder = (j < y+borderThickness || j >= y+h-borderThickness ||
                i < x+borderThickness || i >= x+w-borderThickness);

            if (style == RectStyle::Transparent) continue;

            if (style == RectStyle::FillOnly) {
                blendPixel(&frame->data[0][j*frame->linesize[0] + i*3], fillColor, fillColor.a/255.0);
            } else if (style == RectStyle::BorderOnly && isBorder) {
                blendPixel(&frame->data[0][j*frame->linesize[0] + i*3], borderColor, borderColor.a/255.0);
            } else if (style == RectStyle::FillAndBorder) {
                if (isBorder)
                    blendPixel(&frame->data[0][j*frame->linesize[0] + i*3], borderColor, borderColor.a/255.0);
                else
                    blendPixel(&frame->data[0][j*frame->linesize[0] + i*3], fillColor, fillColor.a/255.0);
            }
        }
    }
}

RGBA OverlayRender::parseColor(const QString& hex) {
    RGBA color{0,0,0,255}; // default opaque black

    if (hex.isEmpty() || hex[0] != '#') return color;
    QString digits = hex.mid(1);
    // #RRGGBB
    if (digits.size() == 6) {
        bool ok;
        const uint rgb = digits.toUInt(&ok, 16);
        if (ok) {
            color.r = (rgb >> 16) & 0xFF;
            color.g = (rgb >> 8) & 0xFF;
            color.b = rgb & 0xFF;
            color.a = 255;
        }
    }
    else if (digits.size() == 8) {
        bool ok;
        const uint rgba = digits.toUInt(&ok, 16);
        if (ok) {
            color.r = (rgba >> 24) & 0xFF;
            color.g = (rgba >> 16) & 0xFF;
            color.b = (rgba >> 8) & 0xFF;
            color.a = rgba & 0xFF;
        }
    }
    return color;
}

OverlayIcon OverlayRender::loadIcon(const QString& path)
{
    return  loadImageFFmpeg(path);
}

void OverlayRender::drawIcon(const AVFrame* frame, const int x, const int y, const OverlayIcon& icon) {
    for (int j=0; j<icon.height; ++j) {
        for (int i=0; i<icon.width; ++i) {
            const int dstX = x + i;
            const int dstY = y + j;
            const RGBA src = icon.pixels[j*icon.width + i];
            blendPixel(&frame->data[0][dstY*frame->linesize[0] + dstX*3], src, src.a/255.0);
        }
    }
}

void OverlayRender::drawText(const AVFrame* frame, const int x, const int y, const std::string& text, const RGBA color,  FT_Face face, const int fontSize)
{
    FT_Set_Pixel_Sizes(face, 0, fontSize);

    int penX = x;
    const int penY = y;

    for (const char c : text) {
        if (FT_Load_Char(face, c, FT_LOAD_RENDER)) continue;

        const FT_GlyphSlot g = face->glyph;
        for (int row=0; row<g->bitmap.rows; ++row) {
            for (int col=0; col<g->bitmap.width; ++col) {
                const int dstX = penX + g->bitmap_left + col;
                const int dstY = penY - g->bitmap_top + row;
                const uint8_t alpha = g->bitmap.buffer[row*g->bitmap.pitch + col];
                const RGBA src = { color.r, color.g, color.b, alpha };
                blendPixel(&frame->data[0][dstY*frame->linesize[0] + dstX*3],
                           src, src.a/255.0);
            }
        }
        penX += g->advance.x >> 6;
    }
}
OverlayIcon OverlayRender::loadImageFFmpeg(const QString& path) {
    OverlayIcon img{};
    AVFormatContext* fmtCtx = nullptr;
    if (avformat_open_input(&fmtCtx, path.toStdString().c_str(), nullptr, nullptr) < 0) {
        return img;
    }
    avformat_find_stream_info(fmtCtx, nullptr);

    const AVCodec* codec = nullptr;
    int streamIndex = av_find_best_stream(fmtCtx, AVMEDIA_TYPE_VIDEO, -1, -1, &codec, 0);
    AVCodecContext* codecCtx = avcodec_alloc_context3(codec);
    avcodec_parameters_to_context(codecCtx, fmtCtx->streams[streamIndex]->codecpar);
    avcodec_open2(codecCtx, codec, nullptr);

    AVPacket* pkt = av_packet_alloc();
    AVFrame* frame = av_frame_alloc();
    AVFrame* rgbaFrame = av_frame_alloc();

    SwsContext* swsCtx = nullptr;

    // Read one frame (PNG has only one)
    while (av_read_frame(fmtCtx, pkt) >= 0) {
        if (pkt->stream_index == streamIndex) {
            avcodec_send_packet(codecCtx, pkt);
            if (avcodec_receive_frame(codecCtx, frame) == 0) {
                // Convert to RGBA
                swsCtx = sws_getContext(frame->width, frame->height, static_cast<AVPixelFormat>(frame->format),
                                        frame->width, frame->height, AV_PIX_FMT_RGBA,
                                        SWS_BILINEAR, nullptr, nullptr, nullptr);

                rgbaFrame->format = AV_PIX_FMT_RGBA;
                rgbaFrame->width = frame->width;
                rgbaFrame->height = frame->height;
                av_frame_get_buffer(rgbaFrame, 32);

                sws_scale(swsCtx, frame->data, frame->linesize, 0, frame->height,
                          rgbaFrame->data, rgbaFrame->linesize);

                img.width = frame->width;
                img.height = frame->height;
                img.pixels.resize(img.width * img.height);

                // Copy RGBA pixels into vector
                for (int j = 0; j < img.height; ++j) {
                    uint8_t* row = rgbaFrame->data[0] + j * rgbaFrame->linesize[0];
                    for (int i = 0; i < img.width; ++i) {
                        int idx = j * img.width + i;
                        img.pixels[idx] = { row[4*i+0], row[4*i+1], row[4*i+2], row[4*i+3] };
                    }
                }
                break;
            }
        }
        av_packet_unref(pkt);
    }

    av_packet_free(&pkt);
    av_frame_free(&frame);
    av_frame_free(&rgbaFrame);
    sws_freeContext(swsCtx);
    avcodec_free_context(&codecCtx);
    avformat_close_input(&fmtCtx);

    return img;
}
void OverlayRender::initEncoder(const AVCodecContext* inCodecCtx)
{
    // 1. Allocate output context
    avformat_alloc_output_context2(&outFmtCtx, nullptr, nullptr, output_file_.toStdString().c_str());
    if (!outFmtCtx) throw std::runtime_error("Could not allocate output context");

    // 2. Find encoder (same as input codec)
    const AVCodec* codec = avcodec_find_encoder(inCodecCtx->codec_id);
    if (!codec) throw std::runtime_error("Encoder not found");

    // 3. Create new stream
    outStream = avformat_new_stream(outFmtCtx, codec);
    if (!outStream) throw std::runtime_error("Could not create output stream");

    // 4. Allocate codec context
    outCodecCtx = avcodec_alloc_context3(codec);
    if (!outCodecCtx) throw std::runtime_error("Could not alloc codec ctx");

    // Copy parameters from input
    outCodecCtx->codec_id   = inCodecCtx->codec_id;
    outCodecCtx->codec_type = AVMEDIA_TYPE_VIDEO;
    outCodecCtx->pix_fmt    = inCodecCtx->pix_fmt;
    outCodecCtx->width      = inCodecCtx->width;
    outCodecCtx->height     = inCodecCtx->height;
    outCodecCtx->time_base  = inCodecCtx->time_base;
    outCodecCtx->framerate  = inCodecCtx->framerate;

    outCodecCtx->time_base = av_inv_q(outCodecCtx->framerate);
    outStream->time_base   = outCodecCtx->time_base;

    // 5. Open encoder
    if (avcodec_open2(outCodecCtx, codec, nullptr) < 0)
        throw std::runtime_error("Could not open encoder");

    // 6. Copy codec parameters to stream
    if (avcodec_parameters_from_context(outStream->codecpar, outCodecCtx) < 0)
        throw std::runtime_error("Could not copy codec parameters");

    // 7. Open output file
    if (!(outFmtCtx->oformat->flags & AVFMT_NOFILE)) {
        if (avio_open(&outFmtCtx->pb, output_file_.toStdString().c_str(), AVIO_FLAG_WRITE) < 0)
            throw std::runtime_error("Could not open output file");
    }

    // 8. Write header
    if (avformat_write_header(outFmtCtx, nullptr) < 0)
        throw std::runtime_error("Error writing header");

}
void OverlayRender::encodeCurrentFrame(const AVFrame* current_frame)
{
    // Send frame to encoder
    if (avcodec_send_frame(outCodecCtx, current_frame) < 0) {
        throw std::runtime_error("Error sending frame to encoder");
    }

    // Receive encoded packets
    AVPacket* outPkt = av_packet_alloc();
    while (avcodec_receive_packet(outCodecCtx, outPkt) == 0) {
        // Rescale timestamps to output stream time_base
        av_packet_rescale_ts(outPkt, outCodecCtx->time_base,
                             outFmtCtx->streams[0]->time_base);
        outPkt->stream_index = 0;

        // Write packet to output file
        if (av_interleaved_write_frame(outFmtCtx, outPkt) < 0) {
            throw std::runtime_error("Error writing packet");
        }
        av_packet_unref(outPkt);
    }
    av_packet_free(&outPkt);
}
void OverlayRender::closeEncoder()
{
    // Flush encoder
    avcodec_send_frame(outCodecCtx, nullptr);
    AVPacket* pkt = av_packet_alloc();
    while (avcodec_receive_packet(outCodecCtx, pkt) == 0) {
        av_packet_rescale_ts(pkt, outCodecCtx->time_base, outStream->time_base);
        pkt->stream_index = outStream->index;
        av_interleaved_write_frame(outFmtCtx, pkt);
        av_packet_unref(pkt);
    }
    av_packet_free(&pkt);

    // Write trailer
    av_write_trailer(outFmtCtx);

    // Cleanup
    avcodec_free_context(&outCodecCtx);
    if (!(outFmtCtx->oformat->flags & AVFMT_NOFILE))
        avio_closep(&outFmtCtx->pb);
    avformat_free_context(outFmtCtx);

}
void OverlayRender::printProgressBar(const int64_t current, const int64_t total, const QElapsedTimer &timer) {
    const int64_t barWidth = 50;

    const double progress = (total > 0) ? static_cast<double>(current) / total : 0.0;

    const int pos = static_cast<int>(barWidth * progress);


    const qint64 elapsed = timer.elapsed() / 1000; // seconds
    const double fps = (elapsed > 0) ? static_cast<double>(current) / elapsed : 0.0;
    const int remaining = (fps > 0.0) ? static_cast<int>((total - current) / fps) : 0;

    // ANSI color codes
    const char* green  = "\033[32m";
    const char* yellow = "\033[33m";
    const char* red    = "\033[31m";
    const char* reset  = "\033[0m";

    // Format elapsed and ETA
    const int elapsedMinutes = elapsed / 60;
    const int elapsedSeconds = elapsed % 60;
    const int etaMinutes     = remaining / 60;
    const int etaSeconds     = remaining % 60;

    // Erase line and overwrite
    printf("\033[2K\r%s[", green);
    for (int i = 0; i < barWidth; ++i) {
        if (i < pos) printf("#");
        else if (i == pos) printf(">");
        else printf(".");
    }
    printf("]%s %3d%% ", reset, static_cast<int>(progress * 100.0));
    // Elapsed in yellow
    if (elapsed >= 60)
        printf("%sElapsed:%s %dm %ds ", yellow, reset, elapsedMinutes, elapsedSeconds);
    else
        printf("%sElapsed:%s %ds ", yellow, reset, static_cast<int>(elapsed));
    if (remaining >= 60)
        printf("%sETA:%s %dm %ds ", red, reset, etaMinutes, etaSeconds);
    else
        printf("%sETA:%s %ds ", red, reset, remaining);
    // FPS in green
    printf("%sFPS:%s %.2f", green, reset, fps);
    fflush(stdout);
}
void OverlayRender::rgbToYuv(uint8_t R, uint8_t G, uint8_t B, uint8_t& Y, uint8_t& U, uint8_t& V) {
    Y = static_cast<uint8_t>(0.299 * R + 0.587 * G + 0.114 * B);
    U = static_cast<uint8_t>(-0.169 * R - 0.331 * G + 0.5 * B + 128);
    V = static_cast<uint8_t>(0.5 * R - 0.419 * G - 0.081 * B + 128);
}
void OverlayRender::parseHexColor(const std::string& hex,  uint8_t& R, uint8_t& G, uint8_t& B) {
    if (hex.size() != 7 || hex[0] != '#')
        throw std::runtime_error("Invalid hex color format");

    unsigned int rgb;
    std::stringstream ss;
    ss << std::hex << hex.substr(1);
    ss >> rgb;

    R = (rgb >> 16) & 0xFF;
    G = (rgb >> 8) & 0xFF;
    B = rgb & 0xFF;
}
OverlayRender::OverlayRender(QString  ouput_file, QString xmlLayoutTemplate, QObject* parent) : QObject(parent),
    xml_file_path(std::move(xmlLayoutTemplate)),
    style(RectStyle::FillAndBorder), output_file_(std::move(ouput_file))
{
    if (FT_Init_FreeType(&ftLibrary)) {
        throw std::runtime_error("Could not init FreeType library");
    }

    if (FT_New_Face(ftLibrary, "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 0, &fontFace)) {
        throw std::runtime_error("Could not open font");
    }
    parseLayout();

}

/*
void OverlayRender::render(const QMap<double, TelemetryFrame> & telemetry_timeline)
{

    GpmfParserWrapper* parser_ = &GpmfParserWrapper::getInstance();

    const auto fmtCtx = parser_->getFormatContext();
    const auto video_info = parser_->getVideoInfo();

    //avformat_find_stream_info(fmtCtx, nullptr);

    const AVCodec* codec = nullptr;
    const int streamIndex = av_find_best_stream(fmtCtx, AVMEDIA_TYPE_VIDEO, -1, -1, &codec, 0);
    AVCodecContext* codecCtx = avcodec_alloc_context3(codec);
    avcodec_parameters_to_context(codecCtx, fmtCtx->streams[streamIndex]->codecpar);
    avcodec_open2(codecCtx, codec, nullptr);
    initEncoder(codecCtx);

    AVPacket* pkt = av_packet_alloc();
    AVFrame* frame = av_frame_alloc();

    while (av_read_frame(fmtCtx, pkt) >= 0) {
        if (pkt->stream_index == streamIndex) {
            avcodec_send_packet(codecCtx, pkt);
            while (avcodec_receive_frame(codecCtx, frame) == 0) {
                // 🔹 Here you have the decoded video frame
                AVFrame* currentFrame = frame;
                // 🔹 Compute frame timestamp
                //double frameTs = video_info.unix_start_time + (frameIndex / video_info.frameRate);
                double frameTs = video_info.unix_start_time + (frame->pts * av_q2d(fmtCtx->streams[streamIndex]->time_base));

                // 🔹 Find nearest telemetry sample
                auto it = telemetry_timeline.lowerBound(frameTs);
                const TelemetryFrame* telemetry = nullptr;
                if (it == telemetry_timeline.begin()) {
                    telemetry = &it.value();
                } else if (it == telemetry_timeline.end()) {
                    telemetry = &std::prev(it).value();
                } else {
                    auto prev = std::prev(it);
                    telemetry = ((frameTs - prev.key()) <= (it.key() - frameTs)) ? &prev.value() : &it.value();
                }
                // Pass it into your overlay renderer
                overlayPlacement(currentFrame, telemetry);

                // Then encode/write/display it
                encodeCurrentFrame(currentFrame);
            }
        }
        av_packet_unref(pkt);
    }

    closeEncoder();

}
*/

void OverlayRender::render(const QString& outputFile, const QMap<double, TelemetryFrame>& timeline) const
{

    MediaContainer container{};
    GpmfParserWrapper* parser_ = &GpmfParserWrapper::getInstance();
    const auto in_format_context = parser_->getFormatContext();
    container.setInputContext(in_format_context);
    container.initOutput(RenderMode::Preview, VideoCodec::H265, outputFile);
    container.pipeline_ = container.createWidgetOverlay(widgets_);
    AVPacket* pkt = av_packet_alloc();
    int64_t frameIndex = 0;
    container.telemetry_sync_ = new TelemetrySynchronizer(timeline, container.videoInStream(),   &frameIndex, TelemetrySynchronizer::SyncPTS);

    const int64_t totalFrames = container.videoInStream()->nb_frames; // or duration * fps

    QElapsedTimer timer;
    timer.start();

    while (av_read_frame(container.inputCtx(), pkt) >= 0) {
        container.handlePacket(pkt, frameIndex);
        printProgressBar(frameIndex, totalFrames, timer);
    }
    av_packet_free(&pkt);
    container.finalize();

}

int OverlayRender::renderPreviewTest(const RenderMode render_mode, const VideoCodec video_codec, const QString& inputFile, const QString& outputFile)
{
    MediaContainer container{};
    // --- Open source ---
    if (!container.openSource(inputFile)) {
        throw std::runtime_error("Could not open input file");
    }

    container.initOutput(render_mode, video_codec, outputFile);
    container.pipeline_ = container.createSampleOverlay();

    AVPacket* pkt = av_packet_alloc();
    int64_t frameIndex = 0;
    const int64_t totalFrames = container.videoInStream()->nb_frames; // or duration * fps
    QElapsedTimer timer;
    timer.start();

    while (av_read_frame(container.inputCtx(), pkt) >= 0) {
        container.handlePacket(pkt, frameIndex);
        printProgressBar(frameIndex, totalFrames, timer);
    }
    av_packet_free(&pkt);
    container.finalize();
    return 0;
}

int OverlayRender::runOverlayFinalTest(VideoCodec video_codec, const std::string& inputFile, const std::string& outputFile)
{
    MediaContainer container{};

    // --- Open source ---
    if (!container.openSource(QString::fromStdString(inputFile))) {
        throw std::runtime_error("Could not open input file");
    }

    // --- Init output ---
    const QString out_file = outputFile.empty() ? "output_test.mp4" : QString::fromStdString(outputFile);
    container.initOutput(RenderMode::Export, video_codec, out_file);

    // --- Processing loop ---
    AVPacket* pkt = av_packet_alloc();
    int64_t frameIndex = 0;

    const int64_t totalFrames = container.videoInStream()->nb_frames; // or duration * fps
    QElapsedTimer timer;
    timer.start();

    while (av_read_frame(container.inputCtx(), pkt) >= 0) {
        container.handlePacket(pkt, frameIndex);
        printProgressBar(frameIndex, totalFrames, timer);

    }
    av_packet_free(&pkt);
    container.finalize();

    return 0;
}
int OverlayRender::runOverlayTestH264(const std::string& inputFile,   const std::string& outputFile)
{
    AVFormatContext* inFmtCtx = nullptr;
    if (avformat_open_input(&inFmtCtx, inputFile.c_str(), nullptr, nullptr) < 0)
        throw std::runtime_error("Could not open input file");
    avformat_find_stream_info(inFmtCtx, nullptr);

    int videoStreamIndex = av_find_best_stream(inFmtCtx, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
    AVStream* inStream = inFmtCtx->streams[videoStreamIndex];
    const AVCodec* inCodec = avcodec_find_decoder(inStream->codecpar->codec_id);
    AVCodecContext* inCodecCtx = avcodec_alloc_context3(inCodec);
    avcodec_parameters_to_context(inCodecCtx, inStream->codecpar);

    bool useHwAccel = true;
    // toggle here
    if (useHwAccel) {
        // Example: NVDEC (NVIDIA)
        const AVCodec* hwCodec = avcodec_find_decoder_by_name("hevc_nvdec");
        if (!hwCodec)
        {
            if (avcodec_open2(inCodecCtx, inCodec, nullptr) < 0)
                throw std::runtime_error("Could not open software decoder");
        } else
        {
            inCodecCtx->codec_id = AV_CODEC_ID_HEVC;
            inCodecCtx->get_format = avcodec_default_get_format; // or custom
            if (avcodec_open2(inCodecCtx, hwCodec, nullptr) < 0)
                throw std::runtime_error("Could not open hardware decoder");
        }

    } else {
        if (avcodec_open2(inCodecCtx, inCodec, nullptr) < 0)
            throw std::runtime_error("Could not open software decoder");
    }

    //probeStream(inCodecCtx, inStream);

    // --- Find audio stream ---
    int audioStreamIndex = av_find_best_stream(inFmtCtx, AVMEDIA_TYPE_AUDIO, -1, -1, nullptr, 0);
    AVStream* inAudioStream = (audioStreamIndex >= 0) ? inFmtCtx->streams[audioStreamIndex] : nullptr;

    // --- Output setup ---
    AVFormatContext* outFmtCtx = nullptr;
    AVCodecContext* outCodecCtx = nullptr;
    AVStream* outStream = nullptr;
    //initOutputH264(outFmtCtx, outCodecCtx, outStream, inFmtCtx, inCodecCtx, inStream, outputFile);

    // Add audio stream to output if present
    AVStream* outAudioStream = nullptr;
    if (inAudioStream) {
        outAudioStream = avformat_new_stream(outFmtCtx, nullptr);
        if (!outAudioStream)
            throw std::runtime_error("Failed to allocate output audio stream");

        if (avcodec_parameters_copy(outAudioStream->codecpar, inAudioStream->codecpar) < 0)
            throw std::runtime_error("Failed to copy audio codec parameters");

        outAudioStream->codecpar->codec_tag = 0;
    }

    // --- Processing loop ---
    AVPacket* pkt = av_packet_alloc();
    AVFrame* frame = av_frame_alloc();
    int64_t frameIndex = 0;

    int64_t totalFrames = inStream->nb_frames; // or duration * fps
    QElapsedTimer timer;
    timer.start();

    while (av_read_frame(inFmtCtx, pkt) >= 0) {
        if (pkt->stream_index == videoStreamIndex)
        {
            if (avcodec_send_packet(inCodecCtx, pkt) == 0) {
                av_packet_unref(pkt);

                while (avcodec_receive_frame(inCodecCtx, frame) == 0) {
                    // ✅ Apply overlay directly on decoded frame (no scaling needed)
                    overlayPlacement(frame);

                    // PTS handling: rescale from input to output time_base
                    int64_t dstPts = (frame->pts != AV_NOPTS_VALUE)
                                         ? av_rescale_q(frame->pts, inStream->time_base, outCodecCtx->time_base)
                                         : frameIndex;
                    frame->pts = dstPts;

                    if (frameIndex == 0) frame->pict_type = AV_PICTURE_TYPE_I;
                    else frame->pict_type = AV_PICTURE_TYPE_NONE;

                    if (avcodec_send_frame(outCodecCtx, frame) == 0) {
                        AVPacket* outPkt = av_packet_alloc();
                        while (avcodec_receive_packet(outCodecCtx, outPkt) == 0) {
                            av_packet_rescale_ts(outPkt, outCodecCtx->time_base, outStream->time_base);
                            outPkt->stream_index = outStream->index;
                            av_interleaved_write_frame(outFmtCtx, outPkt);
                            av_packet_unref(outPkt);
                        }
                        av_packet_free(&outPkt);
                    }


                    av_frame_unref(frame);
                }
            } else {
                av_packet_unref(pkt);
            }
        } else if (inAudioStream && outAudioStream && pkt->stream_index == audioStreamIndex) {
            // --- Audio copy path ---
            // Rescale timestamps if needed
            av_packet_rescale_ts(pkt, inAudioStream->time_base, outAudioStream->time_base);

            // Route packet to the output audio stream
            pkt->stream_index = outAudioStream->index;

            if (av_interleaved_write_frame(outFmtCtx, pkt) < 0) {
                fprintf(stderr, "Error writing audio packet\n");
            }

            av_packet_unref(pkt);
        } else {
            av_packet_unref(pkt);
        }

        printProgressBar(frameIndex, totalFrames, timer);
        ++frameIndex;
    }


    // --- Flush encoder ---
    avcodec_send_frame(outCodecCtx, nullptr);
    {
        AVPacket* outPkt = av_packet_alloc();
        while (avcodec_receive_packet(outCodecCtx, outPkt) == 0) {
            av_packet_rescale_ts(outPkt, outCodecCtx->time_base, outStream->time_base);
            outPkt->stream_index = outStream->index;
            av_interleaved_write_frame(outFmtCtx, outPkt);
            av_packet_unref(outPkt);
        }
        av_packet_free(&outPkt);
    }

    av_write_trailer(outFmtCtx);

    // --- Cleanup ---
    av_frame_free(&frame);
    av_packet_free(&pkt);
    avcodec_free_context(&inCodecCtx);
    avcodec_free_context(&outCodecCtx);
    avformat_close_input(&inFmtCtx);
    if (!(outFmtCtx->oformat->flags & AVFMT_NOFILE))
        avio_closep(&outFmtCtx->pb);
    avformat_free_context(outFmtCtx);

    return 0;
}
void OverlayRender::overlayPlacement(const AVFrame* frame) {
    // Paint a red square in the top-left corner
    for (int y = 0; y < 50; ++y) {
        for (int x = 0; x < 50; ++x) {
            frame->data[0][y * frame->linesize[0] + x] = 255; // Y plane
        }
    }
}
void OverlayRender::drawSolidSquare(AVFrame* frame,  const std::string& hexColor,  int squareSize,  int posX,   int posY) {
    uint8_t R, G, B;
    parseHexColor(hexColor, R, G, B);

    // Convert RGB → YUV (BT.601 limited range)
    uint8_t Y = static_cast<uint8_t>(0.299 * R + 0.587 * G + 0.114 * B);
    uint8_t U = static_cast<uint8_t>(-0.169 * R - 0.331 * G + 0.5 * B + 128);
    uint8_t V = static_cast<uint8_t>(0.5 * R - 0.419 * G - 0.081 * B + 128);

    // --- Paint Y plane ---
    for (int y = 0; y < squareSize; ++y) {
        uint8_t* rowY = frame->data[0] + (posY + y) * frame->linesize[0];
        for (int x = 0; x < squareSize; ++x) {
            rowY[posX + x] = Y;
        }
    }

    // --- Paint U plane (half resolution) ---
    for (int y = 0; y < squareSize / 2; ++y) {
        uint8_t* rowU = frame->data[1] + ((posY / 2) + y) * frame->linesize[1];
        for (int x = 0; x < squareSize / 2; ++x) {
            rowU[(posX / 2) + x] = U;
        }
    }

    // --- Paint V plane (half resolution) ---
    for (int y = 0; y < squareSize / 2; ++y) {
        uint8_t* rowV = frame->data[2] + ((posY / 2) + y) * frame->linesize[2];
        for (int x = 0; x < squareSize / 2; ++x) {
            rowV[(posX / 2) + x] = V;
        }
    }
}
