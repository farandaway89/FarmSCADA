#include <QApplication>
#include <QDebug>
#include <QDir>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setApplicationName("농업용 SCADA 시스템");
    app.setApplicationVersion("2.0");

    qDebug() << "🌾 농업용 SCADA 시스템 v2.0 시작 중...";
    qDebug() << "Qt 버전:" << qVersion();

    MainWindow window;
    window.show();

    qDebug() << "✅ 시스템 준비 완료!";
    qDebug() << "📊 기능: 실시간 센서 모니터링 + 자동 장비 제어";

    return app.exec();
}
