//
// Created by lukit on 11/7/25.
//
#include <QCoreApplication>
#include <QCommandLineParser>
#include <qfileinfo.h>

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

    parser.addOption(testOpt);
    parser.addOption(inputOpt);
    parser.addOption(outputOpt);
    parser.process(app);

    bool runTest = parser.isSet(testOpt);
    // Input is mandatory
    if (!parser.isSet(inputOpt)) {
        qCritical("No input file specified. Use --input <file>");
        return 1;
    }

    QString inputFile = parser.value(inputOpt);
    QStringList outputs = parser.value(outputOpt).split(",", Qt::SkipEmptyParts);

    if (outputs.isEmpty()) {
        qCritical("No output formats specified. Use --output <csv,gpx,mp4>");
        return 1;
    }

    // Validate input extension
    QString ext_input = QFileInfo(inputFile).suffix().toLower();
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

        auto& gpmf = GpmfParserWrapper::getInstance(inputFile.toStdString());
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

                if (runTest) {
                    // Call your test pipeline method

                    return OverlayRender::runOverlayTestH264New(inputFile.toStdString(),
                                          output_file.isEmpty() ? "output_test.mp4" : output_file.toStdString());
                }
                OverlayRender overlay_render(output_file, nullptr, &app);
                VideoOverlay video_overlay(inputFile, &app);
                video_overlay.buildTimeline();

                overlay_render.render(video_overlay.timeline());
            } else {
                qCritical("Unsupported output format: %s", qPrintable(output_extension));
                return 1;
            }
        }
    }

    return 0;
}
