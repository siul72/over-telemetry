//
// Created by lukit on 11/7/25.
//
#include <QCoreApplication>
#include <QCommandLineParser>
#include <qfileinfo.h>

#include "parser/GpmfParserWrapper.h"

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    QCommandLineParser parser;
    parser.setApplicationDescription("OverTelemetry Console Tool");
    parser.addHelpOption();

    QCommandLineOption inputOpt({"i", "input"}, "Input file (.mp4, .csv, .gpfx)", "file");
    QCommandLineOption outputOpt({"o", "output"}, "Output formats (csv,gpfx,mp4)", "formats");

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
        qCritical("No output formats specified. Use --output <csv,gpfx,mp4>");
        return 1;
    }

    // Validate input extension
    QString ext_input = QFileInfo(inputFile).suffix().toLower();
    if (ext_input != "mp4" && ext_input != "csv" && ext_input != "gpfx") {
        qCritical("Unsupported input format: %s", qPrintable(ext_input));
        return 1;
    }

    // Validate output formats
    for (const QString& out : outputs) {
        QString ext_output = QFileInfo(out).suffix().toLower();
        if (ext_input == "mp4") {
            if (ext_output != "csv" && ext_output != "gpfx") {
                qCritical("For mp4 input, only csv or gpfx outputs are allowed.");
                return 1;
            }
        } else if (ext_input == "csv" || ext_input == "gpfx") {
            if (ext_output != "mp4" && ext_output != "csv") {
                qCritical("For csv/gpx input, only mp4 or csv outputs are allowed.");
                return 1;
            }
        }
    }

    if (ext_input == "mp4")
    {
        GpmfParserWrapper gpmf(inputFile.toStdString());
        for (const QString& out : outputs) {
            QString ext = QFileInfo(out).suffix().toLower();

            if (ext == "csv") {
                if (!gpmf.extractToCsv(out.toStdString())) {
                    qWarning("Failed to export CSV");
                }
            } else if (ext == "gpfx") {
                if (!gpmf.extractToGpfx(out.toStdString())) {
                    qWarning("Failed to export GPFX");
                }
            } else if (ext == "mp4") {
                qWarning("Export to MP4 not yet implemented");
            } else {
                qCritical("Unsupported output format: %s", qPrintable(ext));
                return 1;
            }
        }
    }

    return 0;
}
