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


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
        // 【调整顺序】让它们和 mainwindow.h 里的声明顺序一致
        , mainStack(nullptr)
        , navGroup(nullptr)
        , btnTheme(nullptr)
        , gridContainer(nullptr)
        , lblAvgTemp(nullptr)
        , chartHistoryMain(nullptr)
        , chartPie(nullptr)
        , tableEvents(nullptr)
        , timer(nullptr)
        , isDarkMode(true) // isDarkMode 放在最后（因为它在头文件里声明得晚）
{
    // 【重要修改】移除了初始化 66 个节点的 for 循环
    // 现在程序启动时 m_nodeData 和 m_nodeCards 都是空的
    // 界面也是空的，等待 updateSimulation 从数据库发现节点后自动添加

    // 初始化 UI
    setupUI();
    updateStyle(); // 应用初始样式

    // 启动定时器
    timer = new QTimer(this);
    // 连接刷新函数
    connect(timer, &QTimer::timeout, this, &MainWindow::updateSimulation);
    timer->start(1000); // 1秒刷新一次

    // 立即执行一次，避免等待 1 秒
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

    // 页面 0: 仪表盘 (这里会初始化 gridContainer 和 lblAvgTemp)
    mainStack->addWidget(createDashboardPage());

    // 页面 1: 历史页 (如果没有这个函数，请暂时用 new QWidget 替代)
    mainStack->addWidget(createHistoryPage());

    // 页面 2: 拓扑页 (如果没有这个函数，请暂时用 new QWidget 替代)
    mainStack->addWidget(createTopologyPage());

    // 页面 3: 告警日志页 (【关键修复】这里初始化 tableEvents)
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
    layout->setSpacing(20);

    // --- 顶部状态栏 ---
    QHBoxLayout *topBar = new QHBoxLayout;
    QLabel *title = new QLabel("全船冷藏箱实时监控");
    title->setObjectName("PageTitle");
    topBar->addWidget(title);
    topBar->addStretch();

    QLabel *badge = new QLabel(QString("🟢 系统运行正常"));
    badge->setObjectName("BadgeLabel");
    topBar->addWidget(badge);
    layout->addLayout(topBar);

    // --- 统计卡片 ---
    QHBoxLayout *statLayout = new QHBoxLayout;
    statLayout->setSpacing(20);

    // 【修复】手动创建第一个卡片，以确保 lblAvgTemp 被正确赋值和显示
    // ---------------------------------------------------------
    QFrame *cardTemp = new QFrame;
    cardTemp->setObjectName("StatCard");
    QVBoxLayout *vb = new QVBoxLayout(cardTemp);

    QLabel *icon = new QLabel("🌡️");
    icon->setStyleSheet("font-size: 24px;");

    QLabel *txt = new QLabel("平均箱温");
    txt->setStyleSheet("color: #888;");

    // 初始化成员变量 lblAvgTemp
    lblAvgTemp = new QLabel("--.-°C");
    lblAvgTemp->setStyleSheet("font-size: 24px; font-weight: bold; color: #40a9ff;");

    vb->addWidget(icon);
    vb->addWidget(lblAvgTemp); // 加入布局
    vb->addWidget(txt);
    statLayout->addWidget(cardTemp);
    // ---------------------------------------------------------

    // 其他卡片使用辅助函数创建 (如果 helper 不存在，这里用简化版)
    statLayout->addWidget(createTopStatCard("平均过热度", "5.0 K", "∿"));
    statLayout->addWidget(createTopStatCard("运行能耗", "482 kW", "⚡"));
    statLayout->addWidget(createTopStatCard("网关负载", "78%", "📶"));

    layout->addLayout(statLayout);

    // --- 核心：滚动网格区域 ---
    QScrollArea *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setObjectName("ContentScroll");
    // 消除边框，看起来更现代
    scroll->setFrameShape(QFrame::NoFrame);

    QWidget *gridWidget = new QWidget;
    gridWidget->setAttribute(Qt::WA_StyledBackground);
    gridWidget->setObjectName("GridWidget");

    // 【关键】初始化成员变量 gridContainer
    gridContainer = new QGridLayout(gridWidget);
    gridContainer->setSpacing(15);
    gridContainer->setContentsMargins(20, 20, 20, 20);
    // 设置列比例，防止卡片变形
    for(int i=0; i<4; i++) gridContainer->setColumnStretch(i, 1);

    // 注意：这里不要添加任何卡片，留给 updateSimulation 动态添加

    scroll->setWidget(gridWidget);
    layout->addWidget(scroll);

    return page;
}

