#include "containercard.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGraphicsDropShadowEffect>
#include <QMenu>            // 右键菜单
#include <QMessageBox>      // 弹窗
#include <QApplication>     // 处理事件

ContainerCard::ContainerCard(QString id, QWidget *parent)
    : QFrame(parent), m_id(id)
{
    // 1. 基础设置
    this->setObjectName("ContainerCard");
    this->setFixedSize(320, 200);
    this->setCursor(Qt::PointingHandCursor);

    // 2. 布局初始化
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(15, 15, 15, 15);
    mainLayout->setSpacing(5);

    // --- Top 部分 ---
    QHBoxLayout *topLayout = new QHBoxLayout();

    // ID
    lblTitle = new QLabel(id);
    lblTitle->setStyleSheet("color: #888; font-weight: bold; font-size: 16px;");

    // =========================================================
    // 【核心新增】设置按钮 (用于单独修改该箱子的模式)
    // =========================================================
    btnSettings = new QPushButton("⚙️");
    btnSettings->setFixedSize(28, 28);
    btnSettings->setCursor(Qt::PointingHandCursor);
    btnSettings->setToolTip("配置集装箱模式与阈值");
    btnSettings->setStyleSheet("QPushButton { border: none; background: transparent; font-size: 14px; color: #999; }"
                               "QPushButton:hover { color: #1890ff; background: #e6f7ff; border-radius: 4px; }");

    // 解析数字 ID 并连接信号 (假设格式为 CNTR-xxx001 -> 1)
    int nodeId = id.right(3).toInt();
    connect(btnSettings, &QPushButton::clicked, [this, nodeId](){
        emit settingsClicked(nodeId); // 发射信号给 MainWindow
    });
    // =========================================================

    // 信号状态
    lblStatus = new QLabel("Wait...");
    lblStatus->setStyleSheet("color: #666; font-size: 12px;");
    lblStatus->setAlignment(Qt::AlignRight);

    topLayout->addWidget(lblTitle);
    topLayout->addWidget(btnSettings); // 将按钮加在标题旁边
    topLayout->addStretch();
    topLayout->addWidget(lblStatus);

    // --- Middle 部分 (保持不变) ---
    QHBoxLayout *midLayout = new QHBoxLayout();

    // 左侧：温度
    QVBoxLayout *tempLayout = new QVBoxLayout();
    QLabel *tTitle = new QLabel("回风温度");
    tTitle->setStyleSheet("color: #aaa;");

    lblTemp = new QLabel("--.- °C");
    lblTemp->setObjectName("ValLabel");
    lblTemp->setStyleSheet("font-size: 32px; font-weight: bold; color: #40a9ff;");

    tempLayout->addWidget(tTitle);
    tempLayout->addWidget(lblTemp);

    // 右侧：过热度
    QVBoxLayout *heatLayout = new QVBoxLayout();
    QLabel *hTitle = new QLabel("过热度");
    hTitle->setStyleSheet("color: #aaa;");
    hTitle->setAlignment(Qt::AlignRight);

    lblSH = new QLabel("--.- K");
    lblSH->setStyleSheet("font-size: 18px; color: #52c41a; font-weight: bold;");
    lblSH->setAlignment(Qt::AlignRight);

    heatLayout->addWidget(hTitle);
    heatLayout->addWidget(lblSH);

    midLayout->addLayout(tempLayout);
    midLayout->addStretch();
    midLayout->addLayout(heatLayout);

    // --- Bottom 部分 (保持不变) ---
    QHBoxLayout *botLayout = new QHBoxLayout();
    QLabel *lblPidStatic = new QLabel("❄️ PID: 自动运行");
    lblPidStatic->setStyleSheet("color: #666; font-size: 12px;");

    botLayout->addWidget(lblPidStatic);
    botLayout->addStretch();

    // 添加到主布局
    mainLayout->addLayout(topLayout);
    mainLayout->addSpacing(10);
    mainLayout->addLayout(midLayout);
    mainLayout->addStretch();
    mainLayout->addWidget(new QLabel("_______________________________________"));
    mainLayout->addLayout(botLayout);

    // 3. 开启右键菜单策略 (点击整个卡片触发详情，点击齿轮触发设置，互不冲突)
    this->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(this, &ContainerCard::customContextMenuRequested, this, [this](const QPoint &pos){
        QMenu menu;
        menu.setStyleSheet("QMenu { background-color: #263345; color: white; border: 1px solid #555; }"
                           "QMenu::item { padding: 5px 20px; }"
                           "QMenu::item:selected { background-color: #1890ff; }");

        QAction *actDetail = menu.addAction("🔍 查看详情");
        menu.addSeparator();
        QAction *actFrost = menu.addAction("❄️ 快速除霜");
        QAction *actStop = menu.addAction("🛑 紧急停机");

        QAction *selectedItem = menu.exec(this->mapToGlobal(pos));

        if (selectedItem == actDetail) {
            emit clicked(m_id);
        } else if (selectedItem == actFrost) {
            QMessageBox::information(this, "快捷指令", m_id + "\n指令 [强制除霜] 已发送队列！");
        } else if (selectedItem == actStop) {
             QMessageBox::warning(this, "快捷指令", m_id + "\n指令 [紧急停机] 已发送队列！");
        }
    });
}
void ContainerCard::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        emit clicked(m_id); // 使用 m_id
    }
    QFrame::mousePressEvent(event);
}

