#include "ui/waveform.h"
#include "ui/theme.h"

#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <algorithm>
#include <array>
#include <cmath>

namespace {
using timing::Signal;
struct Track {
    Signal signal;
    const char *title;
    const char *code;
    QColor color;
};
const std::array<Track, 3> tracks{{
    {Signal::External, "外部触发输入", "EXT TRIGGER", QColor("#3B82F6")},
    {Signal::Camera, "相机触发输出", "CAM OUT", QColor("#10B981")},
    {Signal::Strobe, "光源频闪输出", "STROBE", QColor("#F59E0B")}
}};
const QColor ink("#34465F"), muted("#64748B"), grid("#E2E8F0");

QColor tint(QColor color, int alpha)
{
    color.setAlpha(alpha);
    return color;
}

QRectF lane(const QRectF &plot, Signal signal)
{
    const qreal height = plot.height() / tracks.size();
    return {plot.left(), plot.top() + static_cast<int>(signal) * height, plot.width(), height};
}

qreal highY(const QRectF &row) { return row.top() + row.height() * 0.40; }
qreal lowY(const QRectF &row) { return row.top() + row.height() * 0.79; }

double tickStep(double duration, qreal width)
{
    const double rough = duration / std::max(2.0, width / 85.0);
    const double magnitude = std::pow(10.0, std::floor(std::log10(rough)));
    for (double factor : {1.0, 2.0, 5.0, 10.0})
        if (factor * magnitude >= rough)
            return factor * magnitude;
    return 10.0 * magnitude;
}

QString fixed(double value, int decimals) { return QString::number(value, 'f', decimals); }
} // namespace

Waveform::Waveform(QWidget *parent) : QWidget(parent), tip_(new QLabel(this))
{
    setObjectName("waveform");
    setAccessibleName("三轨数字时序波形");
    setMouseTracking(true);
    setMinimumHeight(248);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    tip_->setObjectName("pulseTip");
    tip_->setAttribute(Qt::WA_TransparentForMouseEvents);
    tip_->setTextFormat(Qt::RichText);
    tip_->setFont(theme::text(12));
    tip_->hide();
}

void Waveform::setTimeline(const timing::Timeline &timeline)
{
    timeline_ = timeline;
    setAccessibleDescription(QString("两个外部触发周期，共 %1 ms，相邻相机脉冲间隔 %2 ms。")
                             .arg(fixed(timeline.durationMs, 2), fixed(timeline.intervalMs, 2)));
    clearHover();
    update();
}

QRectF Waveform::plotArea() const
{
    const int left = width() < 610 ? 108 : 142;
    return {qreal(left), 32, qreal(width() - left - 13), qreal(height() - 66)};
}

qreal Waveform::xAt(double timeMs, const QRectF &plot) const
{
    return plot.left() + timeMs / timeline_.durationMs * plot.width();
}

QRectF Waveform::pulseArea(const timing::Pulse &pulse, const QRectF &plot) const
{
    const QRectF row = lane(plot, pulse.signal);
    const qreal x = xAt(pulse.riseMs, plot);
    qreal width = xAt(pulse.fallMs, plot) - x;
    if (pulse.signal != Signal::Strobe)
        width = std::max(width, 3.5);
    return {x, highY(row), width, lowY(row) - highY(row)};
}

void Waveform::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::TextAntialiasing);
    const QRectF plot = plotArea();
    drawGrid(p, plot);
    drawSignals(p, plot);
    drawInterval(p, plot);
}

