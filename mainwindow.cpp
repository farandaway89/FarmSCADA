#include "mainwindow.h"
#include <QApplication>
#include <QMessageBox>
#include <QDateTime>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // 초기값 설정
    temperature = 23.0;
    humidity = 65.0;
    soilMoisture = 55.0;
    ph = 6.5;

    pumpStatus = false;
    fanStatus = false;
    heaterStatus = false;
    autoMode = true;

    setupDatabase();
    setupUI();

    // 타이머 설정
    sensorTimer = new QTimer(this);
    connect(sensorTimer, &QTimer::timeout, this, &MainWindow::updateSensorData);
    sensorTimer->start(3000); // 3초마다 센서 데이터 업데이트

    controlTimer = new QTimer(this);
    connect(controlTimer, &QTimer::timeout, this, &MainWindow::autoControl);
    controlTimer->start(5000); // 5초마다 자동제어 실행

    setWindowTitle("농업용 SCADA 시스템 v2.0");
    resize(800, 600);

    addLog("🌾 농업용 SCADA 시스템이 시작되었습니다!");
}

MainWindow::~MainWindow()
{
    if (db.isOpen()) {
        db.close();
    }
}

void MainWindow::setupDatabase()
{
    db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName("farm_scada.db");

    if (!db.open()) {
        QMessageBox::critical(this, "DB 오류", "데이터베이스를 열 수 없습니다!");
        return;
    }

    // 센서 데이터 테이블 생성
    QSqlQuery query;
    query.exec("CREATE TABLE IF NOT EXISTS sensor_data ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "timestamp TEXT, "
               "sensor_type TEXT, "
               "value REAL)");

    // 제어 로그 테이블 생성
    query.exec("CREATE TABLE IF NOT EXISTS control_logs ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "timestamp TEXT, "
               "equipment TEXT, "
               "action TEXT)");

    qDebug() << "✅ 데이터베이스 초기화 완료";
}

void MainWindow::setupUI()
{
    centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    mainLayout = new QGridLayout(centralWidget);

    // 센서 그룹
    sensorGroup = new QGroupBox("📊 실시간 센서 데이터", this);
    QGridLayout *sensorLayout = new QGridLayout(sensorGroup);

    // 온도
    sensorLayout->addWidget(new QLabel("🌡️ 온도 (°C):"), 0, 0);
    tempLCD = new QLCDNumber(5);
    tempLCD->setStyleSheet("QLCDNumber { background-color: #003300; color: #00ff00; }");
    tempLCD->display(temperature);
    sensorLayout->addWidget(tempLCD, 0, 1);

    // 습도
    sensorLayout->addWidget(new QLabel("💧 습도 (%):"), 0, 2);
    humidityLCD = new QLCDNumber(5);
    humidityLCD->setStyleSheet("QLCDNumber { background-color: #000033; color: #0099ff; }");
    humidityLCD->display(humidity);
    sensorLayout->addWidget(humidityLCD, 0, 3);

    // 토양수분
    sensorLayout->addWidget(new QLabel("🌱 토양수분 (%):"), 1, 0);
    soilLCD = new QLCDNumber(5);
    soilLCD->setStyleSheet("QLCDNumber { background-color: #330000; color: #ff9900; }");
    soilLCD->display(soilMoisture);
    sensorLayout->addWidget(soilLCD, 1, 1);

    // pH
    sensorLayout->addWidget(new QLabel("⚗️ pH:"), 1, 2);
    phLCD = new QLCDNumber(4);
    phLCD->setStyleSheet("QLCDNumber { background-color: #330033; color: #ff00ff; }");
    phLCD->display(ph);
    sensorLayout->addWidget(phLCD, 1, 3);

    // 제어 그룹
    controlGroup = new QGroupBox("🎛️ 장비 제어", this);
    QVBoxLayout *controlLayout = new QVBoxLayout(controlGroup);

    // 급수펌프
    pumpBtn = new QPushButton("💧 급수펌프: OFF", this);
    pumpBtn->setCheckable(true);
    pumpBtn->setStyleSheet("QPushButton { font-size: 14px; padding: 10px; }"
                           "QPushButton:checked { background-color: #4CAF50; color: white; }");
    connect(pumpBtn, &QPushButton::clicked, this, &MainWindow::onPumpClicked);
    controlLayout->addWidget(pumpBtn);

    // 환기팬
    fanBtn = new QPushButton("🌪️ 환기팬: OFF", this);
    fanBtn->setCheckable(true);
    fanBtn->setStyleSheet("QPushButton { font-size: 14px; padding: 10px; }"
                          "QPushButton:checked { background-color: #2196F3; color: white; }");
    connect(fanBtn, &QPushButton::clicked, this, &MainWindow::onFanClicked);
    controlLayout->addWidget(fanBtn);

    // 히터
    heaterBtn = new QPushButton("🔥 히터: OFF", this);
    heaterBtn->setCheckable(true);
    heaterBtn->setStyleSheet("QPushButton { font-size: 14px; padding: 10px; }"
                             "QPushButton:checked { background-color: #FF5722; color: white; }");
    connect(heaterBtn, &QPushButton::clicked, this, &MainWindow::onHeaterClicked);
    controlLayout->addWidget(heaterBtn);

    // 자동제어
    autoBtn = new QPushButton("🤖 자동제어: ON", this);
    autoBtn->setCheckable(true);
    autoBtn->setChecked(true);
    autoBtn->setStyleSheet("QPushButton { font-size: 14px; padding: 10px; }"
                           "QPushButton:checked { background-color: #9C27B0; color: white; }");
    connect(autoBtn, &QPushButton::clicked, [this]() {
        autoMode = autoBtn->isChecked();
        autoBtn->setText(autoMode ? "🤖 자동제어: ON" : "🤖 자동제어: OFF");
        addLog(autoMode ? "🤖 자동제어 활성화" : "✋ 자동제어 비활성화");
    });
    controlLayout->addWidget(autoBtn);

    // 로그
    logEdit = new QTextEdit(this);
    logEdit->setMaximumHeight(200);
    logEdit->setReadOnly(true);
    logEdit->setStyleSheet("QTextEdit { font-family: 'Courier New'; font-size: 12px; }");

    // 레이아웃 배치
    mainLayout->addWidget(sensorGroup, 0, 0, 1, 2);
    mainLayout->addWidget(controlGroup, 1, 0);
    mainLayout->addWidget(new QGroupBox("📝 시스템 로그"), 1, 1);
    mainLayout->addWidget(logEdit, 1, 1);

    statusBar()->showMessage("시스템 준비 완료");
}