// =========================================================
// 3. 【新增】告警日志页面 (createLogPage) - 解决崩溃的关键
// =========================================================
QWidget* MainWindow::createLogPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(30, 30, 30, 30);

    QLabel *title = new QLabel("系统操作与告警日志");
    title->setObjectName("PageTitle");
    layout->addWidget(title);

    // 【关键修复】初始化成员变量 tableEvents
    tableEvents = new QTableWidget();

    // 设置表头
    QStringList headers;
    headers << "时间" << "事件内容" << "数值/结果";
    tableEvents->setColumnCount(3);
    tableEvents->setHorizontalHeaderLabels(headers);

    // 表格样式优化
    tableEvents->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch); // 自动填满宽度
    tableEvents->verticalHeader()->setVisible(false); // 隐藏行号
    tableEvents->setAlternatingRowColors(true); // 隔行变色
    tableEvents->setEditTriggers(QAbstractItemView::NoEditTriggers); // 禁止编辑
    tableEvents->setSelectionBehavior(QAbstractItemView::SelectRows); // 整行选中

    // 样式表 (可选，配合您的 dark theme)
    tableEvents->setStyleSheet(
        "QTableWidget { border: none; background-color: #1f2a3a; gridline-color: #333; }"
        "QHeaderView::section { background-color: #263345; color: white; padding: 8px; border: none; }"
    );

    layout->addWidget(tableEvents);

    return page;
}

