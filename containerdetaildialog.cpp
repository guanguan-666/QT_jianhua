#include "containerdetaildialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QPushButton>
#include <QProgressBar>
#include <QRandomGenerator>
#include <QDateTime>
#include <QInputDialog>
#include <QMessageBox>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QDir>
#include <QProcess>
#include <QThread>
#include <QApplication>

ContainerDetailDialog::ContainerDetailDialog(QString containerId, QWidget *parent)
    : QDialog(parent)
    , currentId(containerId)
    , timeCounter(0) // 时间从0开始
{
    setupUI(containerId);
    setupStyle();

    this->setWindowFlags(Qt::Dialog | Qt::WindowCloseButtonHint);
    this->setWindowTitle("集装箱详情: " + containerId);
    this->resize(1000, 650);
}

// 【修改点1】核心：接收实时数据并更新界面 + 自适应 Y 轴
void ContainerDetailDialog::updateRealtimeData(QString id, double temp, double pressure, double superheat, int valve, int rssi)
{
    // 如果收到的数据不是本弹窗的ID，直接忽略
    if(id != currentId) return;

    // 1. 更新文字
    if(valTemp) valTemp->setText(QString::number(temp, 'f', 1));
    if(valPress) valPress->setText(QString::number(pressure, 'f', 2));
    if(valSuperheat) valSuperheat->setText(QString::number(superheat, 'f', 1) + " °C");
    if(valValve) valValve->setText(QString::number(valve));
    if(valRssi) valRssi->setText(QString::number(rssi) + " dBm");

    // 2. 更新图表数据
    timeCounter++;
    seriesTemp->append(timeCounter, temp);
    seriesSuperheat->append(timeCounter, superheat);

    // 3. 滚动 X 轴 (始终显示最近 20 个点)
    if (timeCounter > 20) {
        chart->axes(Qt::Horizontal).first()->setRange(timeCounter - 20, timeCounter);
        // 为了性能，移除太久远的数据 (可选)
        if(seriesTemp->count() > 100) seriesTemp->remove(0);
        if(seriesSuperheat->count() > 100) seriesSuperheat->remove(0);
    } else {
        chart->axes(Qt::Horizontal).first()->setRange(0, 20);
    }

    // ========================================================
    // 4. 【新增】自适应 Y 轴算法 (Auto-Scaling)
    // ========================================================

    // --- 温度轴 (左轴) ---
    // 算法：只计算当前可视范围(最近20个点)内的最大最小值
    QList<QPointF> pointsT = seriesTemp->points();
    int startIdx = (pointsT.size() > 21) ? (pointsT.size() - 21) : 0;

    double minT = 1000.0, maxT = -1000.0;

    if (pointsT.isEmpty()) {
        minT = -20; maxT = -10; // 默认范围
    } else {
        // 初始化 min/max
        minT = pointsT[startIdx].y();
        maxT = pointsT[startIdx].y();
        // 遍历可视区域的点
        for(int i = startIdx; i < pointsT.size(); ++i) {
            double val = pointsT[i].y();
            if(val < minT) minT = val;
            if(val > maxT) maxT = val;
        }
    }
    // 设置范围：上下各留 2.0 度的缓冲空间，看着更舒服
    if(axisYTemp) axisYTemp->setRange(minT - 2.0, maxT + 2.0);

    // --- 过热度轴 (右轴) ---
    QList<QPointF> pointsSH = seriesSuperheat->points();
    startIdx = (pointsSH.size() > 21) ? (pointsSH.size() - 21) : 0;

    double minSH = 1000.0, maxSH = -1000.0;

    if (pointsSH.isEmpty()) {
        minSH = 0; maxSH = 15;
    } else {
        minSH = pointsSH[startIdx].y();
        maxSH = pointsSH[startIdx].y();
        for(int i = startIdx; i < pointsSH.size(); ++i) {
            double val = pointsSH[i].y();
            if(val < minSH) minSH = val;
            if(val > maxSH) maxSH = val;
        }
    }
    // 设置范围：下限不小于0，上限加 2.0 缓冲
    double lowerSH = minSH - 2.0;
    if (lowerSH < 0) lowerSH = 0;
    if(axisYSH) axisYSH->setRange(lowerSH, maxSH + 2.0);
}

