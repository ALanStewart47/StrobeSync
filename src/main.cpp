#include "ui/dashboard.h"
#include "ui/theme.h"

#include <QApplication>
#include <QIcon>
#include <QScreen>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("StrobeSync");
    QApplication::setWindowIcon(QIcon(":/strobesync/strobesync.png"));
    theme::apply(app);
    Dashboard window;
    const QSize desktop = window.screen()->availableGeometry().size();
    window.resize(QSize(1170, 766).boundedTo(desktop - QSize(28, 54)));
    window.show();
    return app.exec();
}
