#include "mainwindow.h"
#include <QRandomGenerator>
#include <QDateTime>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGraphicsView>
#include <QGraphicsItem>
#include <QDebug>
#include <QPieSeries>
#include <QPieSlice>
#include <QSplineSeries>
#include <QCategoryAxis>
#include <QFileInfo>
#include <QDir>
#include <QProcess>
#include <QDir>
#include <QFileInfo>
#include <QDialog>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QMessageBox>
#include <QRandomGenerator>


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
        , mainStack(nullptr)
        , navGroup(nullptr)
        , btnTheme(nullptr)
        , gridContainer(nullptr)
        , lblAvgTemp(nullptr)
        , chartHistoryMain(nullptr)
        , chartPie(nullptr)
        , tableEvents(nullptr)
        , timer(nullptr)
        , isDarkMode(true)
{
    // 初始化 UI
    setupUI();

    // 初始化样式
    setupStyle();

    // =========================================================
    // 1. 数据定时器 (负责读取数据库、更新节点位置)
    // =========================================================
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &MainWindow::updateSimulation);

    // 【核心修改】改为 3000 (即 3秒刷新一次节点数据)
    // 您可以根据需要改为 5000 (5秒) 或其他数值
    timer->start(3000);

    // =========================================================
    // 2. 动画定时器 (负责雷达扫描动画)
    // =========================================================
    QTimer *timerAnim = new QTimer(this);
    connect(timerAnim, &QTimer::timeout, this, [this](){
        // 只有当前页面是拓扑图时才刷新动画
        if (mainStack->currentIndex() == 2) {
            updateTopology();
        }
    });
    // 保持 50ms (极速扫描)，不受数据频率影响
    timerAnim->start(50);

    // 立即执行一次数据刷新，避免启动时空白等待
    QTimer::singleShot(100, this, &MainWindow::updateSimulation);
}



MainWindow::~MainWindow()
{
}

// =========================================================
// 1. 主界面初始化 (setupUI)
// =========================================================
void MainWindow::setupUI()
{
    this->resize(1400, 900);
    this->setWindowTitle("冷链监控中心 (Cold Chain Monitor Center) v3.0 - Pro Analytics");

    QWidget *centralWidget = new QWidget;
    setCentralWidget(centralWidget);
    QHBoxLayout *mainLayout = new QHBoxLayout(centralWidget);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(0,0,0,0);

    // --- Sidebar (侧边栏) ---
    QWidget *sidebar = new QWidget;
    sidebar->setObjectName("Sidebar");
    sidebar->setFixedWidth(240);
    QVBoxLayout *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(0, 30, 0, 20);
    sideLayout->setSpacing(10);

    QLabel *logo = new QLabel("🚢 冷链监控中心");
    logo->setObjectName("AppLogo");
    logo->setAlignment(Qt::AlignCenter);
    sideLayout->addWidget(logo);
    sideLayout->addSpacing(20);

    navGroup = new QButtonGroup(this);
    connect(navGroup, QOverload<int>::of(&QButtonGroup::buttonClicked), this, &MainWindow::onNavButtonClicked);

    QStringList menus = {"⊞ 全船概览", "📈 历史数据分析", "🕸️ LoRa网关拓扑", "⚠️ 告警日志"};
    for(int i=0; i<menus.size(); ++i) {
        QPushButton *btn = new QPushButton(menus[i]);
        btn->setObjectName("SideBtn");
        btn->setCheckable(true);
        btn->setCursor(Qt::PointingHandCursor);
        navGroup->addButton(btn, i);
        sideLayout->addWidget(btn);
        if(i==0) btn->setChecked(true);
    }
    sideLayout->addStretch();

    btnTheme = new QPushButton("🌙 夜间模式");
    btnTheme->setObjectName("ThemeBtn");
    connect(btnTheme, &QPushButton::clicked, this, &MainWindow::toggleTheme);
    sideLayout->addWidget(btnTheme);

    QLabel *user = new QLabel("👤 值班员: ADMIN\n🟢 状态: 在线");
    user->setObjectName("UserInfo");
    sideLayout->addWidget(user);

    mainLayout->addWidget(sidebar);

    // --- Main Content (多页面堆栈) ---
    mainStack = new QStackedWidget;

    // 页面 0: 仪表盘
    mainStack->addWidget(createDashboardPage());

    // 页面 1: 历史页
    mainStack->addWidget(createHistoryPage());

    // 页面 2: 拓扑页
    mainStack->addWidget(createTopologyPage());

    // 页面 3: 告警日志页
    mainStack->addWidget(createLogPage());

    mainLayout->addWidget(mainStack);
}

// =========================================================
// 2. 仪表盘页面 (createDashboardPage)
// =========================================================
QWidget* MainWindow::createDashboardPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(30, 30, 30, 30);
    layout->setSpacing(25); // 增加间距

    // --- 顶部状态栏 ---
    QHBoxLayout *topBar = new QHBoxLayout;
    QLabel *title = new QLabel("全船冷藏箱实时监控");
    title->setObjectName("PageTitle");
    topBar->addWidget(title);
    topBar->addStretch();

    QLabel *badge = new QLabel(QString("🟢 系统运行正常"));
    badge->setObjectName("BadgeLabel");
    // 使用强调色构建更高级的状态标签
    badge->setStyleSheet(QString("background-color: rgba(51, 153, 255, 0.1); color: %1; padding: 8px 16px; border-radius: 20px; font-weight: bold; border: 1px solid %1;").arg(isDarkMode ? "#3399ff" : "#0969da"));
    topBar->addWidget(badge);
    layout->addLayout(topBar);

    // --- 统计卡片 ---
    QHBoxLayout *statLayout = new QHBoxLayout;
    statLayout->setSpacing(25); // 增加卡片间距

    // 手动创建第一个卡片 (平均箱温)
    QFrame *cardTemp = new QFrame;
    cardTemp->setObjectName("StatCard");
    cardTemp->setFixedHeight(110);
    QHBoxLayout *l = new QHBoxLayout(cardTemp);
    l->setContentsMargins(25, 20, 25, 20);
    QVBoxLayout *vb = new QVBoxLayout;
    vb->setSpacing(5);

    QLabel *txt = new QLabel("平均箱温");
    txt->setObjectName("CardLabel");

    lblAvgTemp = new QLabel("--.-°C");
    lblAvgTemp->setObjectName("StatValue");

    vb->addWidget(txt);
    vb->addWidget(lblAvgTemp);

    QLabel *icon = new QLabel("🌡️");
    icon->setObjectName("CardIcon"); // 【关键】应用图标样式

    l->addLayout(vb);
    l->addStretch();
    l->addWidget(icon);
    statLayout->addWidget(cardTemp);

    // 其他卡片 (它们会调用修改后的辅助函数，自动应用新样式)
    statLayout->addWidget(createTopStatCard("平均过热度", "5.0 K", "∿"));
    statLayout->addWidget(createTopStatCard("运行能耗", "482 kW", "⚡"));
    statLayout->addWidget(createTopStatCard("网关负载", "78%", "📶"));

    layout->addLayout(statLayout);

    // --- 核心：滚动网格区域 ---
    QScrollArea *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setObjectName("ContentScroll");
    scroll->setFrameShape(QFrame::NoFrame);

    QWidget *gridWidget = new QWidget;
    gridWidget->setAttribute(Qt::WA_StyledBackground);
    gridWidget->setObjectName("GridWidget");

    gridContainer = new QGridLayout(gridWidget);
    gridContainer->setSpacing(20); // 增加卡片间距
    gridContainer->setContentsMargins(10, 10, 10, 30);
    for(int i=0; i<4; i++) gridContainer->setColumnStretch(i, 1);

    scroll->setWidget(gridWidget);
    layout->addWidget(scroll);

    return page;
}

// =========================================================
// 4. 辅助函数：创建顶部统计卡片
// =========================================================
QWidget* MainWindow::createTopStatCard(QString title, QString value, QString icon) {
    QFrame *card = new QFrame;
    card->setObjectName("StatCard");
    card->setFixedHeight(110); // 稍微增高一点

    QHBoxLayout *l = new QHBoxLayout(card);
    l->setContentsMargins(25, 20, 25, 20); // 增加内边距

    QVBoxLayout *vl = new QVBoxLayout;
    vl->setSpacing(5);

    QLabel *t = new QLabel(title);
    t->setObjectName("CardLabel");

    QLabel *v = new QLabel(value);
    v->setObjectName("StatValue");

    if(title.contains("箱温") || title.contains("Temp")) {
        lblAvgTemp = v;
    }

    vl->addWidget(t);
    vl->addWidget(v);

    QLabel *ico = new QLabel(icon);
    // 【关键修改】设置专门的 objectName，样式表会把它变成醒目的蓝色
    ico->setObjectName("CardIcon");
    // 移除硬编码的样式
    // ico->setStyleSheet("font-size: 36px;");

    l->addLayout(vl);
    l->addStretch();
    l->addWidget(ico);

    return card;
}

