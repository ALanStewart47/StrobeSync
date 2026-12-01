#include "ui/theme.h"

#include <QApplication>
#include <QFile>
#include <QFontDatabase>
#include <QStyleFactory>

namespace theme {

QFont text(int pixels, QFont::Weight weight)
{
    QFont font;
    font.setFamilies({"Microsoft YaHei UI", "PingFang SC", "Noto Sans CJK SC",
                      "Noto Sans SC", "Source Han Sans SC", "sans-serif"});
    font.setPixelSize(pixels);
    font.setWeight(weight);
    return font;
}

QFont number(int pixels, QFont::Weight weight)
{
    QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    font.setFamilies({"Cascadia Mono", "Consolas", "Menlo", "DejaVu Sans Mono", font.family()});
    font.setPixelSize(pixels);
    font.setWeight(weight);
    return font;
}

void apply(QApplication &app)
{
    app.setStyle(QStyleFactory::create("Fusion"));
    app.setFont(text(13));
    QFile sheet(":/strobesync/theme.qss");
    if (sheet.open(QIODevice::ReadOnly))
        app.setStyleSheet(QString::fromUtf8(sheet.readAll()));
}

} // namespace theme