void MainWindow::updateSensorData()
{
    QRandomGenerator *rng = QRandomGenerator::global();

    // 온도 (18-30도)
    temperature += (rng->generateDouble() - 0.5) * 2.0;
    temperature = qBound(18.0, temperature, 30.0);
    tempLCD->display(temperature);

    // 습도 (40-85%)
    humidity += (rng->generateDouble() - 0.5) * 5.0;
    humidity = qBound(40.0, humidity, 85.0);
    humidityLCD->display(humidity);

    // 토양수분 (30-80%)
    soilMoisture += (rng->generateDouble() - 0.5) * 3.0;
    soilMoisture = qBound(30.0, soilMoisture, 80.0);
    soilLCD->display(soilMoisture);

    // pH (5.5-7.5)
    ph += (rng->generateDouble() - 0.5) * 0.2;
    ph = qBound(5.5, ph, 7.5);
    phLCD->display(ph);

    // 데이터베이스에 저장
    saveToDatabase("temperature", QString::number(temperature));
    saveToDatabase("humidity", QString::number(humidity));
    saveToDatabase("soil_moisture", QString::number(soilMoisture));
    saveToDatabase("ph", QString::number(ph));

    QString status = QString("🌡️ %1°C | 💧 %2% | 🌱 %3% | ⚗️ %4")
                         .arg(temperature, 0, 'f', 1)
                         .arg(humidity, 0, 'f', 1)
                         .arg(soilMoisture, 0, 'f', 1)
                         .arg(ph, 0, 'f', 2);
    statusBar()->showMessage(status);
}