void Waveform::drawGrid(QPainter &p, const QRectF &plot) const
{
    const qreal middle = xAt(timeline_.externalPeriodMs, plot);
    p.fillRect(QRectF(0, 4, plot.left() - 1, plot.bottom() - 4), QColor("#F8FAFC"));
    const std::array<QString, 2> groups{"外触发周期 1", "外触发周期 2"};
    p.setFont(theme::text(11, QFont::DemiBold));
    for (int i = 0; i < 2; ++i) {
        QRectF band(i ? middle : plot.left(), 4, plot.width() / 2, 24);
        p.fillRect(band, i ? QColor("#F0F4F9") : QColor("#ECF3FC"));
        p.setPen(QColor("#516D8D"));
        p.drawText(band, Qt::AlignCenter, groups[i]);
    }
    p.setPen(muted);
    p.drawText(QRectF(9, 4, plot.left() - 15, 24), Qt::AlignVCenter | Qt::AlignLeft, "信号 / 电平");
    p.fillRect(lane(plot, Signal::Camera), QColor("#FAFCFE"));

    p.setFont(theme::number(11));
    const double step = tickStep(timeline_.durationMs, plot.width());
    const int decimals = std::max(0, -int(std::floor(std::log10(step))));
    const int count = int(std::ceil(timeline_.durationMs / step));
    const QString end = fixed(timeline_.durationMs, 2);
    const qreal endWidth = p.fontMetrics().horizontalAdvance(end) + 3;
    for (int i = 0; i < count; ++i) {
        const double time = i * step;
        const qreal x = xAt(time, plot);
        p.setPen(grid);
        p.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom() + 4));
        const QString label = fixed(time, decimals);
        const qreal half = p.fontMetrics().horizontalAdvance(label) / 2.0;
        if (x + half + 6 < plot.right() - endWidth) {
            p.setPen(muted);
            p.drawText(QRectF(x - half - 2, plot.bottom() + 6, half * 2 + 4, 19), Qt::AlignCenter, label);
        }
    }
    p.setPen(muted);
    p.drawText(QRectF(plot.right() - endWidth, plot.bottom() + 6, endWidth, 19),
               Qt::AlignRight | Qt::AlignVCenter, end);
    p.setFont(theme::text(11));
    p.drawText(QRectF(9, plot.bottom() + 6, plot.left() - 13, 19), Qt::AlignVCenter, "时间 (ms)");
    p.setPen(QPen(QColor("#A9BBD1"), 1, Qt::DashLine));
    p.drawLine(QPointF(middle, 4), QPointF(middle, plot.bottom()));
    for (const auto &track : tracks) {
        const QRectF row = lane(plot, track.signal);
        p.setPen(grid);
        p.drawLine(QPointF(0, row.top()), QPointF(plot.right(), row.top()));
        p.fillRect(QRectF(8, row.center().y() - 11, 3, 23), track.color);
        p.setFont(theme::text(width() < 610 ? 12 : 14, QFont::DemiBold));
        p.setPen(ink);
        p.drawText(QRectF(17, row.center().y() - 18, plot.left() - 32, 21),
                   Qt::AlignLeft | Qt::AlignVCenter, QString::fromUtf8(track.title));
        p.setFont(theme::number(10));
        p.setPen(muted);
        p.drawText(QRectF(17, row.center().y() + 4, 91, 14),
                   Qt::AlignLeft | Qt::AlignVCenter, QString::fromLatin1(track.code));
        for (int level : {0, 1}) {
            const qreal y = level ? highY(row) : lowY(row);
            p.drawText(QRectF(plot.left() - 16, y - 8, 10, 16), Qt::AlignCenter, QString::number(level));
        }
    }
    p.setPen(grid);
    p.drawLine(plot.bottomLeft(), plot.bottomRight());
    p.drawLine(plot.topLeft(), plot.bottomLeft());
    p.drawLine(plot.topRight(), plot.bottomRight());
}

