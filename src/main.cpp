//
// Created by lukit on 11/7/25.
//
#include <QCoreApplication>
#include <QCommandLineParser>
#include <qfileinfo.h>

#include "overlay/VideoOverlay.h"
#include "parser/GpmfParserWrapper.h"

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    QCommandLineParser parser;
    parser.setApplicationDescription("OverTelemetry Console Tool");
    parser.addHelpOption();

    QCommandLineOption inputOpt({"i", "input"}, "Input file (.mp4, .csv, .gpx)", "file");
    QCommandLineOption outputOpt({"o", "output"}, "Output formats (csv,gpx,mp4)", "formats");

    parser.addOption(inputOpt);
    parser.addOption(outputOpt);
    parser.process(app);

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
            if (ext_output != "csv" && ext_output != "gpx") {
                qCritical("For mp4 input, only csv or gpx outputs are allowed.");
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
        for (const QString& out : outputs) {
            QString ext = QFileInfo(out).suffix().toLower();

            if (ext == "csv") {
                if (!gpmf.extractToCsv(out.toStdString())) {
                    qWarning("Failed to export CSV");
                }
            } else if (ext == "gpx") {
                if (!gpmf.extractToGpx(out.toStdString())) {
                    qWarning("Failed to export GPX");
                }
            } else if (ext == "mp4") {
                VideoOverlay video_overlay(inputFile, &app);
                // 2. Probe video properties (frame rate, duration, resolution)
                VideoInfo info = video_overlay.probeVideo();
            } else {
                qCritical("Unsupported output format: %s", qPrintable(ext));
                return 1;
            }
        }
    }

    return 0;
}
