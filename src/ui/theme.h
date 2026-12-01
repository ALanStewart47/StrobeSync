#pragma once

#include <QFont>

class QApplication;

namespace theme {
QFont text(int pixels, QFont::Weight weight = QFont::Normal);
QFont number(int pixels, QFont::Weight weight = QFont::Normal);
void apply(QApplication &app);
}
