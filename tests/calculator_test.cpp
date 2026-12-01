#include "core/timing.h"
#include "ui/dashboard.h"
#include "ui/theme.h"
#include "ui/waveform.h"

#include <QApplication>
#include <QButtonGroup>
#include <QDir>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QTest>
#include <cmath>

namespace {
bool near(double a, double b) { return std::abs(a - b) < 1e-9; }

// Pick a visible signal pixel without reusing the widget's time-to-coordinate calculation.
template <typename Matches>
QPoint lastSignalPixel(const QPixmap &pixmap, double verticalFraction, Matches matches)
{
    const auto image = pixmap.toImage();
    const qreal scale = pixmap.devicePixelRatio();
    const int y = qRound(image.height() * verticalFraction);
    for (int x = image.width() - 2; x > image.width() / 2; --x) {
        const auto c = image.pixelColor(x, y);
        if (matches(c))
            return QPoint(qRound(x / scale), qRound(y / scale));
    }
    return {-1, -1};
}

bool savePreview(Dashboard &dashboard, const QString &name)
{
    const QString directory = qEnvironmentVariable("STROBESYNC_SCREENSHOTS");
    if (directory.isEmpty())
        return true;
    const auto file = QString("%1-%2.png").arg(name, qEnvironmentVariable("QT_SCALE_FACTOR", "1"));
    return QDir().mkpath(directory) && dashboard.grab().save(QDir(directory).filePath(file));
}
} // namespace

class CalculatorTest : public QObject {
    Q_OBJECT
private slots:
    void referenceValues()
    {
        auto t = timing::calculate({});
        QCOMPARE(t.safeCameraHz, 57.0);
        QVERIFY(near(t.intervalMs, 1000.0 / 60));
        QCOMPARE(t.externalHz, 30.0);
        QCOMPARE(t.dutyPercent, 6.0);
        t = timing::calculate({60, 2, 10, timing::Basis::Recommended});
        QVERIFY(near(t.intervalMs, 1000.0 / 57));
        QCOMPARE(t.externalHz, 28.5);
        QCOMPARE(t.dutyPercent, 5.7);
    }

    void sequenceAndLimits()
    {
        for (const int fps : {10, 60, 499, 500}) {
            for (int n = 1; n <= 4; ++n) {
                for (const auto mode : {timing::Basis::Theoretical, timing::Basis::Recommended}) {
                    const auto t = timing::calculate({fps, n, 50, mode});
                    int external = 0, camera = 0, strobe = 0;
                    for (const auto &pulse : t.pulses) {
                        QVERIFY(pulse.riseMs < t.durationMs);
                        if (pulse.signal == timing::Signal::External) {
                            QVERIFY(near(pulse.riseMs, external++ * t.externalPeriodMs));
                            QCOMPARE(pulse.channel, 0);
                        } else {
                            int &index = pulse.signal == timing::Signal::Camera ? camera : strobe;
                            QCOMPARE(pulse.channel, index % n + 1);
                            QVERIFY(near(pulse.riseMs, index++ * t.intervalMs));
                        }
                        QVERIFY(near(pulse.fallMs - pulse.riseMs,
                                     pulse.signal == timing::Signal::Strobe ? 5.0 : 0.05));
                    }
                    QCOMPARE(external, 2);
                    QCOMPARE(camera, 2 * n);
                    QCOMPARE(strobe, camera);
                    QVERIFY(near(t.durationMs, 2 * n * t.intervalMs));
                }
            }
        }
        const auto clipped = timing::calculate({999, 0, 100});
        QCOMPARE(clipped.settings.cameraFps, 500);
        QCOMPARE(clipped.settings.channels, 1);
        QCOMPARE(clipped.settings.strobeTenthsMs, 50);
        QVERIFY(clipped.pulses.back().fallMs > clipped.durationMs);
        QCOMPARE(timing::calculate({10, 4, 1}).dutyPercent, 0.1);
        QVERIFY(!timing::calculate({100, 2, 10}).dutyWarning());
        QVERIFY(timing::calculate({101, 2, 10}).dutyWarning());
        QVERIFY(!timing::calculate({199, 2, 50}).noLowGap());
        QVERIFY(timing::calculate({200, 2, 50}).noLowGap());
    }

    void controlsAndWarnings()
    {
        Dashboard dashboard;
        dashboard.setAttribute(Qt::WA_DontShowOnScreen);
        dashboard.resize(1160, 700);
        dashboard.show();
        QCoreApplication::processEvents();
        auto *fps = dashboard.findChild<QSpinBox *>("fps");
        auto *slider = dashboard.findChild<QSlider *>("fpsSlider");
        auto *width = dashboard.findChild<QDoubleSpinBox *>("widthMs");
        auto *widthSlider = dashboard.findChild<QSlider *>("widthSlider");
        auto *channels = dashboard.findChild<QButtonGroup *>("channels");
        auto *basis = dashboard.findChild<QButtonGroup *>("basis");
        auto *alarm = dashboard.findChild<QFrame *>("dutyCard");
        auto *overlap = dashboard.findChild<QLabel *>("overlap");
        QVERIFY(fps && slider && width && widthSlider && channels && basis && alarm && overlap);
        auto value = [&](const char *name) { return dashboard.findChild<QLabel *>(name)->text(); };
        QCOMPARE(value("metric0"), "57.0");
        QCOMPARE(value("metric1"), "16.67");
        QCOMPARE(value("metric2"), "30.0");
        QCOMPARE(value("dutyValue"), "6.0");
        QVERIFY(savePreview(dashboard, "dashboard"));
        QTest::mouseClick(basis->button(1), Qt::LeftButton);
        QCOMPARE(value("metric1"), "17.54");
        QCOMPARE(value("metric2"), "28.5");
        QVERIFY(value("chartBasis").contains("推荐"));
        QTest::mouseClick(basis->button(0), Qt::LeftButton);
        QTest::mouseClick(channels->button(4), Qt::LeftButton);
        QCOMPARE(value("metric2"), "15.0");
        fps->setFocus();
        QTest::keyClick(fps, Qt::Key_Up);
        QCOMPARE(slider->value(), 61);
        slider->setValue(100);
        QCOMPARE(fps->value(), 100);
        QVERIFY(!alarm->property("alarm").toBool());
        width->setFocus();
        QTest::keyClick(width, Qt::Key_Up);
        QCOMPARE(widthSlider->value(), 11);
        QVERIFY(alarm->property("alarm").toBool());
        widthSlider->setValue(50);
        QCOMPARE(width->value(), 5.0);
        slider->setValue(200);
        QVERIFY(overlap->isVisible());
        QVERIFY(overlap->text().contains("等于"));
        slider->setValue(500);
        QVERIFY(overlap->text().contains("发生脉冲重叠"));
        QCoreApplication::processEvents();
        QVERIFY(savePreview(dashboard, "overlap"));
        width->setValue(0.1);
        QVERIFY(!alarm->property("alarm").toBool());
        QVERIFY(!overlap->isVisible());
    }