// =========================================================
// 4. 辅助函数：创建顶部统计卡片 (createTopStatCard)
// =========================================================
QWidget* MainWindow::createTopStatCard(QString title, QString value, QString iconText)
{
{
    QFrame *card = new QFrame;
    card->setObjectName("StatCard");
    QVBoxLayout *layout = new QVBoxLayout(card);

    QLabel *icon = new QLabel(iconText);
    icon->setStyleSheet("font-size: 24px;");

    QLabel *val = new QLabel(value);
    val->setStyleSheet("font-size: 24px; font-weight: bold; color: white;");

    QLabel *lblTitle = new QLabel(title);
    lblTitle->setStyleSheet("color: #888;");

    layout->addWidget(icon);
    layout->addWidget(val);
    layout->addWidget(lblTitle);

    return card;
}

// ========================================================
// --- 页面 2: 历史数据分析 (已对接 66 个节点) ---
// ========================================================
// ========================================================
// --- 页面 2: 历史数据分析 (已对接数据库) ---
// ========================================================
// ========================================================
// --- 页面 2: 历史数据分析 (已修复文件锁问题) ---
// ========================================================
// 替换 mainwindow.cpp 中的 createHistoryPage 函数
    // 替换 mainwindow.cpp 中的 createHistoryPage 函数

QWidget* MainWindow::createHistoryPage()
{
        QWidget *page = new QWidget;
        QVBoxLayout *mainLayout = new QVBoxLayout(page);
        mainLayout->setContentsMargins(30, 30, 30, 30);
        mainLayout->setSpacing(20);

        // --- 1. 顶部控制栏 ---
        QHBoxLayout *topBar = new QHBoxLayout;
        QLabel *title = new QLabel("历史趋势分析");
        title->setObjectName("PageTitle");

        // 节点选择下拉框
        QComboBox *comboId = new QComboBox;
        comboId->setFixedSize(140, 32);

        // 填充数据 (启动时 m_nodeData 可能为空，加个提示)
        if (m_nodeData.isEmpty()) {
            comboId->addItem("等待数据...");
        } else {
            for(auto node : m_nodeData) {
                comboId->addItem(node.id);
            }
        }

        // 时间范围下拉框
        QComboBox *comboTime = new QComboBox;
        comboTime->addItems({"最近50条", "最近24小时", "全部记录"});
        comboTime->setFixedSize(120, 32);

        QPushButton *btnExport = new QPushButton("📥 导出报表");
        btnExport->setObjectName("BtnExport");
        btnExport->setFixedSize(100, 32);
        btnExport->setCursor(Qt::PointingHandCursor);

        topBar->addWidget(title);
        topBar->addStretch();
        topBar->addWidget(new QLabel("选择节点:"));
        topBar->addWidget(comboId);
        topBar->addSpacing(10);
        topBar->addWidget(new QLabel("时间范围:"));
        topBar->addWidget(comboTime);
        topBar->addSpacing(10);
        topBar->addWidget(btnExport);
        mainLayout->addLayout(topBar);

        // --- 2. 主体内容 ---
        QHBoxLayout *contentLayout = new QHBoxLayout;
        contentLayout->setSpacing(20);

        // === 左侧图表 (折线图) ===
        QChart *chartMain = new QChart();
        chartMain->setBackgroundVisible(false);
        chartMain->setTitle("温控性能综合曲线 (温度 vs 阀门模拟)");
        chartMain->legend()->setAlignment(Qt::AlignTop);

        // 温度曲线
        QSplineSeries *seriesTempH = new QSplineSeries();
        seriesTempH->setName("温度 (°C)");
        QPen penTemp(QColor("#40a9ff"));
        penTemp.setWidth(3);
        seriesTempH->setPen(penTemp);

        // 阀门曲线
        QSplineSeries *seriesValveH = new QSplineSeries();
        seriesValveH->setName("阀门开度 (%)");
        QPen penValve(QColor("#9254de"));
        penValve.setWidth(3);
        penValve.setStyle(Qt::DotLine);
        seriesValveH->setPen(penValve);

        chartMain->addSeries(seriesTempH);
        chartMain->addSeries(seriesValveH);

        // 坐标轴
        QValueAxis *axisX = new QValueAxis;
        axisX->setTitleText("Time Points");
        axisX->setLabelFormat("%d");
        axisX->setTickCount(10);

        QValueAxis *axisYLeft = new QValueAxis;
        axisYLeft->setRange(-25, -10);
        axisYLeft->setTitleText("温度 (°C)");
        axisYLeft->setLinePenColor(QColor("#40a9ff"));

        QValueAxis *axisYRight = new QValueAxis;
        axisYRight->setRange(0, 100);
        axisYRight->setTitleText("阀门 (%)");
        axisYRight->setLinePenColor(QColor("#9254de"));

        chartMain->addAxis(axisX, Qt::AlignBottom);
        chartMain->addAxis(axisYLeft, Qt::AlignLeft);
        chartMain->addAxis(axisYRight, Qt::AlignRight);

        seriesTempH->attachAxis(axisX);
        seriesTempH->attachAxis(axisYLeft);
        seriesValveH->attachAxis(axisX);
        seriesValveH->attachAxis(axisYRight);

        // === 核心逻辑：下拉框切换时读取历史数据 ===
        // 使用 lambda 表达式捕获指针，安全读取 DB
        connect(comboId, &QComboBox::currentTextChanged, [this, seriesTempH, seriesValveH, axisX](const QString &text){
            // 如果是占位符，直接跳过
            if(text == "等待数据...") return;

            int nodeId = text.right(3).toInt(); // 解析 ID
            seriesTempH->clear();
            seriesValveH->clear();

            // 1. 定义路径 (使用独立的临时文件，避免冲突)
            QString sourcePath = "C:/Users/User/Desktop/sync_db/sensor_data.db"; // 请确认路径正确
            QString tempHistoryPath = QDir::tempPath() + "/history_view_temp.db";

            // 2. 拷贝数据库
            if (QFile::exists(sourcePath)) {
                if (QFile::exists(tempHistoryPath)) QFile::remove(tempHistoryPath);
                QFile::copy(sourcePath, tempHistoryPath);
            } else {
                return;
            }

            // 3. 读取数据
            {
                QSqlDatabase dbHistory = QSqlDatabase::addDatabase("QSQLITE", "qt_history_temp");
                dbHistory.setDatabaseName(tempHistoryPath);

                if (dbHistory.open()) {
                    QSqlQuery query(dbHistory);
                    // 查询该节点最近 50 条记录
                    query.prepare("SELECT temperature FROM sensor_data WHERE node_id = :id ORDER BY id DESC LIMIT 50");
                    query.bindValue(":id", nodeId);

                    QVector<double> vals;
                    if(query.exec()) {
                        while(query.next()) vals.append(query.value(0).toDouble());
                    }

                    // 倒序插入，因为查出来的是 DESC
                    for(int i=0; i<vals.size(); i++) {
                        double t = vals[vals.size()-1-i];
                        seriesTempH->append(i, t);
                        // 模拟阀门开度 (基于温度的假数据，展示效果用)
                        double simulatedValve = 45 + (t + 18) * 8;
                        if(simulatedValve > 100) simulatedValve = 100;
                        if(simulatedValve < 0) simulatedValve = 0;
                        seriesValveH->append(i, simulatedValve);
                    }

                    // 调整 X 轴范围
                    if(vals.size() > 0) axisX->setRange(0, vals.size()-1);
                }
                dbHistory.close();
            }
            QSqlDatabase::removeDatabase("qt_history_temp"); // 移除连接
        });

        // 创建 ChartView
        chartHistoryMain = new QChartView(chartMain); // 使用成员变量
        chartHistoryMain->setRenderHint(QPainter::Antialiasing);
        chartHistoryMain->setObjectName("ChartBox");
        contentLayout->addWidget(chartHistoryMain, 2);

        // === 右侧饼图和表格 ===
        QVBoxLayout *rightPanel = new QVBoxLayout;
        rightPanel->setSpacing(20);

        QChart *chartP = new QChart();
        chartP->setBackgroundVisible(false);
        chartP->setTitle("全船过热度分布");
        chartP->setTitleBrush(Qt::white);

        QPieSeries *pieSeries = new QPieSeries();
        pieSeries->setHoleSize(0.45);
        pieSeries->append("过冷区", 15)->setColor(QColor("#40a9ff"));
        pieSeries->append("最佳区", 65)->setColor(QColor("#52c41a"));
        pieSeries->append("过热区", 20)->setColor(QColor("#ff4d4f"));

        // 设置标签可见
        for(auto slice : pieSeries->slices()) slice->setLabelVisible(true);

        chartP->addSeries(pieSeries);
        chartP->legend()->setAlignment(Qt::AlignBottom);
        chartP->legend()->setLabelColor(Qt::white);

        chartPie = new QChartView(chartP); // 使用成员变量
        chartPie->setRenderHint(QPainter::Antialiasing);
        chartPie->setObjectName("ChartBox");
        rightPanel->addWidget(chartPie, 1);

        // 简单的统计表格
        QTableWidget *tableStats = new QTableWidget(5, 2);
        tableStats->setHorizontalHeaderLabels({"统计项", "数值"});
        tableStats->verticalHeader()->setVisible(false);
        tableStats->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        tableStats->setAlternatingRowColors(true);

        // 填入一些假数据占位
        tableStats->setItem(0,0, new QTableWidgetItem("最高温度")); tableStats->setItem(0,1, new QTableWidgetItem("-12.5°C"));
        tableStats->setItem(1,0, new QTableWidgetItem("最低温度")); tableStats->setItem(1,1, new QTableWidgetItem("-22.1°C"));
        tableStats->setItem(2,0, new QTableWidgetItem("平均温差")); tableStats->setItem(2,1, new QTableWidgetItem("1.2 K"));

        // 样式优化
        tableStats->setStyleSheet("QTableWidget { background-color: #263345; border: none; } QHeaderView::section { background-color: #1f2a3a; color: white; }");

        rightPanel->addWidget(tableStats, 1);
        contentLayout->addLayout(rightPanel, 1);
        mainLayout->addLayout(contentLayout);

        return page;
}

// --- 页面 3: LoRa网关拓扑 ---
QWidget* MainWindow::createTopologyPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(30, 30, 30, 30);
    QLabel *title = new QLabel("🕸️ LoRaMesh 网络拓扑结构");
    title->setObjectName("PageTitle");
    layout->addWidget(title);

    QGraphicsScene *scene = new QGraphicsScene();
    QGraphicsView *view = new QGraphicsView(scene);
    view->setRenderHint(QPainter::Antialiasing);
    view->setObjectName("TopologyView");

    QGraphicsEllipseItem *gateway = scene->addEllipse(-40, -40, 80, 80, QPen(Qt::NoPen), QBrush(QColor("#1890ff")));
    QGraphicsTextItem *gwText = scene->addText("Master\nGateway");
    gwText->setPos(-30, -35);
    gwText->setDefaultTextColor(Qt::white);

    int radius = 250;
    for(int i=0; i<16; i++) {
        double angle = 2 * 3.14159 * i / 16;
        double x = radius * cos(angle);
        double y = radius * sin(angle);
        scene->addLine(0, 0, x, y, QPen(QColor("#888"), 1, Qt::DashLine));
        scene->addEllipse(x-15, y-15, 30, 30, QPen(Qt::NoPen), QBrush(QColor("#52c41a")));
        QGraphicsTextItem *txt = scene->addText(QString("N%1").arg(i+1));
        txt->setPos(x-12, y-10);
    }
    layout->addWidget(view);
    return page;
}

