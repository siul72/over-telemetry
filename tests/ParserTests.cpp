#include <QtTest/QtTest>
#include "../src/parser/GpmfParserWrapper.h"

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
};

QTEST_MAIN(ParserTests)
#include "ParserTests.moc"
//
// Created by lukit on 11/7/25.
//