    void scaledHoverAndLayout()
    {
        Dashboard dashboard;
        dashboard.setAttribute(Qt::WA_DontShowOnScreen);
        dashboard.resize(1160, 700);
        dashboard.show();
        QCoreApplication::processEvents();
        auto *wave = dashboard.findChild<Waveform *>();
        auto *tip = dashboard.findChild<QLabel *>("pulseTip");
        QVERIFY(wave && tip);
        const auto pixmap = wave->grab();
        bool forced = false;
        const double scale = qEnvironmentVariable("QT_SCALE_FACTOR").toDouble(&forced);
        if (forced && QGuiApplication::platformName() == "offscreen")
            QVERIFY(near(pixmap.devicePixelRatio(), scale));
        auto moveTo = [&](QPoint point) {
            QTest::mouseMove(dashboard.windowHandle(), wave->mapTo(&dashboard, point));
        };
        const QPoint external = lastSignalPixel(pixmap, 0.25, [](QColor c) {
            return c.blue() - c.red() > 100 && c.blue() - c.green() > 65;
        });
        QVERIFY(external.x() >= 0);
        moveTo(external);
        QTRY_VERIFY(tip->isVisible());
        QVERIFY(tip->text().contains("公共输入"));
        QVERIFY(tip->text().contains("33.333 ms"));
        const QPoint camera = lastSignalPixel(pixmap, 0.53, [](QColor c) {
            return c.green() - c.red() > 68 && c.green() - c.blue() > 20;
        });
        QVERIFY(camera.x() >= 0);
        moveTo(camera);
        QTRY_VERIFY(tip->isVisible());
        for (const auto *field : {"CH2", "50.000 ms", "50.050 ms", "50 µs"})
            QVERIFY(tip->text().contains(QString::fromUtf8(field)));
        QVERIFY(wave->rect().contains(tip->geometry()));
        const QPoint strobe = lastSignalPixel(pixmap, 0.77, [](QColor c) {
            return c.red() - c.green() > 38 && c.green() - c.blue() > 60;
        });
        QVERIFY(strobe.x() >= 0);
        moveTo(strobe);
        QVERIFY(tip->text().contains("51.000 ms"));
        QVERIFY(tip->text().contains("1.000 ms"));
        moveTo(QPoint(7, 5));
        QTRY_VERIFY(!tip->isVisible());
        dashboard.resize(480, 600);
        QCoreApplication::processEvents();
        const auto *first = dashboard.findChild<QLabel *>("metric0");
        const auto *third = dashboard.findChild<QLabel *>("metric2");
        QVERIFY(first->mapTo(&dashboard, QPoint()).y() < third->mapTo(&dashboard, QPoint()).y());
        QTRY_VERIFY2_WITH_TIMEOUT(dashboard.widget()->width() <= dashboard.viewport()->width(),
            qPrintable(QString("page %1, minimum %2, viewport %3").arg(dashboard.widget()->width())
            .arg(dashboard.widget()->minimumSizeHint().width()).arg(dashboard.viewport()->width())), 1500);
        dashboard.ensureWidgetVisible(wave);
        QCoreApplication::processEvents();
        QVERIFY(savePreview(dashboard, "narrow"));

        dashboard.findChild<QSpinBox *>("fps")->setValue(500);
        dashboard.findChild<QDoubleSpinBox *>("widthMs")->setValue(5.0);
        dashboard.findChild<QButtonGroup *>("channels")->button(4)->click();
        QCoreApplication::processEvents();
        dashboard.ensureWidgetVisible(wave);
        QCoreApplication::processEvents();
        const QPoint clipped = lastSignalPixel(wave->grab(), 0.77, [](QColor c) {
            return c.red() - c.green() > 38 && std::abs(c.green() - c.blue()) < 10;
        });
        QVERIFY(clipped.x() >= 0);
        moveTo(clipped);
        QTRY_VERIFY(tip->isVisible());
        QVERIFY(tip->text().contains("CH3") && tip->text().contains("CH4"));
        QVERIFY(tip->text().contains("17.000 ms") && tip->text().contains("19.000 ms"));
    }
};

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    theme::apply(app);
    CalculatorTest tests;
    return QTest::qExec(&tests, argc, argv);
}

#include "calculator_test.moc"
