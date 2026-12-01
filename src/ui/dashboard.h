#pragma once

#include "core/timing.h"

#include <QScrollArea>
#include <array>

class QButtonGroup;
class QDoubleSpinBox;
class QFrame;
class QGridLayout;
class QLabel;
class QSlider;
class QSpinBox;
class Waveform;

class Dashboard : public QScrollArea {
    Q_OBJECT
public:
    explicit Dashboard(QWidget *parent = nullptr);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    struct Metric { QFrame *card; QLabel *value; QLabel *note; };
    void reflow(int width);
    void recalculate();

    QGridLayout *headerLayout_, *parameterLayout_, *metricLayout_;
    QWidget *titleBlock_, *basisBlock_;
    std::array<QWidget *, 3> parameters_;
    std::array<Metric, 4> metrics_;
    QSpinBox *fps_;
    QDoubleSpinBox *width_;
    QSlider *fpsSlider_, *widthSlider_;
    QButtonGroup *channels_, *basis_;
    QLabel *channelHint_, *chartBasis_, *scope_, *overlap_;
    Waveform *waveform_;
    int headerColumns_ = 0, parameterColumns_ = 0, metricColumns_ = 0;
};