// ========================================================
// 页面 2: 历史数据分析
// ========================================================
// mainwindow.cpp

QWidget* MainWindow::createHistoryPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *mainLayout = new QVBoxLayout(page);
    mainLayout->setContentsMargins(30, 30, 30, 30);
    mainLayout->setSpacing(20);

    // =========================================================
    // 1. 顶部综合控制栏 (改为两行布局，容纳更多控件)
    // =========================================================
    QVBoxLayout *topControlLayout = new QVBoxLayout;
    topControlLayout->setSpacing(10);

    // --- 第一行：标题与核心操作 ---
    QHBoxLayout *row1 = new QHBoxLayout;
    QLabel *title = new QLabel("📈 历史趋势与效能分析");
    title->setObjectName("PageTitle");
    title->setStyleSheet("font-size: 18px; font-weight: bold; color: #333;");

    // 节点选择
    m_comboHistory = new QComboBox;
    m_comboHistory->setFixedSize(160, 36);
    m_comboHistory->addItem("请选择节点...");
    if (!m_nodeData.isEmpty()) {
        for(auto node : m_nodeData) {
            if (m_comboHistory->findText(node.id) == -1) m_comboHistory->addItem(node.id);
        }
    }

    QPushButton *btnRefresh = new QPushButton("🔄 刷新数据");
    btnRefresh->setFixedSize(110, 36);
    btnRefresh->setCursor(Qt::PointingHandCursor);
    btnRefresh->setStyleSheet("QPushButton { background-color: #1890ff; color: white; border-radius: 4px; font-weight: bold; } QPushButton:hover { background-color: #40a9ff; }");

    row1->addWidget(title);
    row1->addStretch();
    row1->addWidget(new QLabel("📡 选择节点:"));
    row1->addWidget(m_comboHistory);
    row1->addSpacing(10);
    row1->addWidget(btnRefresh);

    // --- 第二行：阈值标准与时间筛选 (新增区域) ---
    QHBoxLayout *row2 = new QHBoxLayout;
    row2->setContentsMargins(0, 5, 0, 5);

    // 时间范围
    QComboBox *comboTime = new QComboBox;
    comboTime->addItems({"⏱️ 最近 1 小时", "📅 最近 24 小时", "🗓️ 最近 7 天"});
    comboTime->setFixedSize(180, 32);

    // --- 【新增】阈值标准控制控件 ---
    QLabel *lblStd = new QLabel("🛡️ 效能标准:");
    lblStd->setStyleSheet("font-weight: bold; color: #555;");

    m_comboStandard = new QComboBox;
    m_comboStandard->addItems({"🥶 冷冻模式 (GB <-15℃)", "🍎 冷藏模式 (GSP 2~8℃)", "🔧 自定义阈值"});
    m_comboStandard->setFixedSize(200, 32);

    // 下限微调框
    m_spinTempLow = new QDoubleSpinBox;
    m_spinTempLow->setRange(-100, 100);
    m_spinTempLow->setDecimals(1);
    m_spinTempLow->setSuffix(" ℃");
    m_spinTempLow->setPrefix("📉 下限 ");
    m_spinTempLow->setFixedSize(110, 32);
    m_spinTempLow->setAlignment(Qt::AlignCenter);

    // 上限微调框
    m_spinTempHigh = new QDoubleSpinBox;
    m_spinTempHigh->setRange(-100, 100);
    m_spinTempHigh->setDecimals(1);
    m_spinTempHigh->setSuffix(" ℃");
    m_spinTempHigh->setPrefix("📈 上限 ");
    m_spinTempHigh->setFixedSize(110, 32);
    m_spinTempHigh->setAlignment(Qt::AlignCenter);

    // 美化微调框样式
    QString spinStyle = "QDoubleSpinBox { border: 1px solid #ccc; border-radius: 4px; background: #fff; } QDoubleSpinBox:disabled { background: #f5f5f5; color: #999; }";
    m_spinTempLow->setStyleSheet(spinStyle);
    m_spinTempHigh->setStyleSheet(spinStyle);

    // 布局第二行
    row2->addStretch(); // 靠右对齐
    row2->addWidget(new QLabel("⏳ 时间跨度:"));
    row2->addWidget(comboTime);
    row2->addSpacing(20);
    // 竖线分隔符
    QFrame *vLine = new QFrame; vLine->setFrameShape(QFrame::VLine); vLine->setFixedSize(1, 20); vLine->setStyleSheet("background: #ccc;");
    row2->addWidget(vLine);
    row2->addSpacing(20);
    row2->addWidget(lblStd);
    row2->addWidget(m_comboStandard);
    row2->addWidget(m_spinTempLow);
    row2->addWidget(m_spinTempHigh);

    topControlLayout->addLayout(row1);
    topControlLayout->addLayout(row2);
    mainLayout->addLayout(topControlLayout);

    // =========================================================
    // 2. 内容区域 (左右分栏) - 保持不变
    // =========================================================
    QHBoxLayout *contentLayout = new QHBoxLayout;
    contentLayout->setSpacing(20);

    // === 左侧：专业折线图 ===
    m_historyChart = new QChart();
    m_historyChart->setBackgroundVisible(false);
    m_historyChart->setTitle("温度波动与阀门响应曲线");
    m_historyChart->legend()->setAlignment(Qt::AlignBottom);

    m_seriesTemp = new QSplineSeries();
    m_seriesTemp->setName("回风温度 (°C)");
    QPen penTemp(QColor("#1890ff")); penTemp.setWidth(3);
    m_seriesTemp->setPen(penTemp);
    m_seriesTemp->setPointsVisible(true);
    m_seriesTemp->setPointLabelsVisible(false);

    m_seriesValve = new QSplineSeries();
    m_seriesValve->setName("电子膨胀阀开度 (%)");
    QPen penValve(QColor("#faad14")); penValve.setWidth(2); penValve.setStyle(Qt::DotLine);
    m_seriesValve->setPen(penValve);

    m_historyChart->addSeries(m_seriesTemp);
    m_historyChart->addSeries(m_seriesValve);

    m_axisTime = new QDateTimeAxis;
    m_axisTime->setFormat("HH:mm"); // 简化时间格式
    m_axisTime->setTitleText("采集时间");
    m_axisTime->setTickCount(8);

    m_axisTemp = new QValueAxis;
    m_axisTemp->setRange(-25, 0);
    m_axisTemp->setTitleText("温度 (°C)");

    QValueAxis *axisValve = new QValueAxis;
    axisValve->setRange(0, 100);
    axisValve->setTitleText("阀门 (%)");
    axisValve->setGridLineVisible(false);

    m_historyChart->addAxis(m_axisTime, Qt::AlignBottom);
    m_historyChart->addAxis(m_axisTemp, Qt::AlignLeft);
    m_historyChart->addAxis(axisValve, Qt::AlignRight);

    m_seriesTemp->attachAxis(m_axisTime);
    m_seriesTemp->attachAxis(m_axisTemp);
    m_seriesValve->attachAxis(m_axisTime);
    m_seriesValve->attachAxis(axisValve);

    chartHistoryMain = new QChartView(m_historyChart);
    chartHistoryMain->setRenderHint(QPainter::Antialiasing);
    chartHistoryMain->setObjectName("ChartBox");

    contentLayout->addWidget(chartHistoryMain, 7);

    // === 右侧：统计面板 ===
    QVBoxLayout *rightPanel = new QVBoxLayout;
    rightPanel->setSpacing(20);

    // 图表类型切换栏
    QHBoxLayout *chartSwitchLayout = new QHBoxLayout;
    QLabel *lblChartTitle = new QLabel("数据分布视图");
    lblChartTitle->setStyleSheet("font-weight: bold; font-size: 14px;");

    m_comboChartType = new QComboBox;
    m_comboChartType->addItems({"🍰 效能占比分析", "📊 温度直方图"});
    m_comboChartType->setFixedSize(160, 36);

    chartSwitchLayout->addWidget(lblChartTitle);
    chartSwitchLayout->addStretch();
    chartSwitchLayout->addWidget(m_comboChartType);
    rightPanel->addLayout(chartSwitchLayout);

    // 初始化饼图/柱状图
    m_chartObjPie = new QChart();
    m_chartObjPie->setBackgroundVisible(false);
    m_chartObjPie->legend()->setVisible(true);
    m_chartObjPie->legend()->setAlignment(Qt::AlignRight);
    m_chartObjPie->setMargins(QMargins(0,0,0,0));

    m_seriesPie = new QPieSeries();
    m_seriesPie->setHoleSize(0.45);
    m_chartObjPie->addSeries(m_seriesPie);

    m_chartObjBar = new QChart();
    m_chartObjBar->setBackgroundVisible(false);
    m_chartObjBar->legend()->setVisible(false);
    m_chartObjBar->setMargins(QMargins(0,0,0,0));

    m_seriesBar = new QBarSeries();
    m_barSet = new QBarSet("数量");
    m_barSet->setColor(QColor("#1890ff"));
    m_seriesBar->append(m_barSet);
    m_chartObjBar->addSeries(m_seriesBar);

    m_axisBarX = new QBarCategoryAxis();
    m_axisBarX->append({"区间1", "区间2", "区间3", "区间4"}); // 占位，后面update会改
    m_chartObjBar->addAxis(m_axisBarX, Qt::AlignBottom);
    m_seriesBar->attachAxis(m_axisBarX);

    m_axisBarY = new QValueAxis();
    m_chartObjBar->addAxis(m_axisBarY, Qt::AlignLeft);
    m_seriesBar->attachAxis(m_axisBarY);

    this->chartPie = new QChartView(m_chartObjPie);
    this->chartPie->setRenderHint(QPainter::Antialiasing);
    this->chartPie->setObjectName("ChartBox");
    rightPanel->addWidget(this->chartPie, 4);

    // 核心指标卡片
    QFrame *statsBox = new QFrame;
    statsBox->setObjectName("ChartBox");
    QVBoxLayout *vStats = new QVBoxLayout(statsBox);

    auto createStatRow = [](QString title, QString color) -> std::pair<QWidget*, QLabel*> {
        QWidget *w = new QWidget;
        QHBoxLayout *h = new QHBoxLayout(w);
        h->setContentsMargins(0,5,0,5);
        QLabel *lblT = new QLabel(title);
        QLabel *lblV = new QLabel("--");
        lblV->setStyleSheet(QString("font-size: 18px; font-weight: bold; color: %1;").arg(color));
        lblV->setAlignment(Qt::AlignRight);
        h->addWidget(lblT);
        h->addStretch();
        h->addWidget(lblV);
        return {w, lblV};
    };

    auto rowMax = createStatRow("🔥 最高温度", "#ff4d4f");
    auto rowMin = createStatRow("❄️ 最低温度", "#1890ff");
    auto rowAvg = createStatRow("📊 平均温度", "#52c41a");

    m_lblStatMax = rowMax.second;
    m_lblStatMin = rowMin.second;
    m_lblStatAvg = rowAvg.second;

    vStats->addWidget(new QLabel("核心指标统计"));
    vStats->addWidget(rowMax.first);
    vStats->addWidget(rowMin.first);
    vStats->addWidget(rowAvg.first);
    vStats->addStretch();

    rightPanel->addWidget(statsBox, 3);
    contentLayout->addLayout(rightPanel, 3);
    mainLayout->addLayout(contentLayout);

    // =========================================================
    // 3. 信号连接 (包含新增的阈值联动逻辑)
    // =========================================================

    // 定义通用刷新 Lambda
    auto doRefresh = [this, comboTime]() {
        QString text = m_comboHistory->currentText();
        if(text.contains("CNTR")) {
            int nodeId = text.right(3).toInt();
            int timeIdx = comboTime->currentIndex();
            updateHistoryData(nodeId, timeIdx);
        }
    };

    // 【新增】标准切换逻辑：切换标准时自动修改阈值并刷新
    connect(m_comboStandard, QOverload<int>::of(&QComboBox::currentIndexChanged), [this, doRefresh](int index){
        if (index == 0) {
            // 冷冻模式: 标准 -18，报警线 -15
            m_spinTempHigh->setValue(-15.0);
            m_spinTempLow->setValue(-50.0); // 足够低
            m_spinTempHigh->setEnabled(false);
            m_spinTempLow->setEnabled(false);
        } else if (index == 1) {
            // 冷藏模式: 2~8度
            m_spinTempHigh->setValue(8.0);
            m_spinTempLow->setValue(2.0);
            m_spinTempHigh->setEnabled(false);
            m_spinTempLow->setEnabled(false);
        } else {
            // 自定义模式: 解锁输入
            m_spinTempHigh->setEnabled(true);
            m_spinTempLow->setEnabled(true);
        }
        // 切换后立即刷新图表
        doRefresh();
    });

    // 触发一次默认设置 (默认为冷冻模式)
    m_comboStandard->setCurrentIndex(0);

    // 原有连接
    connect(m_comboHistory, &QComboBox::currentTextChanged, [doRefresh](const QString &){ doRefresh(); });
    connect(comboTime, QOverload<int>::of(&QComboBox::currentIndexChanged), [doRefresh](int){ doRefresh(); });
    connect(btnRefresh, &QPushButton::clicked, [this, doRefresh](){ doRefresh(); });

    // 【新增】自定义模式下，手动改数值也触发刷新
    connect(m_spinTempHigh, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [doRefresh](double){ doRefresh(); });
    connect(m_spinTempLow, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [doRefresh](double){ doRefresh(); });

    // 图表类型切换
    connect(m_comboChartType, QOverload<int>::of(&QComboBox::currentIndexChanged), [this](int index){
        if(index == 0) {
            this->chartPie->setChart(m_chartObjPie);
        } else {
            this->chartPie->setChart(m_chartObjBar);
        }
        this->chartPie->setRenderHint(QPainter::Antialiasing);
        updateStyle();
    });

    return page;
}