QWidget* MainWindow::createTopStatCard(QString title, QString value, QString icon) {
    QFrame *card = new QFrame;
    card->setObjectName("StatCard");
    card->setFixedHeight(100);
    QHBoxLayout *l = new QHBoxLayout(card);
    QVBoxLayout *vl = new QVBoxLayout;
    QLabel *t = new QLabel(title);
    t->setObjectName("CardLabel");
    QLabel *v = new QLabel(value);
    v->setObjectName("StatValue");
    if(title.contains("箱温")) lblAvgTemp = v;
    vl->addWidget(t);
    vl->addWidget(v);
    QLabel *ico = new QLabel(icon);
    ico->setStyleSheet("font-size: 30px; color: #1890ff;");
    l->addLayout(vl);
    l->addStretch();
    l->addWidget(ico);
    return card;
}


void MainWindow::updateSimulation()
{
    // 1. 定义路径
    // 请确保 sourceDbPath 指向您的 sync_db 目录下的 sensor_data.db
    QString sourceDbPath = "C:/Users/User/Desktop/sync_db/sensor_data.db";
    QString tempDbPath = QDir::tempPath() + "/view_copy.db";

    // 2. 安全拷贝
    if (!QFile::exists(sourceDbPath)) return;
    // 如果存在旧副本，尝试删除
    if (QFile::exists(tempDbPath)) {
        if (!QFile::remove(tempDbPath)) return; // 如果删不掉(极少情况)，本次跳过
    }
    // 拷贝新副本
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
                    int nodeId = query.value("node_id").toInt();
                    double temp = query.value("last_temp").toDouble();
                    int rssi = query.value("last_rssi").toInt();

                    // --- 动态管理逻辑 ---

                    // A. 如果是新节点 (Map里还没有)，则创建新卡片
                    if (!m_nodeCards.contains(nodeId)) {

                        // 1. 创建数据对象
                        NodeData d;
                        d.id = QString("CNTR-2023%1").arg(nodeId, 3, 10, QChar('0'));
                        d.temp = temp;
                        d.rssi = rssi;
                        // 模拟其他值
                        d.pressure = 0.3 + (temp + 20) * 0.05;
                        d.valve = 45;
                        d.superheat = 5.0;
                        d.pidRunning = true;

                        m_nodeData.insert(nodeId, d);

                        // 2. 创建 UI 卡片
                        ContainerCard *card = new ContainerCard(d.id);
                        // 连接点击信号
                        connect(card, &ContainerCard::clicked, this, &MainWindow::onCardClicked);

                        // 3. 添加到网格布局
                        // 自动计算行列位置 (每行4个)
                        int count = m_nodeCards.size();
                        int row = count / 4;
                        int col = count % 4;
                        if(gridContainer) {
                            gridContainer->addWidget(card, row, col);
                        }

                        m_nodeCards.insert(nodeId, card);

                        // 如果是第一个节点，强制刷新一下样式以免错位
                        if(m_nodeCards.size() == 1) updateStyle();
                    }

                    // B. 更新数据 (无论是新卡片还是老卡片)
                    if (m_nodeCards.contains(nodeId)) {
                        // 更新缓存数据
                        m_nodeData[nodeId].temp = temp;
                        m_nodeData[nodeId].rssi = rssi;
                        m_nodeData[nodeId].pressure = 0.3 + (temp + 20) * 0.05; // 动态模拟压力

                        // =========================================================
                        // === 【新增】智能告警逻辑 (Intelligent Alarm) ===
                        // =========================================================

                        // 1. 判断是否高温 (阈值 -15.0 度)
                        bool isHighTemp = (temp > -15.0);

                        // 2. 获取上一次的状态 (如果没有记录默认为 false/正常)
                        bool wasHighTemp = m_alarmState.value(nodeId, false);

                        // 3. 状态跳变检测 (从正常 -> 异常) 才记录日志，防止刷屏
                        if (isHighTemp && !wasHighTemp) {
                            // 触发报警日志 (Level 2 = 红色报警)
                            addSystemLog(m_nodeData[nodeId].id, "高温警报", QString::number(temp, 'f', 1) + "°C", 2);
                        }
                        // 4. 状态恢复检测 (从异常 -> 正常)
                        else if (!isHighTemp && wasHighTemp) {
                            // 记录恢复日志 (Level 0 = 绿色/普通)
                            addSystemLog(m_nodeData[nodeId].id, "温度恢复", "OK", 0);
                        }

                        // 5. 更新状态缓存
                        m_alarmState.insert(nodeId, isHighTemp);

                        // =========================================================

                        // 刷新 UI 卡片显示
                        m_nodeCards[nodeId]->updateData(
                            temp,
                            5.0, // 过热度暂无真实数据
                            rssi,
                            true, // 在线
                            true
                        );

                        // 广播给详情页 (如果详情页正好打开了这个 ID)
                        emit broadcastData(m_nodeData[nodeId].id, temp, m_nodeData[nodeId].pressure,
                                           5.0, 45, rssi);
                    }
                }
            }
            db.close();
        }
    }
    QSqlDatabase::removeDatabase("qt_temp_connection");

    // 4. 更新顶部平均温度
    double totalTemp = 0;
    int validCount = 0;
    // 使用迭代器遍历 QMap
    QMapIterator<int, NodeData> i(m_nodeData);
    while (i.hasNext()) {
        i.next();
        if(i.value().rssi > -200) { // 简单过滤有效数据
            totalTemp += i.value().temp;
            validCount++;
        }
    }

    if(lblAvgTemp && validCount > 0) {
        lblAvgTemp->setText(QString::number(totalTemp / validCount, 'f', 1) + "°C");
    }
}


