#include <QtTest/QtTest>
#include "../src/overlay/VideoOverlay.h"

class OverlayTests : public QObject {
    Q_OBJECT
private slots:
    void testOverlayApply() {
        VideoOverlay overlay("data/sample.mp4", "data/sample.csv");
        QVERIFY(overlay.applyOverlay("data/output.mp4"));
    }
};

QTEST_MAIN(OverlayTests)
#include "OverlayTests.moc"
//
// Created by lukit on 11/7/25.
//