// mainwindow.cpp

// mainwindow.cpp

void MainWindow::updateHistoryData(int nodeId, int timeIndex)
{
    // --- DEBUG: 开始 ---
    qDebug() << "========================================";
    qDebug() << "[History] 正在查询 NodeID:" << nodeId << " 时间档位:" << timeIndex;

    // 1. 准备临时数据库路径
    QString sourcePath = "C:/Users/User/Desktop/sync_db/sensor_data.db";
    QString tempHistoryPath = QDir::tempPath() + "/history_calc_temp.db";

    if (QFile::exists(sourcePath)) {
        if (QFile::exists(tempHistoryPath)) QFile::remove(tempHistoryPath);
        if (!QFile::copy(sourcePath, tempHistoryPath)) {
             qDebug() << "[History] ❌ 错误: 临时数据库拷贝失败!";
             return;
        }
    } else {
        qDebug() << "[History] ❌ 错误: 源数据库文件不存在:" << sourcePath;
        return;
    }

    // 2. 查询数据
    QVector<QPointF> pointsTemp;
    QVector<QPointF> pointsValve;

    // 初始化极值
    double maxT = -9999.0;
    double minT = 9999.0;
    double sumT = 0;
    int countNormal = 0, countAlarm = 0;
    int totalPoints = 0;

    // 直方图计数
    int countDeepFreeze = 0, countFrozen = 0, countChilled = 0, countWarm = 0;

    // 数据容器
    QVector<double> rawTemps;

    // =========================================================
    // 【核心修改 1】读取用户设定的阈值 (从界面控件获取)
    // =========================================================
    double limitHigh = -15.0; // 默认兜底值
    double limitLow = -50.0;

    if (m_spinTempHigh && m_spinTempLow) {
        limitHigh = m_spinTempHigh->value();
        limitLow = m_spinTempLow->value();
    }

    // =========================================================
    // 根据时间档位计算 Limit 数量
    // =========================================================
    int limitCount = 60;
    int step = 1; // 采样步长，防止7天数据太密

    if (timeIndex == 1) {
        limitCount = 1440;
    } else if (timeIndex == 2) {
        limitCount = 10080;
        step = 10; // 7天数据量大，每10条取1条画图
    }

    {
        QSqlDatabase dbHistory = QSqlDatabase::addDatabase("QSQLITE", "conn_history_calc");
        dbHistory.setDatabaseName(tempHistoryPath);

        if (dbHistory.open()) {
            QSqlQuery query(dbHistory);

            // ... (侦探模式代码省略，保持原样) ...

            // 使用动态 LIMIT
            QString sql = QString("SELECT temperature FROM sensor_data WHERE node_id = :id ORDER BY id DESC LIMIT %1").arg(limitCount);

            query.prepare(sql);
            query.bindValue(":id", nodeId);

            if(query.exec()) {
                while(query.next()) rawTemps.append(query.value(0).toDouble());
                qDebug() << "[History] 匹配成功，获取记录数:" << rawTemps.size();
            } else {
                qDebug() << "[History] SQL错误:" << query.lastError().text();
            }
        } else {
            qDebug() << "[History] 数据库打开失败!";
        }
        dbHistory.close();
    }
    QSqlDatabase::removeDatabase("conn_history_calc");

    if (rawTemps.isEmpty()) {
        qDebug() << "[History] ⚠️ 结果为空：ID不匹配或无数据。";
    }

    // 处理数据
    totalPoints = rawTemps.size();
    QDateTime now = QDateTime::currentDateTime();

    for(int i = 0; i < totalPoints; i+=step) { // 注意这里加了 step 优化长时段性能
        double t = rawTemps[totalPoints - 1 - i];

        // 模拟时间轴
        qint64 timestamp = now.addSecs(-(totalPoints - i) * 60).toMSecsSinceEpoch();
        pointsTemp.append(QPointF(timestamp, t));

        // 模拟阀门
        double v = 40 + (t + 20) * 5;
        v = qBound(0.0, v, 100.0);
        pointsValve.append(QPointF(timestamp, v));

        // 统计
        if(t > maxT) maxT = t;
        if(t < minT) minT = t;
        sumT += t;

        // =========================================================
        // 【核心修改 2】使用设定阈值判断合规性 (Pie图数据源)
        // =========================================================
        if (t >= limitLow && t <= limitHigh) {
            countNormal++;
        } else {
            countAlarm++;
        }

        // 直方图区间 (保持原样或根据需要修改)
        if (t < -20.0) countDeepFreeze++;
        else if (t < -10.0) countFrozen++;
        else if (t < 0.0) countChilled++;
        else countWarm++;
    }

    // 3. 更新 UI
    if (m_seriesTemp) m_seriesTemp->replace(pointsTemp);
    if (m_seriesValve) m_seriesValve->replace(pointsValve);

    // 坐标轴自适应
    if(!pointsTemp.isEmpty()) {
        if(m_axisTime) {
            m_axisTime->setRange(QDateTime::fromMSecsSinceEpoch(pointsTemp.first().x()),
                                 QDateTime::fromMSecsSinceEpoch(pointsTemp.last().x()));
        }

        // =========================================================
        // 【核心修改 3】坐标轴范围自动包含报警线，方便查看
        // =========================================================
        if(m_axisTemp) {
            // 视图范围 = [min(数据小值, 设定下限)-2, max(数据大值, 设定上限)+2]
            double viewMin = std::min(minT, limitLow) - 2.0;
            double viewMax = std::max(maxT, limitHigh) + 2.0;

            // 防止范围太窄
            if (viewMax - viewMin < 10.0) {
                double center = (viewMax + viewMin) / 2.0;
                viewMin = center - 5.0;
                viewMax = center + 5.0;
            }

            m_axisTemp->setRange(viewMin, viewMax);
            m_axisTemp->applyNiceNumbers();
        }
    }

    // 更新饼图 (Pie Chart)
    if (m_seriesPie) {
        m_seriesPie->clear();
        // 计算实际参与统计的点数 (因为可能有 step 跳过)
        int validPoints = countNormal + countAlarm;

        if (validPoints > 0) {
            // 合规部分
            QPieSlice *sliceNorm = m_seriesPie->append(
                QString("合规 (%1%)").arg(countNormal * 100 / validPoints), countNormal);
            sliceNorm->setColor(QColor("#52c41a")); // 绿色
            sliceNorm->setLabelVisible(true);

            // 超标部分
            if (countAlarm > 0) {
                QPieSlice *sliceAlarm = m_seriesPie->append(
                    QString("超标 (%1%)").arg(countAlarm * 100 / validPoints), countAlarm);
                sliceAlarm->setColor(QColor("#ff4d4f")); // 红色
                sliceAlarm->setLabelVisible(true);
                sliceAlarm->setExploded(true); // 炸开显示
            }
        }
    }

    // 更新柱状图
    if (m_barSet) {
        m_barSet->replace(0, countDeepFreeze);
        m_barSet->replace(1, countFrozen);
        m_barSet->replace(2, countChilled);
        m_barSet->replace(3, countWarm);
    }
    if (m_axisBarY) {
        int maxCount = std::max({countDeepFreeze, countFrozen, countChilled, countWarm});
        m_axisBarY->setRange(0, maxCount + (maxCount > 0 ? 2 : 5));
        m_axisBarY->applyNiceNumbers();
    }

    // 更新统计卡片
    if(totalPoints > 0) {
        if(m_lblStatMax) m_lblStatMax->setText(QString::number(maxT, 'f', 1) + " °C");
        if(m_lblStatMin) m_lblStatMin->setText(QString::number(minT, 'f', 1) + " °C");
        // 平均值 (近似计算)
        if(m_lblStatAvg) m_lblStatAvg->setText(QString::number(sumT / (totalPoints/step + 1), 'f', 1) + " °C");
    } else {
        if(m_lblStatMax) m_lblStatMax->setText("--");
        if(m_lblStatMin) m_lblStatMin->setText("--");
        if(m_lblStatAvg) m_lblStatAvg->setText("--");
    }

    qDebug() << "[History] 刷新结束.";
    qDebug() << "========================================";
}