void ContainerDetailDialog::setupUI(QString id)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(20);

    // --- 1. Top ---
    QHBoxLayout *headerLayout = new QHBoxLayout;
    QLabel *lblIcon = new QLabel("🧊");
    lblIcon->setStyleSheet("font-size: 24px;");

    QLabel *lblTitle = new QLabel("集装箱 ID:" + id);
    lblTitle->setStyleSheet("font-size: 22px; font-weight: bold; color: white;");

    QLabel *lblSub = new QLabel("货物类型: 疫苗/生鲜 | 设定温度: -18.0°C");
    lblSub->setStyleSheet("font-size: 14px; color: #888; margin-left: 10px;");

    headerLayout->addWidget(lblIcon);
    headerLayout->addWidget(lblTitle);
    headerLayout->addWidget(lblSub);
    headerLayout->addStretch();

    // --- 2. Center ---
    QHBoxLayout *centerLayout = new QHBoxLayout;
    centerLayout->setSpacing(20);

    // Left Panel
    QVBoxLayout *leftPanel = new QVBoxLayout;
    leftPanel->setSpacing(15);

    leftPanel->addWidget(createDetailCard("当前回风温度 (Tin)", valTemp, "°C", "#ffffff"));
    leftPanel->addWidget(createDetailCard("蒸发压力 (Pe)", valPress, "MPa", "#40a9ff"));

    // 过热度特殊处理
    QFrame *shCard = new QFrame;
    shCard->setObjectName("DetailCard");
    QVBoxLayout *shLayout = new QVBoxLayout(shCard);
    QLabel *shTitle = new QLabel("过热度 (Superheat)");
    shTitle->setStyleSheet("color: #888;");
    valSuperheat = new QLabel("5.0 °C");
    valSuperheat->setStyleSheet("color: #52c41a; font-size: 28px; font-weight: bold;");
    QProgressBar *bar = new QProgressBar;
    bar->setRange(0, 15);
    bar->setValue(5);
    bar->setFixedHeight(6);
    bar->setTextVisible(false);
    bar->setStyleSheet("QProgressBar::chunk { background-color: #52c41a; border-radius: 3px; } QProgressBar { background-color: #333; border-radius: 3px; border: none; }");
    shLayout->addWidget(shTitle);
    shLayout->addWidget(valSuperheat);
    shLayout->addWidget(bar);
    leftPanel->addWidget(shCard);

    leftPanel->addWidget(createDetailCard("电子膨胀阀 (EEV)", valValve, "%", "#d3adf7"));

    centerLayout->addLayout(leftPanel, 1);

    // Right Chart
    chart = new QChart();
    chart->setBackgroundVisible(false);
    chart->setTitle("温压协同实时监控曲线");
    chart->setTitleBrush(Qt::white);
    chart->legend()->setAlignment(Qt::AlignTop);
    chart->legend()->setLabelColor(Qt::white);

    QValueAxis *axisX = new QValueAxis;
    axisX->setRange(0, 20);
    axisX->setLabelsColor(Qt::gray);
    axisX->setTitleText("Time (s)");

    // 【修改点2】这里不再新建局部变量，而是使用成员变量 axisYTemp
    axisYTemp = new QValueAxis;
    axisYTemp->setRange(-20, -10); // 初始默认范围
    axisYTemp->setLinePenColor(QColor("#40a9ff"));
    axisYTemp->setTitleText("温度 (°C)");
    axisYTemp->setTitleBrush(QColor("#40a9ff"));

    // 【修改点2】同上，使用成员变量 axisYSH
    axisYSH = new QValueAxis;
    axisYSH->setRange(0, 15);
    axisYSH->setLinePenColor(QColor("#52c41a"));
    axisYSH->setTitleText("过热度 (K)");
    axisYSH->setTitleBrush(QColor("#52c41a"));

    chart->addAxis(axisX, Qt::AlignBottom);
    chart->addAxis(axisYTemp, Qt::AlignLeft);
    chart->addAxis(axisYSH, Qt::AlignRight);

    seriesTemp = new QLineSeries();
    seriesTemp->setName("实际温度");
    seriesTemp->setColor(QColor("#40a9ff"));

    seriesSuperheat = new QLineSeries();
    seriesSuperheat->setName("过热度");
    seriesSuperheat->setColor(QColor("#52c41a"));

    for(int i=0; i<5; i++) {
        seriesTemp->append(i, -18.0);
        seriesSuperheat->append(i, 5.0);
    }
    timeCounter = 5;

    chart->addSeries(seriesTemp);
    chart->addSeries(seriesSuperheat);

    seriesTemp->attachAxis(axisX);
    seriesTemp->attachAxis(axisYTemp);
    seriesSuperheat->attachAxis(axisX);
    seriesSuperheat->attachAxis(axisYSH);

    QChartView *chartView = new QChartView(chart);
    chartView->setRenderHint(QPainter::Antialiasing);
    chartView->setObjectName("DetailChart");
    centerLayout->addWidget(chartView, 2);

    // --- 3. Bottom ---
    QHBoxLayout *bottomLayout = new QHBoxLayout;
    bottomLayout->setSpacing(20);

    QFrame *healthFrame = new QFrame;
    healthFrame->setObjectName("DetailCard");
    QGridLayout *gLayout = new QGridLayout(healthFrame);
    gLayout->addWidget(new QLabel("电池电压:"), 0, 0);
    QLabel *vBat = new QLabel("24.2 V"); vBat->setStyleSheet("color: #52c41a;");
    gLayout->addWidget(vBat, 0, 1);

    gLayout->addWidget(new QLabel("RSSI 信号:"), 0, 2);
    valRssi = new QLabel("-96 dBm");
    valRssi->setStyleSheet("color: #faad14;");
    gLayout->addWidget(valRssi, 0, 3);

    gLayout->addWidget(new QLabel("最后通信:"), 1, 0);
    gLayout->addWidget(new QLabel("Just now"), 1, 1);

    gLayout->addWidget(new QLabel("运行模式:"), 1, 2);
    gLayout->addWidget(new QLabel("模糊PID自动"), 1, 3);

    for(int i=0; i<gLayout->count(); i++) {
        QWidget *w = gLayout->itemAt(i)->widget();
        if(QLabel *l = qobject_cast<QLabel*>(w)) {
            if(l->styleSheet().isEmpty()) l->setStyleSheet("color: #aaa;");
        }
    }

    QFrame *cmdFrame = new QFrame;
    cmdFrame->setObjectName("DetailCard");
    QHBoxLayout *cmdLayout = new QHBoxLayout(cmdFrame);

    QPushButton *btnSet = new QPushButton("🌡️ 修改设定点");
    btnSet->setStyleSheet("background-color: #1890ff; color: white; border: none; padding: 10px; border-radius: 4px; font-weight: bold;");
    connect(btnSet, &QPushButton::clicked, this, &ContainerDetailDialog::onBtnSetClicked);

    QPushButton *btnFrost = new QPushButton("❄️ 强制除霜");
    btnFrost->setStyleSheet("background-color: #faad14; color: white; border: none; padding: 10px; border-radius: 4px; font-weight: bold;");
    connect(btnFrost, &QPushButton::clicked, this, &ContainerDetailDialog::onBtnFrostClicked);

    QPushButton *btnStop = new QPushButton("🛑 紧急停机");
    btnStop->setStyleSheet("background-color: #ff4d4f; color: white; border: none; padding: 10px; border-radius: 4px; font-weight: bold;");
    connect(btnStop, &QPushButton::clicked, this, &ContainerDetailDialog::onBtnStopClicked);

    cmdLayout->addWidget(new QLabel("远程指令下发:"));
    cmdLayout->addWidget(btnSet);
    cmdLayout->addWidget(btnFrost);
    cmdLayout->addWidget(btnStop);

    bottomLayout->addWidget(healthFrame, 1);
    bottomLayout->addWidget(cmdFrame, 2);

    mainLayout->addLayout(headerLayout);
    mainLayout->addLayout(centerLayout, 1);
    mainLayout->addLayout(bottomLayout);
}

