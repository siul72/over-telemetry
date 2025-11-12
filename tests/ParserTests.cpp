#include "../src/parser/GpmfParserWrapper.h"
#include <QtTest/QtTest>


class ParserTests : public QObject {
    Q_OBJECT

private slots:
    void testCsvExport() {
        GpmfParserWrapper parser("data/sample.mp4");
        QVERIFY(parser.extractToCsv("data/output"));
    }

    void testGpfxExport() {
        GpmfParserWrapper parser("data/sample.mp4");
        QVERIFY(parser.extractToGpfx("data/output.gpfx"));
    }

    void testExtractTags() {
        // Adjust path to a real GoPro MP4 file on disk
        std::string inputFile = "/path/to/your/gopro_video.mp4";

        GpmfParserWrapper parser(inputFile);
        auto tags = parser.extractTags();

        QVERIFY(!tags.empty()); // Ensure we got some telemetry

        // Print out a few tags for manual inspection
        for (const auto& tag : tags) {
            qDebug() << "Tag:" << QString::fromStdString(tag.name())
                     << "Type:" << QString::fromStdString(tag.type())
                     << "Samples:" << tag.values().size();

            // Check that timestamps are increasing
            if (!tag.values().empty()) {
                double prevTs = tag.values().front().timestamp();
                for (const auto& val : tag.values()) {
                    QVERIFY(val.timestamp() >= prevTs);
                    prevTs = val.timestamp();
                }
            }
        }
    }
};

QTEST_MAIN(ParserTests)
#include "ParserTests.moc"