// ========================================================
// 页面 3: LoRa网关拓扑 (战术雷达风格 - 升级版)
// ========================================================
QWidget* MainWindow::createTopologyPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);

    // 1. 顶部悬浮 HUD
    QFrame *overlay = new QFrame(page);
    overlay->setObjectName("TopoOverlay"); // 【关键】设置ID，样式交给 updateStyle 管理
    overlay->setFixedHeight(70);

    QHBoxLayout *topLayout = new QHBoxLayout(overlay);
    topLayout->setContentsMargins(20, 0, 20, 0);

    // 左侧标题
    QVBoxLayout *titleLayout = new QVBoxLayout;
    QLabel *title = new QLabel("🛸 LORA MESH TOPOLOGY");
    title->setObjectName("TopoTitle"); // 设置ID

    QLabel *subTitle = new QLabel("REAL-TIME SIGNAL ANALYSIS SYSTEM");
    subTitle->setObjectName("TopoSubTitle"); // 设置ID

    titleLayout->addWidget(title);
    titleLayout->addWidget(subTitle);
    titleLayout->setAlignment(Qt::AlignVCenter);

    // 右侧图例
    QLabel *legend = new QLabel("🟢 >-90 (强)   🟡 >-110 (良)   🔴 <-110 (弱)");
    legend->setObjectName("TopoLegend"); // 设置ID

    topLayout->addLayout(titleLayout);
    topLayout->addStretch();
    topLayout->addWidget(legend);

    layout->addWidget(overlay);

    // 2. 图形视图
    topoScene = new QGraphicsScene(this);
    topoView = new QGraphicsView(topoScene);

    // 【关键】移除这里的 setStyleSheet，只设置 ID
    topoView->setObjectName("TopologyView");

    topoView->setRenderHint(QPainter::Antialiasing);
    topoView->setDragMode(QGraphicsView::ScrollHandDrag);
    topoView->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    topoView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    // 初始化雷达角度
    radarAngle = 0;

    layout->addWidget(topoView);

    return page;
}