// 修改后的辅助函数，接收 QLabel 指针引用
QFrame* ContainerDetailDialog::createDetailCard(QString title, QLabel* &valLabel, QString unit, QString colorHex)
{
    QFrame *card = new QFrame;
    card->setObjectName("DetailCard");
    QVBoxLayout *l = new QVBoxLayout(card);

    QLabel *t = new QLabel(title);
    t->setStyleSheet("color: #888;");

    valLabel = new QLabel("--"); // 创建Label并赋值给传入的指针
    valLabel->setStyleSheet(QString("color: %1; font-size: 32px; font-weight: bold;").arg(colorHex));

    QLabel *u = new QLabel(unit);
    u->setStyleSheet("color: #666; alignment: right;");

    l->addWidget(t);
    l->addWidget(valLabel);
    l->addWidget(u, 0, Qt::AlignRight);
    return card;
}

void ContainerDetailDialog::setupStyle()
{
    this->setStyleSheet(R"(
        QDialog { background-color: #1f2a3a; }
        #DetailCard {
            background-color: #263345;
            border-radius: 8px;
            border: 1px solid #333;
        }
        #DetailChart {
            background-color: #263345;
            border-radius: 8px;
        }
    )");
}

// 1. 修改设定点
void ContainerDetailDialog::onBtnSetClicked()
{
    bool ok;
    double d = QInputDialog::getDouble(this, "远程控制",
                                       "请输入新的目标温度 (°C):",
                                       -18.0, -30.0, 10.0, 1, &ok);
    if (ok) {
        sendCommandToDB(1, d);
    }
}