// 【updateData 函数保持您提供的逻辑，仅确保变量名匹配】
// containercard.cpp

// 【修改参数名】第5个参数改为 isNormal (表示是否正常)
void ContainerCard::updateData(double temp, double sh, int rssi, bool isOnline, bool isNormal)
{
    // 1. 更新数值显示
    if(lblTemp) lblTemp->setText(QString::number(temp, 'f', 1) + "°C");
    if(lblSH)   lblSH->setText(QString::number(sh, 'f', 1) + " K");

    // 2. RSSI 信号显示 (保持原有逻辑)
    if(lblStatus) {
        QString icon = "📶";
        QString statusColor = "#bfbfbf";

        if (!isOnline) {
            icon = "❌";
            statusColor = "#ff4d4f";
            lblStatus->setText(QString("%1 离线").arg(icon));
        } else {
            if(rssi > -90) {
                icon = "📶";
                statusColor = "#52c41a";
            } else if(rssi > -110) {
                icon = "📶";
                statusColor = "#faad14";
            } else {
                icon = "⚠️";
                statusColor = "#ff4d4f";
            }
            lblStatus->setText(QString("%1 %2 dBm").arg(icon).arg(rssi));
        }
        lblStatus->setStyleSheet(QString("color: %1; font-weight: bold; font-size: 12px;").arg(statusColor));
    }

    // 3. 样式逻辑
    QString baseStyle = R"(
        #ContainerCard {
            border-radius: 8px;
            border: 2px solid @BORDER@;
            background-color: @BG@;
        }
        QLabel { background: transparent; border: none; }
        QLabel { color: @TEXT_SUB@; }
        #ValLabel {
            font-size: 34px;
            font-weight: 900;
            color: @TEXT_MAIN@;
        }
    )";

    QString cBorder, cBg, cTextMain, cTextSub;

    // A. 掉线/故障
    if (!isOnline) {
        cBorder   = "#555555";
        cBg       = "#2b2b2b";
        cTextMain = "#999999";
        cTextSub  = "#666666";
    }
    // =========================================================
    // B. 【核心修改】报警状态
    // 不再判断 (temp > -15.0)，而是直接使用传入的 !isNormal
    // 这样就支持了冷藏模式 (>8度报警) 和自定义模式
    // =========================================================
    else if (!isNormal) {
        cBorder   = "#ff4d4f"; // 红色边框
        cBg       = "qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #4a0f0f, stop:1 #260505)"; // 红黑渐变
        cTextMain = "#ff7875";
        cTextSub  = "#ffccc7";
    }
    // C. 正常运行 (蓝色风格)
    else {
        cBorder   = "#1890ff";
        cBg       = "#1f2a3a";
        cTextMain = "#ffffff";
        cTextSub  = "#a6c8ff";
    }

    // 执行替换
    QString finalStyle = baseStyle;
    finalStyle.replace("@BORDER@", cBorder);
    finalStyle.replace("@BG@", cBg);
    finalStyle.replace("@TEXT_MAIN@", cTextMain);
    finalStyle.replace("@TEXT_SUB@", cTextSub);

    this->setStyleSheet(finalStyle);
}