void MainWindow::autoControl()
{
    if (!autoMode) return;

    bool changed = false;

    // 온도 제어
    if (temperature < 20.0 && !heaterStatus) {
        heaterStatus = true;
        heaterBtn->setChecked(true);
        heaterBtn->setText("🔥 히터: ON");
        addLog(QString("🔥 온도 낮음 (%1°C) - 히터 ON").arg(temperature, 0, 'f', 1));
        changed = true;
    } else if (temperature > 26.0 && heaterStatus) {
        heaterStatus = false;
        heaterBtn->setChecked(false);
        heaterBtn->setText("🔥 히터: OFF");
        addLog(QString("🔥 온도 높음 (%1°C) - 히터 OFF").arg(temperature, 0, 'f', 1));
        changed = true;
    }

    // 토양수분 제어
    if (soilMoisture < 45.0 && !pumpStatus) {
        pumpStatus = true;
        pumpBtn->setChecked(true);
        pumpBtn->setText("💧 급수펌프: ON");
        addLog(QString("💧 토양 건조 (%1%) - 급수펌프 ON").arg(soilMoisture, 0, 'f', 1));
        changed = true;
    } else if (soilMoisture > 70.0 && pumpStatus) {
        pumpStatus = false;
        pumpBtn->setChecked(false);
        pumpBtn->setText("💧 급수펌프: OFF");
        addLog(QString("💧 토양 충분 (%1%) - 급수펌프 OFF").arg(soilMoisture, 0, 'f', 1));
        changed = true;
    }

    // 환기 제어
    if ((humidity > 75.0 || temperature > 27.0) && !fanStatus) {
        fanStatus = true;
        fanBtn->setChecked(true);
        fanBtn->setText("🌪️ 환기팬: ON");
        addLog(QString("🌪️ 환기 필요 (습도:%1%, 온도:%2°C) - 환기팬 ON")
                   .arg(humidity, 0, 'f', 1).arg(temperature, 0, 'f', 1));
        changed = true;
    } else if (humidity < 65.0 && temperature < 25.0 && fanStatus) {
        fanStatus = false;
        fanBtn->setChecked(false);
        fanBtn->setText("🌪️ 환기팬: OFF");
        addLog("🌪️ 환경 안정 - 환기팬 OFF");
        changed = true;
    }

    // 제어 로그 저장
    if (changed) {
        QString controlStatus = QString("펌프:%1, 팬:%2, 히터:%3")
                                    .arg(pumpStatus ? "ON" : "OFF")
                                    .arg(fanStatus ? "ON" : "OFF")
                                    .arg(heaterStatus ? "ON" : "OFF");
        saveToDatabase("control", controlStatus);
    }
}

void MainWindow::onPumpClicked()
{
    pumpStatus = pumpBtn->isChecked();
    pumpBtn->setText(pumpStatus ? "💧 급수펌프: ON" : "💧 급수펌프: OFF");
    addLog(QString("👤 수동제어 - 급수펌프 %1").arg(pumpStatus ? "ON" : "OFF"));
    saveToDatabase("control", QString("급수펌프 %1").arg(pumpStatus ? "ON" : "OFF"));
}

void MainWindow::onFanClicked()
{
    fanStatus = fanBtn->isChecked();
    fanBtn->setText(fanStatus ? "🌪️ 환기팬: ON" : "🌪️ 환기팬: OFF");
    addLog(QString("👤 수동제어 - 환기팬 %1").arg(fanStatus ? "ON" : "OFF"));
    saveToDatabase("control", QString("환기팬 %1").arg(fanStatus ? "ON" : "OFF"));
}

void MainWindow::onHeaterClicked()
{
    heaterStatus = heaterBtn->isChecked();
    heaterBtn->setText(heaterStatus ? "🔥 히터: ON" : "🔥 히터: OFF");
    addLog(QString("👤 수동제어 - 히터 %1").arg(heaterStatus ? "ON" : "OFF"));
    saveToDatabase("control", QString("히터 %1").arg(heaterStatus ? "ON" : "OFF"));
}

void MainWindow::addLog(const QString &message)
{
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss");
    QString logEntry = QString("[%1] %2").arg(timestamp).arg(message);
    logEdit->append(logEntry);

    // 자동 스크롤
    logEdit->moveCursor(QTextCursor::End);

    qDebug() << logEntry;
}

void MainWindow::saveToDatabase(const QString &type, const QString &data)
{
    QSqlQuery query;

    if (type == "control") {
        query.prepare("INSERT INTO control_logs (timestamp, equipment, action) VALUES (?, ?, ?)");
        query.addBindValue(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
        query.addBindValue("system");
        query.addBindValue(data);
    } else {
        query.prepare("INSERT INTO sensor_data (timestamp, sensor_type, value) VALUES (?, ?, ?)");
        query.addBindValue(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
        query.addBindValue(type);
        query.addBindValue(data.toDouble());
    }

    if (!query.exec()) {
        qWarning() << "DB 저장 실패:" << query.lastError().text();
    }
}