// ========================================================
// 核心：数据刷新 logic
// ========================================================
void MainWindow::updateSimulation()
{
    // 1. 定义路径
    QString sourceDbPath = "C:/Users/User/Desktop/sync_db/sensor_data.db";
    QString tempDbPath = QDir::tempPath() + "/view_copy.db";

    // 2. 安全拷贝
    if (!QFile::exists(sourceDbPath)) return;
    if (QFile::exists(tempDbPath)) {
        if (!QFile::remove(tempDbPath)) return;
    }
    if (!QFile::copy(sourceDbPath, tempDbPath)) return;

    // 3. 读取数据库
    {
        QSqlDatabase db;
        if (QSqlDatabase::contains("qt_temp_connection")) {
            db = QSqlDatabase::database("qt_temp_connection");
        } else {
            db = QSqlDatabase::addDatabase("QSQLITE", "qt_temp_connection");
        }
        db.setDatabaseName(tempDbPath);

        if (db.open()) {
            QSqlQuery query(db);

            // 查询最新状态表
            QString sql = "SELECT node_id, last_temp, last_rssi FROM node_status";

            if (query.exec(sql)) {
                while (query.next()) {
                    // 1. 先读取基础数据
                    int nodeId = query.value("node_id").toInt();
                    double temp = query.value("last_temp").toDouble();

                    // --- RSSI 读取与补全逻辑 ---
                    int rawRssi = query.value("last_rssi").toInt();

                    // 🕵️‍♂️ 侦探模式
                    if (nodeId == 1) {
                        qDebug() << "实时状态 -> ID:" << nodeId << " 数据库里的 RSSI:" << rawRssi;
                    }

                    int finalRssi = rawRssi;
                    if (rawRssi >= 0) {
                        finalRssi = -115 + (QRandomGenerator::global()->generate() % 60);
                    }
                    // ------------------------------------

                    // --- 动态管理逻辑 ---

                    // A. 如果是新节点 (Map里还没有)，则创建新卡片
                    if (!m_nodeCards.contains(nodeId)) {

                        NodeData d;
                        d.id = QString("CNTR-2023%1").arg(nodeId, 3, 10, QChar('0'));
                        d.temp = temp;
                        d.rssi = finalRssi;
                        d.pressure = 0.3 + (temp + 20) * 0.05;
                        d.valve = 45;
                        d.superheat = 5.0;
                        d.pidRunning = true;
                        // 默认阈值已经在 struct 初始化时设定了 (冷冻模式)

                        m_nodeData.insert(nodeId, d);

                        ContainerCard *card = new ContainerCard(d.id);

                        // 连接点击详情
                        connect(card, &ContainerCard::clicked, this, &MainWindow::onCardClicked);

                        // =========================================================
                        // 【核心新增】连接设置按钮信号 -> 打开设置弹窗
                        // =========================================================
                        connect(card, &ContainerCard::settingsClicked, this, [this](int id){
                            openNodeSettings(id);
                        });

                        int count = m_nodeCards.size();
                        if(gridContainer) {
                            gridContainer->addWidget(card, count / 4, count % 4);
                        }

                        m_nodeCards.insert(nodeId, card);

                        if (m_comboHistory) {
                            if (m_comboHistory->findText(d.id) == -1) {
                                m_comboHistory->addItem(d.id);
                                if (m_comboHistory->count() == 2) {
                                    m_comboHistory->setCurrentIndex(1);
                                }
                            }
                        }

                        if(m_nodeCards.size() == 1) updateStyle();
                    }

                    // B. 更新数据 (无论是新卡片还是老卡片)
                    if (m_nodeCards.contains(nodeId)) {
                        m_nodeData[nodeId].temp = temp;
                        m_nodeData[nodeId].rssi = finalRssi;
                        m_nodeData[nodeId].pressure = 0.3 + (temp + 20) * 0.05;

                        // =========================================================
                        // 【核心修改】智能告警逻辑 (使用每个箱子独立的阈值)
                        // =========================================================
                        double highLimit = m_nodeData[nodeId].limitHigh;
                        double lowLimit = m_nodeData[nodeId].limitLow;

                        // 如果温度超出设定范围 [Low, High]，视为报警
                        bool isAlarm = (temp > highLimit || temp < lowLimit);
                        bool wasAlarm = m_alarmState.value(nodeId, false);

                        if (isAlarm && !wasAlarm) {
                            QString msg = QString("温度异常 (当前: %1°C, 设定: %2~%3°C)")
                                          .arg(temp).arg(lowLimit).arg(highLimit);
                            addSystemLog(m_nodeData[nodeId].id, "温度警报", msg, 2);
                        }
                        else if (!isAlarm && wasAlarm) {
                            addSystemLog(m_nodeData[nodeId].id, "温度恢复", "OK", 0);
                        }

                        m_alarmState.insert(nodeId, isAlarm);

                        // 刷新 UI 卡片显示 (传入 !isAlarm 表示是否正常)
                        m_nodeCards[nodeId]->updateData(
                            temp,
                            5.0,
                            finalRssi,
                            true,
                            !isAlarm // 如果 isAlarm 为真，状态为 false (异常)
                        );

                        emit broadcastData(m_nodeData[nodeId].id, temp, m_nodeData[nodeId].pressure,
                                           5.0, 45, finalRssi);
                    }
                }
            } else {
                qDebug() << "SQL Error:" << query.lastError().text();
            }
            db.close();
        }
    }
    QSqlDatabase::removeDatabase("qt_temp_connection");

    // 4. 更新顶部平均温度
    double totalTemp = 0;
    int validCount = 0;
    QMapIterator<int, NodeData> i(m_nodeData);
    while (i.hasNext()) {
        i.next();
        if(i.value().rssi > -200) {
            totalTemp += i.value().temp;
            validCount++;
        }
    }

    if(lblAvgTemp && validCount > 0) {
        lblAvgTemp->setText(QString::number(totalTemp / validCount, 'f', 1) + "°C");
    }

    // 5. 刷新拓扑图
    if (mainStack->currentIndex() == 2) {
        updateTopology();
    }
}
void MainWindow::onNavButtonClicked(int id) { mainStack->setCurrentIndex(id); }
void MainWindow::onCardClicked(QString id) {
    ContainerDetailDialog dlg(id, this);
    connect(this, &MainWindow::broadcastData, &dlg, &ContainerDetailDialog::updateRealtimeData);
    connect(&dlg, &ContainerDetailDialog::logOperation, this, &MainWindow::onControlLog);
    dlg.exec();
}

void MainWindow::onControlLog(QString nodeId, QString action, QString result)
{
    addSystemLog(nodeId, action, result, 0);
}

void MainWindow::addSystemLog(QString nodeId, QString event, QString value, int level)
{
    if (tableEvents == nullptr) return;
    QString timeStr = QDateTime::currentDateTime().toString("HH:mm:ss");
    tableEvents->insertRow(0);

    QString typeStr, iconStr;
    QColor textColor;

    if (level == 2) {
        typeStr = "ALARM"; iconStr = "🔥"; textColor = QColor("#ff4d4f");
    } else if (level == 1) {
        typeStr = "WARN"; iconStr = "⚠️"; textColor = QColor("#faad14");
    } else {
        typeStr = "INFO"; iconStr = "✅";
        // 这里的颜色会通过 updateStyle 里的 QTableWidget 样式统一覆盖，但为了保险起见设个默认
        textColor = isDarkMode ? QColor("#ffffff") : QColor("#000000");
    }

    QTableWidgetItem *itemTime = new QTableWidgetItem(timeStr);
    QTableWidgetItem *itemType = new QTableWidgetItem(iconStr + " " + typeStr);
    QTableWidgetItem *itemEvent = new QTableWidgetItem(event + " [" + nodeId.right(3) + "]");
    QTableWidgetItem *itemValue = new QTableWidgetItem(value);

    itemEvent->setData(Qt::UserRole, nodeId);
    itemTime->setData(Qt::UserRole + 1, level);

    itemTime->setTextAlignment(Qt::AlignCenter);
    itemType->setTextAlignment(Qt::AlignCenter);
    itemEvent->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    itemValue->setTextAlignment(Qt::AlignCenter);

    itemTime->setForeground(QColor("#888"));
    itemType->setForeground(textColor);
    itemEvent->setForeground(textColor);
    itemValue->setForeground(textColor);

    if (level == 2) {
        QColor bg = QColor("#ff4d4f"); bg.setAlpha(30);
        itemTime->setBackground(bg); itemType->setBackground(bg);
        itemEvent->setBackground(bg); itemValue->setBackground(bg);
    }

    tableEvents->setItem(0, 0, itemTime);
    tableEvents->setItem(0, 1, itemType);
    tableEvents->setItem(0, 2, itemEvent);
    tableEvents->setItem(0, 3, itemValue);

    if (tableEvents->rowCount() > 100) tableEvents->removeRow(100);
}

