#include "ui/dashboard.h"
#include "ui/theme.h"
#include "ui/waveform.h"

#include <QButtonGroup>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QResizeEvent>
#include <QSlider>
#include <QSpinBox>
#include <QStyle>
#include <QVBoxLayout>

namespace {
QLabel *label(const QString &text, const QFont &font, const char *role = nullptr)
{
    auto *result = new QLabel(text);
    result->setFont(font);
    if (role)
        result->setProperty("role", role);
    return result;
}

QFrame *card()
{
    auto *frame = new QFrame;
    frame->setProperty("card", true);
    auto *shadow = new QGraphicsDropShadowEffect(frame);
    shadow->setBlurRadius(8);
    shadow->setOffset(0, 2);
    shadow->setColor(QColor(24, 43, 67, 14));
    frame->setGraphicsEffect(shadow);
    return frame;
}

QFrame *segments(QButtonGroup *group, const QStringList &names, int firstId, int selected)
{
    auto *frame = new QFrame;
    frame->setProperty("segments", true);
    auto *row = new QHBoxLayout(frame);
    row->setContentsMargins(3, 3, 3, 3);
    row->setSpacing(2);
    for (int i = 0; i < names.size(); ++i) {
        auto *button = new QPushButton(names[i]);
        button->setProperty("segment", true);
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setMinimumHeight(25);
        button->setFocusPolicy(Qt::StrongFocus);
        group->addButton(button, i + firstId);
        button->setChecked(i + firstId == selected);
        row->addWidget(button, 1);
    }
    return frame;
}

QWidget *sliderField(const QString &title, QAbstractSpinBox *editor, QSlider *slider,
                     const QString &minimum, const QString &maximum)
{
    auto *field = new QWidget;
    field->setObjectName("parameter");
    auto *layout = new QVBoxLayout(field);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);
    auto *caption = label(title, theme::text(14, QFont::DemiBold));
    caption->setBuddy(editor);
    editor->setAccessibleName(title);
    editor->setButtonSymbols(QAbstractSpinBox::NoButtons);
    editor->setAlignment(Qt::AlignCenter);
    editor->setFont(theme::number(14, QFont::DemiBold));
    editor->setFixedWidth(80);
    editor->setMinimumHeight(25);
    auto *top = new QHBoxLayout;
    top->addWidget(caption);
    top->addStretch();
    top->addWidget(editor);
    layout->addLayout(top);
    slider->setAccessibleName(title + "滑块");
    slider->setFixedHeight(22);
    layout->addWidget(slider);
    auto *ends = new QHBoxLayout;
    ends->addWidget(label(minimum, theme::number(11), "secondary"));
    ends->addStretch();
    ends->addWidget(label(maximum, theme::number(11), "secondary"));
    layout->addLayout(ends);
    return field;
}

void setAlarm(QWidget *widget, bool alarm)
{
    if (widget->property("alarm").toBool() != alarm) {
        widget->setProperty("alarm", alarm);
        widget->style()->unpolish(widget);
        widget->style()->polish(widget);
        widget->update();
    }
}
} // namespace