void MainWindow::onNavButtonClicked(int id) { mainStack->setCurrentIndex(id); }
void MainWindow::onCardClicked(QString id) {
    ContainerDetailDialog dlg(id, this);

    // 连接 1: 广播数据 (已存在)
    connect(this, &MainWindow::broadcastData, &dlg, &ContainerDetailDialog::updateRealtimeData);

    // 【新增】连接 2: 详情页的操作日志 -> 主界面记录
    connect(&dlg, &ContainerDetailDialog::logOperation, this, &MainWindow::onControlLog);

    dlg.exec();
}
void MainWindow::toggleTheme() { isDarkMode = !isDarkMode; updateStyle(); btnTheme->setText(isDarkMode ? "🌙 夜间模式" : "☀️ 日间模式"); }

// ==========================================
// 核心：样式表 (增加了表格和图表容器样式)
// ==========================================
void MainWindow::updateStyle()
{
    QString bgColor, sideColor, contentColor, cardColor, textColor, borderColor, titleColor, tableHeaderBg, tableHover;

    if(isDarkMode) {
        bgColor = "#0d1117"; sideColor = "#161b22"; contentColor = "#0d1117";
        cardColor = "#161b22"; borderColor = "#30363d"; textColor = "#c9d1d9";
        titleColor = "#ffffff"; tableHeaderBg = "#21262d"; tableHover = "#30363d";
    } else {
        bgColor = "#f0f2f5"; sideColor = "#ffffff"; contentColor = "#f0f2f5";
        cardColor = "#ffffff"; borderColor = "#d9d9d9"; textColor = "#595959";
        titleColor = "#000000"; tableHeaderBg = "#fafafa"; tableHover = "#f5f5f5";
    }

    QString qss = QString(R"(
        QMainWindow { background-color: %1; }
        QWidget { font-family: "Segoe UI", "Microsoft YaHei"; }
        #Sidebar { background-color: %2; border-right: 1px solid %5; }
        #AppLogo { font-size: 20px; font-weight: bold; color: #1890ff; }
        #UserInfo { color: #888; padding-left: 20px; font-size: 12px; }
        #SideBtn { border: none; background: transparent; color: %6; text-align: left; padding: 15px 20px; font-size: 14px; }
        #SideBtn:checked { background-color: %4; color: #1890ff; border-left: 4px solid #1890ff; font-weight: bold; }
        #SideBtn:hover { background-color: rgba(128,128,128, 0.1); }
        #ThemeBtn { border: 1px solid %5; border-radius: 15px; background: transparent; color: %6; margin: 0 20px; padding: 5px; }
        #PageTitle { font-size: 20px; font-weight: bold; color: %7; margin-bottom: 10px; }
        #BadgeLabel { background-color: %4; color: #52c41a; padding: 5px 15px; border-radius: 14px; border: 1px solid %5; }
        #StatCard { background-color: %4; border-radius: 8px; border: 1px solid %5; }
        #StatValue { font-size: 24px; font-weight: bold; color: %7; }
        #CardLabel { font-size: 12px; color: #888; }

        #ContainerCard { background-color: %4; border-radius: 6px; border: 1px solid %5; }
        #ContainerCard[urgency="normal"] { border: 1px solid #52c41a; }
        #ContainerCard[urgency="warning"] { border: 2px solid #faad14; }
        #ContainerCard[urgency="alarm"] { border: 2px solid #ff4d4f; }

        #CardID { background-color: rgba(128,128,128, 0.1); color: #888; border-radius: 4px; padding: 2px; }
        #CardSignal { color: #faad14; font-weight: bold; }
        #CardStatus { color: #888; font-size: 12px; }
        #CardTempRed { color: #ff4d4f; font-size: 26px; font-weight: bold; }
        #CardTempGreen { color: #52c41a; font-size: 26px; font-weight: bold; }
        #CardHeatGreen { color: #52c41a; font-size: 14px; font-weight: bold; }

        QScrollArea { border: none; background: transparent; }
        #GridWidget { background: transparent; }
        #TopologyView { border: 1px solid %5; background-color: %4; border-radius: 8px; }

        /* --- 新增：历史页专用样式 --- */
        #ChartBox { background-color: %4; border: 1px solid %5; border-radius: 8px; }
        #BtnExport { background-color: #52c41a; color: white; border: none; border-radius: 4px; font-weight: bold; }
        #BtnExport:hover { background-color: #73d13d; }

        /* 下拉框样式 */
        QComboBox { background-color: %4; border: 1px solid %5; border-radius: 4px; padding: 5px; color: %6; }
        QComboBox::drop-down { border: none; }
        QComboBox QAbstractItemView { background-color: %4; color: %6; selection-background-color: #1890ff; }

        /* 表格样式 */
        #EventTable { background-color: transparent; border: none; color: %6; gridline-color: %5; }
        #EventTable::item { padding: 5px; }
        #EventTable::item:selected { background-color: rgba(24, 144, 255, 0.2); }
        QHeaderView::section { background-color: %8; color: %6; padding: 8px; border: none; font-weight: bold; }
    )")
    .arg(bgColor, sideColor, contentColor, cardColor, borderColor, textColor, titleColor, tableHeaderBg);

    this->setStyleSheet(qss);

    // 更新 Charts 的主题
    QChart::ChartTheme theme = isDarkMode ? QChart::ChartThemeDark : QChart::ChartThemeLight;
    QColor titleBrush = isDarkMode ? Qt::white : Qt::black;

    if(chartHistoryMain) { chartHistoryMain->chart()->setTheme(theme); chartHistoryMain->chart()->setTitleBrush(titleBrush); }
    if(chartPie) { chartPie->chart()->setTheme(theme); chartPie->chart()->setTitleBrush(titleBrush); }
}

// 接收详情页的操作日志槽函数
void MainWindow::onControlLog(QString nodeId, QString action, QString result)
{
    // 比如：nodeId="CNTR-2023009", action="强制除霜", result="指令已送达"
    addSystemLog(nodeId, action, result, 0); // 0 代表普通操作日志
}

// 核心日志函数
void MainWindow::addSystemLog(QString nodeId, QString event, QString value, int level)
{
    // 【关键】严格检查指针是否有效
        if (tableEvents == nullptr) {
            qDebug() << "Error: tableEvents is NULL! Log skipped:" << event;
            return;
        }

    // 1. 获取当前时间
    QString timeStr = QDateTime::currentDateTime().toString("HH:mm:ss");

    // 2. 插入新行到最前面 (第0行)
    tableEvents->insertRow(0);

    // 3. 创建单元格
    QTableWidgetItem *itemTime = new QTableWidgetItem(timeStr);
    QTableWidgetItem *itemEvent = new QTableWidgetItem(event + " [" + nodeId.right(3) + "]"); // 显示如: 除霜 [009]
    QTableWidgetItem *itemValue = new QTableWidgetItem(value);

    // 4. 居中对齐
    itemTime->setTextAlignment(Qt::AlignCenter);
    itemEvent->setTextAlignment(Qt::AlignCenter);
    itemValue->setTextAlignment(Qt::AlignCenter);

    // 5. 设置颜色 (根据 level)
    QColor textColor;
    if (level == 0) textColor = isDarkMode ? QColor("#c9d1d9") : QColor("#333"); // 普通
    else if (level == 1) textColor = QColor("#faad14"); // 警告(橙)
    else if (level == 2) textColor = QColor("#ff4d4f"); // 报警(红)

    itemTime->setForeground(textColor);
    itemEvent->setForeground(textColor);
    itemValue->setForeground(textColor);

    // 6. 填入表格
    tableEvents->setItem(0, 0, itemTime);
    tableEvents->setItem(0, 1, itemEvent);
    tableEvents->setItem(0, 2, itemValue);

    // 7. 保持表格行数不超过 50 行，避免内存无限增加
    if (tableEvents->rowCount() > 50) {
        tableEvents->removeRow(50);
    }
}