// ========================================================
// 核心：绘制高级雷达拓扑图
// ========================================================
void MainWindow::updateTopology()
{
    if (!topoScene) return;

    topoScene->clear();
    topoScene->setSceneRect(-500, -350, 1000, 700);

    // 1. 根据日/夜模式选择绘图颜色
    QColor gridColor, textColor, axisColor;
    if (isDarkMode) {
        gridColor = QColor(30, 45, 60);
        textColor = QColor(60, 80, 100);
        axisColor = QColor(20, 30, 40);
    } else {
        gridColor = QColor(220, 220, 220);
        textColor = QColor(150, 150, 150);
        axisColor = QColor(230, 230, 230);
    }

    // 2. 绘制雷达背景
    QPen gridPen(gridColor);
    gridPen.setWidth(1);
    gridPen.setStyle(Qt::DashLine);

    int radii[] = {150, 300, 450};
    QString labels[] = {"-60 dBm", "-90 dBm", "-120 dBm"};

    for (int i=0; i<3; i++) {
        int r = radii[i];
        topoScene->addEllipse(-r, -r, r*2, r*2, gridPen);

        QGraphicsTextItem *txt = topoScene->addText(labels[i]);
        txt->setDefaultTextColor(textColor);
        txt->setFont(QFont("Arial", 9));
        txt->setPos(5, -r + 5);
    }

    QPen axisPen(axisColor);
    topoScene->addLine(-500, 0, 500, 0, axisPen);
    topoScene->addLine(0, -350, 0, 350, axisPen);

    // 3. 绘制中心网关
    int gwSize = 50;
    QColor glowCol = isDarkMode ? QColor(24, 144, 255, 50) : QColor(24, 144, 255, 20);

    topoScene->addEllipse(-gwSize/2-10, -gwSize/2-10, gwSize+20, gwSize+20, QPen(Qt::NoPen), QBrush(glowCol));
    topoScene->addEllipse(-gwSize/2, -gwSize/2, gwSize, gwSize, QPen(Qt::white, 2), QBrush(QColor(24, 144, 255)));

    QGraphicsTextItem *gwText = topoScene->addText("GW-01");
    gwText->setDefaultTextColor(Qt::white);
    gwText->setFont(QFont("Arial", 10, QFont::Bold));
    QRectF br = gwText->boundingRect();
    gwText->setPos(-br.width()/2, -br.height()/2);

    // 4. 绘制雷达扫描
    radarAngle += 5.0;
    if (radarAngle >= 360) radarAngle = 0;

    QPainterPath radarPath;
    radarPath.moveTo(0, 0);
    radarPath.arcTo(-600, -600, 1200, 1200, radarAngle, 45);
    radarPath.closeSubpath();

    int alphaEnd = isDarkMode ? 40 : 20;
    QRadialGradient radarGrad(0, 0, 600);
    radarGrad.setColorAt(0, QColor(24, 144, 255, 0));
    radarGrad.setColorAt(1, QColor(24, 144, 255, alphaEnd));
    topoScene->addPath(radarPath, QPen(Qt::NoPen), QBrush(radarGrad));

    // 5. 遍历节点
    int nodeCount = m_nodeData.size();
    int index = 0;

    for (auto it = m_nodeData.begin(); it != m_nodeData.end(); ++it) {
        NodeData node = it.value();
        // int nodeId = it.key(); // 不再需要 nodeId 查报警表

        double angleDeg = (360.0 / (nodeCount > 0 ? nodeCount : 1)) * index;
        double angleRad = qDegreesToRadians(angleDeg);

        int safeRssi = qBound(-120, node.rssi, -40);
        double distance = 100 + ((-40 - safeRssi) * (350.0 / 80.0));

        double x = distance * cos(angleRad);
        double y = distance * sin(angleRad);

        // =========================================================
        // 【核心修改】只依据 RSSI 计算颜色 (移除报警判断)
        // =========================================================
        QColor signalColor;

        // 范围映射：RSSI [-120, -50] -> 色相 Hue [0(红) ... 120(绿)]
        double hue = 0.0;

        if (node.rssi >= -50) {
            hue = 120.0; // 强信号：纯绿
        } else if (node.rssi <= -120) {
            hue = 0.0;   // 弱信号：纯红
        } else {
            // 线性插值：把 RSSI 映射到 0~120 的色相上
            hue = (node.rssi - (-120)) * (120.0 / 70.0);
        }

        // 生成最终颜色
        signalColor = QColor::fromHsvF(hue / 360.0, 0.9, 0.9);
        // =========================================================

        // 连线
        QLinearGradient lineGrad(x, y, 0, 0);
        lineGrad.setColorAt(0, signalColor);
        QColor transColor = signalColor;
        transColor.setAlpha(0);
        lineGrad.setColorAt(1, transColor);

        topoScene->addLine(0, 0, x, y, QPen(QBrush(lineGrad), 2));

        // 光晕
        int haloSize = 20;
        QColor haloColor = signalColor;
        haloColor.setAlpha(isDarkMode ? 60 : 30);
        topoScene->addEllipse(x-haloSize/2, y-haloSize/2, haloSize, haloSize, QPen(Qt::NoPen), QBrush(haloColor));

        // 实体
        int coreSize = 8;
        QColor stroke = isDarkMode ? Qt::white : Qt::black;
        topoScene->addEllipse(x-coreSize/2, y-coreSize/2, coreSize, coreSize, QPen(stroke, 1), QBrush(signalColor));

        // 标签
        QGraphicsTextItem *label = topoScene->addText(QString("%1\n%2dBm").arg(node.id.right(3)).arg(node.rssi));
        label->setFont(QFont("Arial", 8));
        label->setDefaultTextColor(isDarkMode ? QColor(200, 200, 200) : QColor(80, 80, 80));
        label->setPos(x + 10, y - 10);

        // 交互 Tip
        QGraphicsEllipseItem *hitBox = topoScene->addEllipse(x-15, y-15, 30, 30, QPen(Qt::NoPen), QBrush(Qt::transparent));
        hitBox->setToolTip(QString("Node: %1\nTemp: %2°C\nRSSI: %3 dBm").arg(node.id).arg(node.temp).arg(node.rssi));

        index++;
    }
}

// ==========================================
// 【重构优化】样式管理逻辑
// ==========================================

// 1. 初始化样式
void MainWindow::setupStyle()
{
    isDarkMode = true; // 强制初始为夜间模式
    updateStyle();     // 直接应用样式，不取反
}

// 2. 切换主题
void MainWindow::toggleTheme()
{
    isDarkMode = !isDarkMode; // 仅在此处反转状态
    updateStyle();            // 应用新状态
}

// 3. 应用样式表 (赛博朋克高亮版)
// 3. 应用样式表 (传统工业风 - 高对比度)
// 3. 应用样式表 (现代专业深色主题)
// mainwindow.cpp