void Waveform::drawSignals(QPainter &p, const QRectF &plot) const
{
    p.save();
    p.setClipRect(plot.adjusted(-0.5, 0, 0.5, 0));
    p.setRenderHint(QPainter::Antialiasing);
    const qreal slotWidth = xAt(timeline_.intervalMs, plot) - plot.left();
    for (const auto &track : tracks) {
        const QColor color = track.signal == Signal::Strobe && timeline_.dutyWarning()
                                 ? QColor("#EF4444") : track.color;
        const qreal low = lowY(lane(plot, track.signal));
        qreal previousEnd = plot.left();
        for (int i = 0; i < int(timeline_.pulses.size()); ++i) {
            const auto &pulse = timeline_.pulses[i];
            if (pulse.signal != track.signal)
                continue;
            const QRectF area = pulseArea(pulse, plot);
            p.setPen(QPen(color, 1.7));
            if (previousEnd < area.left())
                p.drawLine(QPointF(previousEnd, low), area.bottomLeft());
            previousEnd = std::max(previousEnd, area.right());
            const bool active = std::find(hovered_.begin(), hovered_.end(), i) != hovered_.end();
            p.fillRect(area, tint(color, active ? 98 : 46));
            p.setPen(QPen(color, active ? 2.7 : 1.8, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
            QPainterPath edge(area.bottomLeft());
            edge.lineTo(area.topLeft());
            edge.lineTo(area.topRight());
            edge.lineTo(area.bottomRight());
            p.drawPath(edge);
            if (track.signal == Signal::Strobe) {
                p.setFont(theme::number(slotWidth < 32 ? 9 : 11, QFont::DemiBold));
                p.setPen(timeline_.dutyWarning() ? QColor("#B4232D") : QColor("#926008"));
                p.drawText(QRectF(area.left() + 2, area.top() - 19, slotWidth - 3, 17),
                           Qt::AlignLeft | Qt::AlignVCenter, QString("CH%1").arg(pulse.channel));
            }
        }
        if (previousEnd < plot.right()) {
            p.setPen(QPen(color, 1.7));
            p.drawLine(QPointF(previousEnd, low), QPointF(plot.right(), low));
        }
    }
    p.restore();
}

void Waveform::drawInterval(QPainter &p, const QRectF &plot) const
{
    const qreal x1 = plot.left(), x2 = xAt(timeline_.intervalMs, plot);
    const auto row = lane(plot, Signal::Camera);
    const qreal y = std::max(row.top() + 18, highY(row) - 13);
    const QColor annotation("#506A83");
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(annotation, 1));
    p.drawLine(QPointF(x1, y), QPointF(x2, y));
    for (const auto [x, sign] : {std::pair<qreal, int>{x1, 1}, {x2, -1}}) {
        p.drawLine(QPointF(x, y), QPointF(x + sign * 4, y - 2.5));
        p.drawLine(QPointF(x, y), QPointF(x + sign * 4, y + 2.5));
        p.drawLine(QPointF(x, y - 4), QPointF(x, y + 4));
    }
    p.setFont(theme::number(11));
    const QString label = QString("ΔTmin = %1 ms").arg(fixed(timeline_.intervalMs, 2));
    const qreal textWidth = p.fontMetrics().horizontalAdvance(label) + 8;
    const qreal start = x2 - x1 >= textWidth + 18 ? (x1 + x2 - textWidth) / 2 : x2 + 5;
    QRectF box(start, y - 8, textWidth, 16);
    if (box.right() > plot.right()) {
        box.moveRight(plot.right());
        box.moveBottom(y - 2);
    }
    p.fillRect(box, QColor("#FAFCFE"));
    p.drawText(box, Qt::AlignCenter, label);
}

void Waveform::mouseMoveEvent(QMouseEvent *event)
{
    const QPointF pos = event->position();
    const QRectF plot = plotArea();
    std::vector<int> hits;
    if (plot.adjusted(-2, 0, 1, 0).contains(pos)) {
        for (int i = 0; i < int(timeline_.pulses.size()); ++i) {
            if (pulseArea(timeline_.pulses[i], plot).adjusted(-2, -3, 2, 3).contains(pos))
                hits.push_back(i);
        }
    }
    if (hits.empty()) {
        clearHover();
        return;
    }
    if (hits != hovered_) {
        hovered_ = hits;
        QStringList sections;
        for (const int i : hits) {
            const auto &pulse = timeline_.pulses[i];
            const double width = pulse.fallMs - pulse.riseMs;
            const QString channel = pulse.channel ? QString("CH%1").arg(pulse.channel) : QString("公共输入");
            QString block = QString("<b>%1</b>　通道 %2<br>上升沿 %3 ms　下降沿 %4 ms<br>脉宽 %5 ms")
                .arg(QString::fromUtf8(tracks[static_cast<int>(pulse.signal)].title), channel,
                     fixed(pulse.riseMs, 3), fixed(pulse.fallMs, 3), fixed(width, 3));
            if (pulse.signal != Signal::Strobe)
                block += QString("（%1 µs）").arg(qRound(width * 1000));
            sections << block;
        }
        tip_->setText(sections.join("<br>"));
        tip_->adjustSize();
        tip_->show();
        tip_->raise();
        update();
    }
    const int x = qRound(pos.x()), y = qRound(pos.y());
    const int left = x + 14 + tip_->width() <= width() ? x + 14 : x - tip_->width() - 10;
    const int top = y + 12 + tip_->height() <= height() ? y + 12 : y - tip_->height() - 10;
    tip_->move(std::clamp(left, 0, std::max(0, width() - tip_->width())),
               std::clamp(top, 0, std::max(0, height() - tip_->height())));
}

void Waveform::clearHover()
{
    if (!hovered_.empty()) {
        hovered_.clear();
        tip_->hide();
        update();
    }
}

void Waveform::leaveEvent(QEvent *event)
{
    clearHover();
    QWidget::leaveEvent(event);
}

void Waveform::resizeEvent(QResizeEvent *event)
{
    clearHover();
    QWidget::resizeEvent(event);
}
