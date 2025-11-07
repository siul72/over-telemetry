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

    if (parser.isSet(csvOpt)) {
        gpmf.extractToCsv(parser.value(csvOpt).toStdString());
    }

    if (parser.isSet(gpfxOpt)) {
        gpmf.extractToGpfx(parser.value(gpfxOpt).toStdString());
    }

    return 0;
}