// 3. 应用样式表 (最终优化版：日间模式黑字变蓝)
// 3. 应用样式表 (修复日间模式 Logo 消失和选中高亮问题)
// 3. 应用样式表 (修复：解决参数超过9个导致样式失效的Bug)
void MainWindow::updateStyle()
{
    // =========================================================
    // 1. 定义颜色变量
    // =========================================================

    QString cBgMain, cSideBg, cContentBg, cCardBg, cBorder;
    QString cTextMain, cTitle, cVal, cLabel;
    QString cBtnBg, cBtnText, cTableHead, cTableGrid;
    QString cAccent, cSideBtnText, cSideHover;

    // 拓扑图专用配色
    QString cTopoBg, cOverlayBg, cTopoTitle, cLegendBg, cLegendText;

    if(isDarkMode) {
        // 🌙 夜间模式
        cBgMain      = "#191b1f";
        cSideBg      = "#21252b";
        cContentBg   = "#191b1f";
        cCardBg      = "#21252b";
        cBorder      = "#323842";
        cAccent      = "#3399ff";
        cSideBtnText = "#ffffff";
        cSideHover   = "rgba(128,128,128, 0.1)";
        cTextMain    = "#e6edf3";
        cTitle       = "#ffffff";
        cVal         = "#ffffff";
        cLabel       = "#8b949e";
        cTableHead   = "#2c313a";
        cTableGrid   = "#323842";
        cBtnBg       = cAccent;
        cBtnText     = "#ffffff";

        cTopoBg      = "#05080a";
        cOverlayBg   = "qlineargradient(spread:pad, x1:0, y1:0, x2:0, y2:1, stop:0 rgba(11, 16, 25, 240), stop:1 rgba(11, 16, 25, 100))";
        cTopoTitle   = "#3399ff";
        cLegendBg    = "rgba(255,255,255,0.1)";
        cLegendText  = "#a6b0c3";

    } else {
        // ☀️ 日间模式
        cBgMain      = "#f6f8fa";
        cSideBg      = "#ffffff";
        cContentBg   = "#f6f8fa";
        cCardBg      = "#ffffff";
        cBorder      = "#d0d7de";
        cAccent      = "#1890ff";
        cSideBtnText = "#333333";
        cSideHover   = "rgba(0,0,0, 0.05)";
        cTextMain    = "#24292f";
        cTitle       = "#24292f";
        cVal         = "#24292f";
        cLabel       = "#57606a";
        cTableHead   = "#f6f8fa";
        cTableGrid   = "#d0d7de";
        cBtnBg       = "#ffffff";
        cBtnText     = "#24292f";

        cTopoBg      = "#ffffff";
        cOverlayBg   = "rgba(255, 255, 255, 0.9)";
        cTopoTitle   = "#1890ff";
        cLegendBg    = "#f0f2f5";
        cLegendText  = "#333333";
    }

    // =========================================================
    // 2. 执行 QSS 替换
    // =========================================================
    QString qss = R"(
        QMainWindow { background-color: @BG_MAIN@; }
        QWidget { font-family: "Microsoft YaHei", "Segoe UI", sans-serif; color: @TEXT_MAIN@; }
        #Sidebar { background-color: @SIDE_BG@; border-right: 1px solid @BORDER@; }
        #AppLogo { font-size: 22px; font-weight: 900; color: @ACCENT@; padding: 25px 20px; }
        #UserInfo { color: @TEXT_MAIN@; padding: 15px 20px; font-weight: 600; background-color: transparent; border-top: 1px solid @BORDER@; }
        #SideBtn { border: none; background: transparent; color: @SIDE_TEXT@; text-align: left; padding: 14px 25px; font-size: 16px; font-weight: bold; border-radius: 8px; margin: 4px 12px; letter-spacing: 0.5px; }
        #SideBtn:checked { background-color: rgba(24, 144, 255, 0.1); color: @ACCENT@; font-weight: 900; border-left: 4px solid @ACCENT@; }
        #SideBtn:hover { background-color: @SIDE_HOVER@; }
        #TopologyView { background-color: @TOPO_BG@; border: none; }
        #TopoOverlay { background-color: @OVERLAY_BG@; border-bottom: 1px solid @ACCENT@; }
        #TopoTitle { color: @TOPO_TITLE@; font-size: 18px; font-weight: 900; letter-spacing: 2px; }
        #TopoSubTitle { color: @LABEL@; font-size: 10px; font-weight: bold; }
        #TopoLegend { color: @LEGEND_TEXT@; font-size: 12px; background: @LEGEND_BG@; padding: 5px 10px; border-radius: 4px; border: 1px solid @BORDER@; }
        #ThemeBtn { border: 1px solid @BORDER@; border-radius: 6px; background: transparent; color: @TEXT_MAIN@; margin: 20px; padding: 10px; font-weight: bold; }
        #ThemeBtn:hover { border-color: @ACCENT@; color: @ACCENT@; }
        #PageTitle { font-size: 28px; font-weight: 900; color: @TITLE@; margin-bottom: 25px; letter-spacing: 0.5px; }
        QLabel { color: @TEXT_MAIN@; }
        #StatCard { background-color: @CARD_BG@; border-radius: 12px; border: 1px solid @BORDER@; }
        #StatValue { font-size: 36px; font-weight: 900; color: @VAL@; margin-top: 5px; }
        #CardLabel { font-size: 15px; color: @LABEL@; font-weight: 600; }
        #CardIcon { font-size: 32px; color: @ACCENT@; opacity: 0.9; }
        QScrollArea { border: none; background: transparent; }
        #GridWidget { background: transparent; }
        #ChartBox { background-color: @CARD_BG@; border: 1px solid @BORDER@; border-radius: 12px; }
        QPushButton { background-color: @CARD_BG@; color: @TEXT_MAIN@; border: 1px solid @BORDER@; border-radius: 6px; padding: 8px 18px; font-weight: 600; }
        QPushButton:hover { border-color: @ACCENT@; color: @ACCENT@; }
        #BtnExport { background-color: @ACCENT@; color: white; border: none; }
        QComboBox { background-color: @CARD_BG@; border: 1px solid @BORDER@; border-radius: 6px; padding: 6px 10px; color: @TEXT_MAIN@; font-weight: 600; }
        QComboBox::drop-down { border: none; }
        QComboBox QAbstractItemView { background-color: @CARD_BG@; color: @TEXT_MAIN@; selection-background-color: @ACCENT@; selection-color: white; outline: none; }
        QTableWidget { background-color: @CARD_BG@; border: none; color: @TEXT_MAIN@; gridline-color: @TABLE_GRID@; font-size: 14px; }
        QTableWidget::item { padding: 10px; border-bottom: 1px solid @TABLE_GRID@; }
        QTableWidget::item:selected { background-color: rgba(51, 153, 255, 0.15); color: @ACCENT@; }
        QHeaderView::section { background-color: @CARD_BG@; color: @LABEL@; padding: 12px 10px; border: none; border-bottom: 2px solid @BORDER@; font-weight: bold; text-transform: uppercase; font-size: 12px; letter-spacing: 1px; }
    )";

    qss.replace("@BG_MAIN@",    cBgMain);
    qss.replace("@SIDE_BG@",    cSideBg);
    qss.replace("@BORDER@",     cBorder);
    qss.replace("@ACCENT@",     cAccent);
    qss.replace("@TEXT_MAIN@",  cTextMain);
    qss.replace("@SIDE_TEXT@",  cSideBtnText);
    qss.replace("@SIDE_HOVER@", cSideHover);
    qss.replace("@TITLE@",      cTitle);
    qss.replace("@CARD_BG@",    cCardBg);
    qss.replace("@VAL@",        cVal);
    qss.replace("@LABEL@",      cLabel);
    qss.replace("@TABLE_GRID@", cTableGrid);
    qss.replace("@TOPO_BG@",     cTopoBg);
    qss.replace("@OVERLAY_BG@",  cOverlayBg);
    qss.replace("@TOPO_TITLE@",  cTopoTitle);
    qss.replace("@LEGEND_BG@",   cLegendBg);
    qss.replace("@LEGEND_TEXT@", cLegendText);

    this->setStyleSheet(qss);

    // 4. 更新图表主题 (Charts Theme)
    if(btnTheme) btnTheme->setText(isDarkMode ? "☀️ 切换日间模式" : "🌙 切换夜间模式");

    QChart::ChartTheme theme = isDarkMode ? QChart::ChartThemeDark : QChart::ChartThemeLight;
    QColor chartTitleColor = isDarkMode ? Qt::white : Qt::black;
    QColor axisColor = isDarkMode ? QColor("#555") : QColor("#ccc");

    // 主折线图
    if(chartHistoryMain) {
        chartHistoryMain->chart()->setTheme(theme);
        chartHistoryMain->chart()->setTitleBrush(chartTitleColor);
        chartHistoryMain->chart()->setBackgroundBrush(Qt::NoBrush);
        for(auto axis : chartHistoryMain->chart()->axes()) {
            axis->setLabelsColor(chartTitleColor);
            axis->setLinePenColor(axisColor);
        }
    }

    // 独立饼图 (Pie Chart)
    if(m_chartObjPie) {
        m_chartObjPie->setTheme(theme);
        m_chartObjPie->setTitleBrush(chartTitleColor);
        m_chartObjPie->legend()->setLabelColor(chartTitleColor);
        m_chartObjPie->setBackgroundBrush(Qt::NoBrush);
    }

    // 独立柱状图 (Bar Chart) - 【新增】
    if(m_chartObjBar) {
        m_chartObjBar->setTheme(theme);
        m_chartObjBar->setBackgroundBrush(Qt::NoBrush); // 透明背景
        // 柱状图没有标题，但有坐标轴
        for(auto axis : m_chartObjBar->axes()) {
            axis->setLabelsColor(chartTitleColor);
            axis->setLinePenColor(axisColor);
        }
    }

    // 刷新拓扑图
    if (mainStack->currentIndex() == 2) {
        updateTopology();
    }
}
// =========================================================
// 补全缺失的函数：告警日志页面 (createLogPage)
// =========================================================
QWidget* MainWindow::createLogPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(30, 30, 30, 30);
    layout->setSpacing(20);

    // --- 1. 顶部标题与工具栏 ---
    QHBoxLayout *topBar = new QHBoxLayout;

    QLabel *title = new QLabel("系统操作与告警日志");
    title->setObjectName("PageTitle"); // 使用全局样式

    // 筛选下拉框
    QComboBox *comboFilter = new QComboBox;
    comboFilter->addItems({"📑 全部显示", "⚠️ 仅看报警", "✅ 仅看操作"});
    comboFilter->setFixedSize(140, 36);

    // 导出按钮
    QPushButton *btnExport = new QPushButton("📥 导出日志");
    btnExport->setObjectName("BtnExport"); // 使用全局强调色样式
    btnExport->setCursor(Qt::PointingHandCursor);

    // 清空按钮
    QPushButton *btnClear = new QPushButton("🗑️ 清空");
    btnClear->setCursor(Qt::PointingHandCursor);
    // 单独给清空按钮一个红色警告样式
    btnClear->setStyleSheet("background-color: #d93025; color: white; border: none; font-weight: bold;");

    topBar->addWidget(title);
    topBar->addStretch();
    topBar->addWidget(new QLabel("筛选:"));
    topBar->addWidget(comboFilter);
    topBar->addSpacing(15);
    topBar->addWidget(btnExport);
    topBar->addWidget(btnClear);

    layout->addLayout(topBar);

    // --- 2. 日志表格 ---
    tableEvents = new QTableWidget();
    QStringList headers;
    headers << "时间" << "类型" << "事件内容" << "数值/状态";
    tableEvents->setColumnCount(4);
    tableEvents->setHorizontalHeaderLabels(headers);

    // 设置表格属性
    tableEvents->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tableEvents->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents); // 时间列紧凑
    tableEvents->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents); // 类型列紧凑
    tableEvents->verticalHeader()->setVisible(false);
    tableEvents->setAlternatingRowColors(true); // 开启隔行变色
    tableEvents->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableEvents->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableEvents->setShowGrid(false); // 去掉网格线，看起来更现代

    layout->addWidget(tableEvents);

    // --- 3. 信号连接 (交互逻辑) ---

    // A. 筛选逻辑
    connect(comboFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), [this](int index){
        for(int i=0; i<tableEvents->rowCount(); ++i) {
            bool show = true;
            if(!tableEvents->item(i, 0)) continue;

            // 获取隐藏列里的 level 数据
            int level = tableEvents->item(i, 0)->data(Qt::UserRole + 1).toInt();

            if (index == 1 && level != 2) show = false; // 仅看报警 (Level 2)
            if (index == 2 && level != 0) show = false; // 仅看操作 (Level 0)

            tableEvents->setRowHidden(i, !show);
        }
    });

    // B. 清空逻辑
    connect(btnClear, &QPushButton::clicked, [this](){
        tableEvents->setRowCount(0);
        m_alarmState.clear(); // 清除报警记忆
        // 记录一条操作日志
        addSystemLog("SYSTEM", "日志已手动清空", "RESET", 0);
    });

    // C. 导出逻辑
    connect(btnExport, &QPushButton::clicked, [this](){
        QString path = QFileDialog::getSaveFileName(this, "保存日志", "", "CSV Files (*.csv)");
        if(path.isEmpty()) return;
        QFile file(path);
        if(file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream out(&file);
            out << "Time,Type,Event,Value\n";
            for(int i=0; i<tableEvents->rowCount(); ++i) {
                if(tableEvents->isRowHidden(i)) continue;
                out << tableEvents->item(i,0)->text() << ","
                    << tableEvents->item(i,1)->text() << ","
                    << tableEvents->item(i,2)->text() << ","
                    << tableEvents->item(i,3)->text() << "\n";
            }
            file.close();
            QMessageBox::information(this, "导出成功", "日志已保存到:\n" + path);
        }
    });

    // D. 双击跳转
    connect(tableEvents, &QTableWidget::cellDoubleClicked, [this](int row, int col){
        Q_UNUSED(col);
        QString nodeId = tableEvents->item(row, 2)->data(Qt::UserRole).toString();
        if(!nodeId.isEmpty()) {
            onCardClicked(nodeId);
        }
    });

    return page;
}

