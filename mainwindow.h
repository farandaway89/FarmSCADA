#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QTextEdit>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QTimer>
#include <QLCDNumber>
#include <QRandomGenerator>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QStatusBar>        // ← 이 줄을 추가하세요!
#include <QTextCursor>       // ← 이 줄도 추가하세요!

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void updateSensorData();
    void onPumpClicked();
    void onFanClicked();
    void onHeaterClicked();
    void autoControl();

private:
    // UI 컴포넌트
    QWidget *centralWidget;
    QGridLayout *mainLayout;

    // 센서 디스플레이
    QGroupBox *sensorGroup;
    QLCDNumber *tempLCD;
    QLCDNumber *humidityLCD;
    QLCDNumber *soilLCD;
    QLCDNumber *phLCD;

    // 장비 제어
    QGroupBox *controlGroup;
    QPushButton *pumpBtn;
    QPushButton *fanBtn;
    QPushButton *heaterBtn;
    QPushButton *autoBtn;

    // 로그
    QTextEdit *logEdit;

    // 타이머
    QTimer *sensorTimer;
    QTimer *controlTimer;

    // 데이터
    double temperature;
    double humidity;
    double soilMoisture;
    double ph;

    bool pumpStatus;
    bool fanStatus;
    bool heaterStatus;
    bool autoMode;

    // 데이터베이스
    QSqlDatabase db;

    void setupUI();
    void setupDatabase();
    void addLog(const QString &message);
    void saveToDatabase(const QString &type, const QString &data);
};

#endif // MAINWINDOW_H