Dashboard::Dashboard(QWidget *parent) : QScrollArea(parent)
{
    const timing::Settings defaults;
    setObjectName("dashboard");
    setWindowTitle("StrobeSync · 工业视觉光源控制器");
    setFrameShape(QFrame::NoFrame);
    setWidgetResizable(true);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setMinimumSize(380, 340);
    auto *page = new QWidget;
    page->setObjectName("page");
    auto *stack = new QVBoxLayout(page);
    stack->setContentsMargins(23, 18, 23, 20);
    stack->setSpacing(14);

    headerLayout_ = new QGridLayout;
    headerLayout_->setSpacing(9);
    titleBlock_ = new QWidget;
    auto *titleRow = new QHBoxLayout(titleBlock_);
    titleRow->setContentsMargins(0, 0, 0, 0);
    titleRow->setSpacing(12);
    auto *mark = new QLabel;
    mark->setPixmap(QPixmap(":/strobesync/strobesync.png"));
    mark->setScaledContents(true);
    mark->setFixedSize(46, 46);
    titleRow->addWidget(mark);
    auto *titles = new QVBoxLayout;
    titles->setSpacing(0);
    titles->addWidget(label("StrobeSync", theme::number(14, QFont::DemiBold), "brand"));
    titles->addWidget(label("相机输出时序计算器", theme::text(25, QFont::Bold)));
    titleRow->addLayout(titles);
    titleRow->addStretch();
    basis_ = new QButtonGroup(this);
    basis_->setObjectName("basis");
    basisBlock_ = new QWidget;
    auto *modeRow = new QHBoxLayout(basisBlock_);
    modeRow->setContentsMargins(0, 0, 0, 0);
    modeRow->setSpacing(8);
    modeRow->addWidget(label("计算基准", theme::text(12), "secondary"));
    auto *modes = segments(basis_, {"理论时序", "推荐时序"}, 0, 0);
    modes->setObjectName("modeButtons");
    modeRow->addWidget(modes, 0, Qt::AlignVCenter);
    stack->addLayout(headerLayout_);

    auto *controls = card();
    controls->setObjectName("parameters");
    parameterLayout_ = new QGridLayout(controls);
    parameterLayout_->setContentsMargins(17, 12, 17, 12);
    parameterLayout_->setHorizontalSpacing(28);
    parameterLayout_->setVerticalSpacing(12);
    fps_ = new QSpinBox;
    fps_->setObjectName("fps");
    fps_->setRange(timing::minFps, timing::maxFps);
    fps_->setSuffix(" FPS");
    fpsSlider_ = new QSlider(Qt::Horizontal);
    fpsSlider_->setObjectName("fpsSlider");
    fpsSlider_->setRange(fps_->minimum(), fps_->maximum());
    fps_->setValue(defaults.cameraFps);
    fpsSlider_->setValue(fps_->value());
    parameters_[0] = sliderField("相机实际帧率", fps_, fpsSlider_, "10 FPS", "500 FPS");

    auto *channelField = new QWidget;
    auto *channelLayout = new QVBoxLayout(channelField);
    channelLayout->setContentsMargins(0, 0, 0, 0);
    channelLayout->setSpacing(3);
    channelLayout->addWidget(label("分时频闪通道数", theme::text(14, QFont::DemiBold)));
    channels_ = new QButtonGroup(this);
    channels_->setObjectName("channels");
    channelLayout->addWidget(segments(channels_, {"1 路", "2 路", "3 路", "4 路"}, 1, defaults.channels));
    channelHint_ = label({}, theme::text(11), "secondary");
    channelLayout->addWidget(channelHint_);
    parameters_[1] = channelField;

    width_ = new QDoubleSpinBox;
    width_->setObjectName("widthMs");
    width_->setLocale(QLocale::c());
    width_->setDecimals(1);
    width_->setRange(timing::minWidthTenths / 10.0, timing::maxWidthTenths / 10.0);
    width_->setSingleStep(0.1);
    width_->setSuffix(" ms");
    width_->setValue(defaults.strobeTenthsMs / 10.0);
    widthSlider_ = new QSlider(Qt::Horizontal);
    widthSlider_->setObjectName("widthSlider");
    widthSlider_->setRange(timing::minWidthTenths, timing::maxWidthTenths);
    widthSlider_->setValue(defaults.strobeTenthsMs);
    parameters_[2] = sliderField("单次光源脉宽", width_, widthSlider_, "0.1 ms", "5.0 ms");
    stack->addWidget(controls);

    const std::array<QString, 4> captions{"相机输出安全上限", "最小触发脉冲间隔", "最大外部输入频率", "光源单周期占空比"};
    const std::array<QString, 4> units{"Hz", "ms", "Hz", "%"};
    const std::array<QString, 4> marks{"#10B981", "#71829C", "#3B82F6", "#F59E0B"};
    const std::array<QString, 4> notes{"预留 5% 读出余量", "相邻相机触发上升沿", "每次外触发完成一组", "单帧时隙 · 预警阈值 10%"};
    metricLayout_ = new QGridLayout;
    metricLayout_->setSpacing(11);
    for (int i = 0; i < int(metrics_.size()); ++i) {
        auto *frame = card();
        auto *column = new QVBoxLayout(frame);
        column->setContentsMargins(15, 11, 13, 11);
        column->setSpacing(3);
        auto *head = new QHBoxLayout;
        head->setSpacing(7);
        auto *dot = new QFrame;
        dot->setFixedSize(4, 13);
        dot->setStyleSheet(QString("background: %1; border-radius: 2px;").arg(marks[i]));
        head->addWidget(dot);
        head->addWidget(label(captions[i], theme::text(13, QFont::DemiBold)));
        head->addStretch();
        column->addLayout(head);
        auto *valueRow = new QHBoxLayout;
        valueRow->setSpacing(5);
        auto *value = label({}, theme::number(32, QFont::DemiBold));
        value->setObjectName(i == 3 ? "dutyValue" : QString("metric%1").arg(i));
        valueRow->addWidget(value, 0, Qt::AlignBaseline);
        valueRow->addWidget(label(units[i], theme::number(14), "unit"), 0, Qt::AlignBaseline);
        valueRow->addStretch();
        column->addLayout(valueRow);
        auto *note = label(notes[i], theme::text(11), "secondary");
        column->addWidget(note, 0, Qt::AlignLeft);
        metrics_[i] = {frame, value, note};
    }
    metrics_[3].card->setObjectName("dutyCard");
    metrics_[3].note->setObjectName("dutyNote");
    stack->addLayout(metricLayout_);
    overlap_ = label({}, theme::text(12, QFont::DemiBold));
    overlap_->setObjectName("overlap");
    overlap_->setWordWrap(true);
    stack->addWidget(overlap_);

    auto *chart = card();
    auto *chartLayout = new QVBoxLayout(chart);
    chartLayout->setContentsMargins(14, 12, 14, 8);
    chartLayout->setSpacing(7);
    auto *chartHeader = new QHBoxLayout;
    auto *chartTitle = new QVBoxLayout;
    chartTitle->setSpacing(2);
    chartTitle->addWidget(label("时序波形", theme::text(18, QFont::Bold)));
    chartBasis_ = label({}, theme::text(12), "secondary");
    chartBasis_->setObjectName("chartBasis");
    chartTitle->addWidget(chartBasis_);
    chartHeader->addLayout(chartTitle);
    chartHeader->addStretch();
    scope_ = label({}, theme::number(12, QFont::DemiBold));
    scope_->setObjectName("scope");
    chartHeader->addWidget(scope_, 0, Qt::AlignVCenter);
    chartLayout->addLayout(chartHeader);
    waveform_ = new Waveform;
    chartLayout->addWidget(waveform_, 1);
    stack->addWidget(chart, 1);

    connect(fpsSlider_, &QSlider::valueChanged, fps_, &QSpinBox::setValue);
    connect(fps_, &QSpinBox::valueChanged, this, [this](int fps) {
        fpsSlider_->setValue(fps);
        recalculate();
    });
    connect(widthSlider_, &QSlider::valueChanged, this, [this](int tenths) { width_->setValue(tenths / 10.0); });
    connect(width_, &QDoubleSpinBox::valueChanged, this, [this](double ms) {
        widthSlider_->setValue(qRound(ms * 10));
        recalculate();
    });
    connect(channels_, &QButtonGroup::idClicked, this, &Dashboard::recalculate);
    connect(basis_, &QButtonGroup::idClicked, this, &Dashboard::recalculate);
    reflow(viewport()->width());
    setWidget(page);
    recalculate();
}

