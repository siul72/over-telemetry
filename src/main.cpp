//
// Created by lukit on 11/7/25.
//
#include <QCoreApplication>
#include <QCommandLineParser>
#include "parser/GpmfParserWrapper.h"

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    QCommandLineParser parser;
    parser.setApplicationDescription("OverTelemetry Console Tool");
    parser.addHelpOption();

    QCommandLineOption inputOpt({"i", "input"}, "Input GoPro video file", "file");
    QCommandLineOption csvOpt({"c", "csv"}, "Export CSV per data type", "dir");
    QCommandLineOption gpfxOpt({"g", "gpfx"}, "Export GPFX format", "file");

    parser.addOption(inputOpt);
    parser.addOption(csvOpt);
    parser.addOption(gpfxOpt);

    parser.process(app);

    if (!parser.isSet(inputOpt)) {
        qWarning("No input file specified. Use --input <video.mp4>");
        return 1;
    }

    GpmfParserWrapper gpmf(parser.value(inputOpt).toStdString());
    bool ok;
    if (parser.isSet(csvOpt)) {
        ok = gpmf.extractToCsv(parser.value(csvOpt).toStdString());
        if (!ok) {
            std::cerr << "Failed to extract telemetry to GPFx file\n";
        }
    }

    if (parser.isSet(gpfxOpt))
    {
        ok = gpmf.extractToGpfx(parser.value(gpfxOpt).toStdString());
        if (!ok) {
            std::cerr << "Failed to extract telemetry to GPFx file\n";
        }
    }

    return 0;
}
