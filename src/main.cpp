//
// Created by lukit on 11/7/25.
//
#include <QCoreApplication>
#include <QCommandLineParser>
#include <qfileinfo.h>

#include "enterprise/QtUtils.h"
#include "layout/OverlayRender.h"
#include "media_container/MediaContainer.h"
#include "overlay/VideoOverlay.h"
#include "parser/GpmfParserWrapper.h"

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    QCommandLineParser parser;
    parser.setApplicationDescription("OverTelemetry Console Tool");
    parser.addHelpOption();

    const QCommandLineOption inputOpt({"i", "input"}, "Input file (.mp4, .csv, .gpx)", "file");
    const QCommandLineOption outputOpt({"o", "output"}, "Output formats (csv,gpx,mp4)", "formats");
    const QCommandLineOption testOpt("test", "Run overlay test pipeline");
    const QCommandLineOption previewOpt("preview", "Render in preview mode");

    parser.addOption(previewOpt);
    parser.addOption(testOpt);
    parser.addOption(inputOpt);
    parser.addOption(outputOpt);
    parser.process(app);

    bool run_test = parser.isSet(testOpt);
    bool preview_render = parser.isSet(previewOpt);
    // Input is mandatory
    if (!parser.isSet(inputOpt)) {
        qCritical("No input file specified. Use --input <file>");
        return 1;
    }

    QString input_file = parser.value(inputOpt);
    QStringList outputs = parser.value(outputOpt).split(",", Qt::SkipEmptyParts);

    if (outputs.isEmpty()) {
        qCritical("No output formats specified. Use --output <csv,gpx,mp4>");
        return 1;
    }

    // Validate input extension
    QString ext_input = QFileInfo(input_file).suffix().toLower();
    if (ext_input != "mp4" && ext_input != "csv" && ext_input != "gpx") {
        qCritical("Unsupported input format: %s", qPrintable(ext_input));
        return 1;
    }

    // Validate output formats
    for (const QString& out : outputs) {
        QString ext_output = QFileInfo(out).suffix().toLower();
        if (ext_input == "mp4") {
            if (ext_output != "csv" && ext_output != "gpx" && ext_output != "mp4") {
                qCritical("For mp4 input, only csv, gpx or mp4 outputs are allowed.");
                return 1;
            }
        } else if (ext_input == "csv" || ext_input == "gpx") {
            if (ext_output != "mp4" && ext_output != "csv") {
                qCritical("For csv/gpx input, only mp4 or csv outputs are allowed.");
                return 1;
            }
        }
    }

    if (ext_input == "mp4")
    {

        auto& gpmf = GpmfParserWrapper::getInstance(input_file.toStdString());
        for (const QString& output_file : outputs) {
            QString output_extension = QFileInfo(output_file).suffix().toLower();

            if (output_extension == "csv") {
                if (!gpmf.extractToCsv(output_file.toStdString())) {
                    qWarning("Failed to export CSV");
                }
            } else if (output_extension == "gpx") {
                if (!gpmf.extractToGpx(output_file.toStdString())) {
                    qWarning("Failed to export GPX");
                }
            } else if (output_extension == "mp4") {

                if (run_test) {
                    // Call your test pipeline method
                    return OverlayRender::runOverlayFinalTest(VideoCodec::H265, input_file.toStdString(),
                        output_file.isEmpty() ? "output_test.mp4" : output_file.toStdString());
                }

                if (preview_render){
                    // Call your test pipeline method
                    return OverlayRender::renderPreviewTest(RenderMode::Preview, VideoCodec::H265,input_file, output_file);
                }

                QtUtils::checkQtResource();


                OverlayRender overlay_render(output_file, nullptr, &app);
                VideoOverlay video_overlay(input_file, &app);
                video_overlay.buildTimeline();
                overlay_render.render(output_file, video_overlay.timeline());
            } else {
                qCritical("Unsupported output format: %s", qPrintable(output_extension));
                return 1;
            }
        }
    }

    return 0;
}
