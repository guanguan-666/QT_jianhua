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
#include <QVector>
#include <QMap>
#include "containercard.h"
#include "containerdetaildialog.h"
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlQuery>
#include <QtSql/QSqlError>

using namespace QtCharts;

// 数据结构
struct NodeData {
    QString id;      // 显示字符串，如 "CNTR-2023009"
    double temp;
    double superheat;
    double pressure;
    int valve;
    int rssi;
    bool pidRunning;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

signals:
    // 广播信号：用于通知详情页更新数据
    void broadcastData(QString id, double temp, double pressure, double superheat, int valve, int rssi);

private slots:
    void updateSimulation(); // 核心刷新函数 (从数据库读取)
    void onNavButtonClicked(int id);
    void toggleTheme();
    void onCardClicked(QString id);
    // 接收详情页发来的操作日志
    void onControlLog(QString nodeId, QString action, QString result);

private:
    void setupUI();
    void setupStyle();
    void updateStyle();

    // 通用的写日志函数
    // level: 0=Info(绿色/普通), 1=Warning(橙色), 2=Error(红色)
    void addSystemLog(QString nodeId, QString event, QString value, int level = 0);

    // 记录每个节点的报警状态，防止一秒钟报一次警刷爆表格
    // Key: NodeID, Value: 是否正在报警状态
    QMap<int, bool> m_alarmState;

    QWidget* createDashboardPage();
    QWidget* createHistoryPage();
    QWidget* createTopologyPage();

    // 【新增】必须声明这个函数，否则 setupUI 里调用会报错
    QWidget* createLogPage();

    QWidget* createTopStatCard(QString title, QString value, QString icon);

    // --- 核心控件 ---
    QStackedWidget *mainStack;
    QButtonGroup *navGroup;
    QPushButton *btnTheme;

    // --- 仪表盘 ---
    QGridLayout *gridContainer;

    // 使用 Map 来动态管理节点，Key 是 NodeID (数字)
    QMap<int, ContainerCard*> m_nodeCards;
    QMap<int, NodeData> m_nodeData;

    QLabel *lblAvgTemp;

    // --- 历史页组件 ---
    QChartView *chartHistoryMain;
    QChartView *chartPie;
    QTableWidget *tableEvents;

    QTimer *timer;
    bool isDarkMode;

    // 【关键删除】 删除了 m_db 和 initDatabase，防止长期占用数据库文件导致同步脚本报错
    // QSqlDatabase m_db;
    // void initDatabase();
};

#endif // MAINWINDOW_H
