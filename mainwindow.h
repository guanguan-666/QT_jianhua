#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGridLayout>
#include <QTimer>
#include <QScrollArea>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QButtonGroup>
#include <QTableWidget>
#include <QHeaderView>
#include <QComboBox>
#include <QtCharts>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsItem>
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <qmath.h>
#include <QVector>
#include <QMap>
#include "containercard.h"
#include "containerdetaildialog.h"
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlQuery>
#include <QtSql/QSqlError>

// 【新增】引入柱状图相关类
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QBarCategoryAxis>

using namespace QtCharts;

// =========================================================
// 【新增】定义集装箱工作模式枚举
// =========================================================
enum ContainerMode {
    MODE_FROZEN = 0, // 🥶 冷冻 (默认)
    MODE_CHILLED,    // 🍎 冷藏
    MODE_CUSTOM      // 🔧 自定义
};

// =========================================================
// 数据结构 (升级：加入独立阈值配置)
// =========================================================
struct NodeData {
    QString id;
    double temp;
    double superheat;
    double pressure;
    int valve;
    int rssi;
    bool pidRunning;

    // --- 【新增】每个箱子独立的配置 ---
    ContainerMode mode = MODE_FROZEN; // 默认为冷冻模式
    double limitHigh = -15.0;         // 默认高温报警线 (冷冻: -15)
    double limitLow = -50.0;          // 默认低温报警线
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

signals:
    void broadcastData(QString id, double temp, double pressure, double superheat, int valve, int rssi);

private slots:
    void updateSimulation();
    void onNavButtonClicked(int id);
    void toggleTheme();
    void onCardClicked(QString id);
    void onControlLog(QString nodeId, QString action, QString result);

private:

    // --- 拓扑图组件 ---
    QGraphicsScene *topoScene;
    QGraphicsView *topoView;
    double radarAngle;

    void updateTopology();

    void setupUI();
    void setupStyle();
    void updateStyle();

    void addSystemLog(QString nodeId, QString event, QString value, int level = 0);
    void syncRemoteDB();

    // --- 【新增】单个节点配置弹窗逻辑 ---
    void openNodeSettings(int nodeId);

    // 【新增】阈值控制控件 (历史页使用)
    QComboBox *m_comboStandard;      // 标准选择
    QDoubleSpinBox *m_spinTempHigh;  // 高温报警线
    QDoubleSpinBox *m_spinTempLow;   // 低温报警线

    QMap<int, bool> m_alarmState;

    // --- 页面创建函数 ---
    QWidget* createDashboardPage();
    QWidget* createHistoryPage();
    QWidget* createTopologyPage();
    QWidget* createLogPage();

    QTimer *timerData; // 原来的 timer 改名为 timerData (负责数据)
    QTimer *timerAnim; // 【新增】负责动画刷新

    QWidget* createTopStatCard(QString title, QString value, QString icon);

    // 历史页面的节点选择下拉框
    QComboBox *m_comboHistory;

    // --- 核心控件 ---
    QStackedWidget *mainStack;
    QButtonGroup *navGroup;
    QPushButton *btnTheme;

    // --- 仪表盘 ---
    QGridLayout *gridContainer;

    QMap<int, ContainerCard*> m_nodeCards;
    QMap<int, NodeData> m_nodeData;

    QLabel *lblAvgTemp;

    // --- 历史页组件 ---
    // 1. 图表对象
    QChartView *chartHistoryMain;
    QChart *m_historyChart;

    // 2. 曲线序列
    QSplineSeries *m_seriesTemp;
    QSplineSeries *m_seriesValve;

    // 3. 坐标轴
    QDateTimeAxis *m_axisTime;
    QValueAxis *m_axisTemp;

    // 4. 右侧统计图表
    // 视图容器
    QChartView *chartPie;

    // 切换控制
    QComboBox *m_comboChartType;

    // 饼图组件
    QChart *m_chartObjPie;
    QPieSeries *m_seriesPie;

    // 柱状图组件
    QChart *m_chartObjBar;
    QBarSeries *m_seriesBar;
    QBarSet *m_barSet;
    QBarCategoryAxis *m_axisBarX;
    QValueAxis *m_axisBarY;

    // 统计标签
    QLabel *m_lblStatMax;
    QLabel *m_lblStatMin;
    QLabel *m_lblStatAvg;

    void updateHistoryData(int nodeId, int timeIndex = 0);

    // --- 日志页组件 ---
    QTableWidget *tableEvents;

    QTimer *timer;
    bool isDarkMode;
};

#endif // MAINWINDOW_H