void Dashboard::reflow(int width)
{
    const int headerColumns = width >= 735 ? 2 : 1;
    if (headerColumns_ != headerColumns) {
        headerLayout_->removeWidget(titleBlock_);
        headerLayout_->removeWidget(basisBlock_);
        headerLayout_->addWidget(titleBlock_, 0, 0, Qt::AlignLeft);
        headerLayout_->addWidget(basisBlock_, headerColumns == 2 ? 0 : 1, headerColumns - 1,
                                 headerColumns == 2 ? Qt::AlignRight : Qt::AlignLeft);
        headerLayout_->setColumnStretch(0, 1);
        headerColumns_ = headerColumns;
    }
    const int parameterColumns = width >= 820 ? 3 : 1;
    if (parameterColumns != parameterColumns_) {
        for (int i = 0; i < int(parameters_.size()); ++i) {
            parameterLayout_->removeWidget(parameters_[i]);
            parameterLayout_->addWidget(parameters_[i], i / parameterColumns, i % parameterColumns);
            parameterLayout_->setColumnStretch(i, i < parameterColumns ? 1 : 0);
        }
        parameterColumns_ = parameterColumns;
    }
    const int metricColumns = width >= 910 ? 4 : width >= 455 ? 2 : 1;
    if (metricColumns != metricColumns_) {
        for (int i = 0; i < int(metrics_.size()); ++i) {
            metricLayout_->removeWidget(metrics_[i].card);
            metricLayout_->addWidget(metrics_[i].card, i / metricColumns, i % metricColumns);
            metricLayout_->setColumnStretch(i, i < metricColumns ? 1 : 0);
        }
        metricColumns_ = metricColumns;
    }
}

void Dashboard::resizeEvent(QResizeEvent *event)
{
    QScrollArea::resizeEvent(event);
    reflow(viewport()->width());
}

void Dashboard::recalculate()
{
    const bool recommended = basis_->checkedId() == 1;
    const auto timeline = timing::calculate({fps_->value(), channels_->checkedId(),
        qRound(width_->value() * 10), recommended ? timing::Basis::Recommended : timing::Basis::Theoretical});
    metrics_[0].value->setText(QString::number(timeline.safeCameraHz, 'f', 1));
    metrics_[1].value->setText(QString::number(timeline.intervalMs, 'f', 2));
    metrics_[2].value->setText(QString::number(timeline.externalHz, 'f', 1));
    metrics_[3].value->setText(QString::number(timeline.dutyPercent, 'f', 1));
    metrics_[3].note->setText(timeline.dutyWarning() ? "过驱占空比超限预警" : "单帧时隙 · 预警阈值 10%");
    for (QWidget *item : std::array<QWidget *, 3>{metrics_[3].card, metrics_[3].value, metrics_[3].note})
        setAlarm(item, timeline.dutyWarning());
    overlap_->setText(timeline.dutyPercent > 100.0 ? "脉宽超过帧周期，发生脉冲重叠" :
                      "脉冲重叠预警 · 脉宽等于帧周期，相邻时隙之间的低电平间隔为零");
    overlap_->setVisible(timeline.noLowGap());
    channelHint_->setText(QString("每次外触发产生 %1 个相机脉冲").arg(timeline.settings.channels));
    chartBasis_->setText(recommended ? "推荐时序 · 已预留 5% · 两个外触发周期" :
                                     "理论时序 · 按实际帧率 · 两个外触发周期");
    scope_->setText(QString("%1 ms").arg(timeline.durationMs, 0, 'f', 2));
    scope_->setAccessibleName("波形时间窗 " + scope_->text());
    waveform_->setTimeline(timeline);
}
