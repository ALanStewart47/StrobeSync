#pragma once

#include "core/timing.h"

#include <QWidget>

class QLabel;
class QPainter;

class Waveform : public QWidget {
    Q_OBJECT
public:
    explicit Waveform(QWidget *parent = nullptr);
    void setTimeline(const timing::Timeline &timeline);

protected:
    void paintEvent(QPaintEvent *) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    QRectF plotArea() const;
    qreal xAt(double timeMs, const QRectF &plot) const;
    QRectF pulseArea(const timing::Pulse &pulse, const QRectF &plot) const;
    void drawGrid(QPainter &p, const QRectF &plot) const;
    void drawSignals(QPainter &p, const QRectF &plot) const;
    void drawInterval(QPainter &p, const QRectF &plot) const;
    void clearHover();

    timing::Timeline timeline_ = timing::calculate({});
    QLabel *tip_;
    std::vector<int> hovered_;
};