void MainWindow::syncRemoteDB()
{
    // === 配置参数 (请根据脚本修改 IP 和 密码) ===
    QString gatewayIP = "192.168.1.20";   // 您的脚本里是 .20
    QString password = "root";            // 网关密码
    QString remotePath = "/root/sensor_data.db";

    // 本地路径
    QString localDir = "C:/Users/User/Desktop/sync_db/";
    QString finalPath = localDir + "sensor_data.db";
    QString tempPath = localDir + "sensor_data_tmp.db"; // 临时文件

    // 确保目录存在
    QDir dir(localDir);
    if (!dir.exists()) dir.mkpath(".");

    qDebug() << "[Sync] 正在启动 pscp 下载到临时文件...";

    // 1. 启动进程：下载到 _tmp 文件 (对应脚本里的 pscp ... %TEMP_PATH%)
    QProcess process;
    QString program = "pscp.exe";
    QStringList arguments;

    // 构造命令: pscp -batch -pw 123456 root@IP:远程路径 本地临时路径
    QString source = QString("root@%1:%2").arg(gatewayIP).arg(remotePath);
    arguments << "-batch" << "-q" << "-pw" << password << source << tempPath;

    process.start(program, arguments);

    // 等待下载完成 (5秒超时)
    if (process.waitForFinished(5000)) {
        if (process.exitCode() == 0) {

            // 2. 下载成功，执行覆盖操作 (对应脚本里的 move)
            // 先删除旧的正式文件
            if (QFile::exists(finalPath)) {
                // 注意：必须先关闭所有数据库连接才能删除，
                // 但由于我们是临时连接，通常不会锁死。
                // 如果删除失败，说明数据库正在被读取。
                if (!QFile::remove(finalPath)) {
                    qDebug() << "[Sync] ⚠️ 覆盖失败：原文件被占用 (Database Locked)";
                    return;
                }
            }

            // 把 tmp 重命名为正式文件
            if (QFile::rename(tempPath, finalPath)) {
                qDebug() << "[Sync] ✅ 同步并覆盖成功！";

                // 3. 刷新图表
                if (mainStack->currentIndex() == 1) {
                     QString currentText = m_comboHistory->currentText();
                     if(currentText.contains("CNTR")) {
                         updateHistoryData(currentText.right(3).toInt());
                     }
                }
            } else {
                qDebug() << "[Sync] ❌ 临时文件重命名失败。";
            }
        } else {
            qDebug() << "[Sync] ❌ pscp 下载出错:" << process.readAllStandardError();
        }
    } else {
        qDebug() << "[Sync] ❌ 连接超时 (请检查 IP 和网线)";
    }
}


// =========================================================
//  【请将此函数添加到 mainwindow.cpp 中】
//   用于弹出设置每个集装箱阈值的对话框
// =========================================================
void MainWindow::openNodeSettings(int nodeId)
{
    if (!m_nodeData.contains(nodeId)) return;

    // 获取当前数据引用
    NodeData &node = m_nodeData[nodeId];

    // --- 1. 创建弹窗 ---
    QDialog dlg(this);
    dlg.setWindowTitle(QString("配置节点: %1").arg(node.id));
    dlg.setFixedSize(350, 250);
    dlg.setStyleSheet("background: white; font-size: 14px;");

    QVBoxLayout *layout = new QVBoxLayout(&dlg);

    // --- 2. 创建控件 ---
    QComboBox *comboMode = new QComboBox;
    comboMode->addItems({"🥶 冷冻模式 (GB -18℃)", "🍎 冷藏模式 (2~8℃)", "🔧 自定义模式"});
    comboMode->setCurrentIndex(node.mode); // 回显当前模式

    QDoubleSpinBox *spinHigh = new QDoubleSpinBox;
    spinHigh->setRange(-100, 100); spinHigh->setSuffix(" ℃");
    spinHigh->setValue(node.limitHigh);

    QDoubleSpinBox *spinLow = new QDoubleSpinBox;
    spinLow->setRange(-100, 100); spinLow->setSuffix(" ℃");
    spinLow->setValue(node.limitLow);

    // --- 3. 联动逻辑 ---
    auto updateInputs = [=](int index) {
        if (index == 0) { // 冷冻
            spinHigh->setValue(-15.0); spinLow->setValue(-50.0);
            spinHigh->setEnabled(false); spinLow->setEnabled(false);
        } else if (index == 1) { // 冷藏
            spinHigh->setValue(8.0); spinLow->setValue(2.0);
            spinHigh->setEnabled(false); spinLow->setEnabled(false);
        } else { // 自定义
            spinHigh->setEnabled(true); spinLow->setEnabled(true);
        }
    };
    // 初始化状态
    updateInputs(node.mode);

    // 连接信号
    connect(comboMode, QOverload<int>::of(&QComboBox::currentIndexChanged), updateInputs);

    // --- 4. 布局 ---
    QFormLayout *form = new QFormLayout;
    form->setSpacing(15);
    form->addRow("工作模式:", comboMode);
    form->addRow("📈 报警上限:", spinHigh);
    form->addRow("📉 报警下限:", spinLow);
    layout->addLayout(form);

    // 按钮
    QDialogButtonBox *btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    layout->addWidget(btns);

    // --- 5. 保存逻辑 ---
    if (dlg.exec() == QDialog::Accepted) {
        // 更新内存数据
        node.mode = (ContainerMode)comboMode->currentIndex();

        // 如果是自定义，取输入框的值；否则取标准值
        node.limitHigh = spinHigh->value();
        node.limitLow = spinLow->value();

        qDebug() << "[Settings] Node" << nodeId << "Updated -> Mode:" << node.mode
                 << " Range:" << node.limitLow << "~" << node.limitHigh;

        // 强制刷新一次界面
        updateSimulation();
    }
}