// 2. 强制除霜
void ContainerDetailDialog::onBtnFrostClicked()
{
    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(this, "确认操作", "确定要下发【强制除霜】指令吗？\n这将导致压缩机暂时停机。",
                                  QMessageBox::Yes|QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        sendCommandToDB(2, 1.0);
    }
}

// 3. 紧急停机
void ContainerDetailDialog::onBtnStopClicked()
{
    QMessageBox::StandardButton reply;
    reply = QMessageBox::warning(this, "高危操作", "⚠️ 确定要【紧急停机】吗？\n货物可能会损坏！",
                                  QMessageBox::Yes|QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        sendCommandToDB(3, 1.0);
    }
}

// 4. 核心：通过 SSH 远程注入指令到网关数据库
// 4. 核心：通过 SSH 远程注入指令到网关数据库
void ContainerDetailDialog::sendCommandToDB(int cmdType, double val)
{
    // 解析 NodeID
    int nodeId = currentId.right(3).toInt();

    // 构建 SQL 语句
    QString sql = QString("INSERT INTO command_queue (node_id, cmd_type, param_val, status) VALUES (%1, %2, %3, 0);")
                  .arg(nodeId).arg(cmdType).arg(val);

    // === 稳定性配置 ===
    const int MAX_RETRIES = 3;       // 最多自动重试 3 次
    const int SQL_TIMEOUT = 10000;   // SQLite 内部等待锁 10秒 (足够排队了)
    const int QT_WAIT_TIME = 15000;  // Qt 等待进程结束 15秒 (必须 > SQL_TIMEOUT)

    bool isSuccess = false;
    QString lastError;

    // 设置鼠标为沙漏状，提示用户正在处理
    QApplication::setOverrideCursor(Qt::WaitCursor);

    // === 开始尝试循环 ===
    for (int i = 0; i < MAX_RETRIES; ++i) {
        QProcess process;
        QString program = "plink.exe";
        QStringList arguments;
        // 保持您现在的正确 IP
        arguments << "-batch" << "-pw" << "123456" << "root@192.168.200.128";

        // 告诉 Linux 端的 sqlite3，如果没有锁，耐心等 10秒，别报错！
        QString remoteCmd = QString("sqlite3 -cmd \".timeout %1\" /root/sensor_data.db \"%2\"")
                            .arg(SQL_TIMEOUT).arg(sql);
        arguments << remoteCmd;

        // 启动进程
        process.start(program, arguments);

        // 等待进程结束
        if (process.waitForFinished(QT_WAIT_TIME)) {
            // 检查退出代码 (0 表示成功)
            if (process.exitCode() == 0) {
                isSuccess = true;
                break; // 成功了！跳出循环
            } else {
                // 失败，记录错误
                lastError = process.readAllStandardError();
                qDebug() << "[Retry" << i+1 << "] SSH Failed:" << lastError;
            }
        } else {
            lastError = "Connection Timed Out (SSH无响应)";
            qDebug() << "[Retry" << i+1 << "] Timeout.";
        }

        // 如果不是最后一次尝试，稍微休息一下再试 (200毫秒)
        if (i < MAX_RETRIES - 1) {
            QThread::msleep(200);
        }
    }

    // 恢复鼠标指针
    QApplication::restoreOverrideCursor();

    // === 结果反馈 ===
    if (isSuccess) {
        QMessageBox::information(this, "发送成功", "指令已安全送达网关！\n(已确认写入数据库)");

        // =========================================================
        // 【新增】操作日志记录 (发射信号给主界面)
        // =========================================================
        QString actName;
        if (cmdType == 1) actName = "修改设定";
        else if (cmdType == 2) actName = "强制除霜";
        else if (cmdType == 3) actName = "紧急停机";
        else actName = "未知指令";

        // 发送信号：告诉主界面记录一条“执行成功”的日志
        emit logOperation(currentId, actName, "执行成功");

    } else {
        // 只有 3 次全部失败才会弹窗报错
        QMessageBox::critical(this, "发送失败",
                              QString("系统已自动重试 %1 次，但仍无法连接网关。\n"
                                      "可能原因：网关断电、网络中断或数据库被长期锁定。\n\n"
                                      "最后一次错误信息：\n%2")
                              .arg(MAX_RETRIES).arg(lastError));
    }
}
