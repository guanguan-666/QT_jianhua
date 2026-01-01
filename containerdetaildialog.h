#ifndef CONTAINERDETAILDIALOG_H
#define CONTAINERDETAILDIALOG_H

#include <QDialog>
#include <QLabel>
#include <QtCharts>

using namespace QtCharts;

class ContainerDetailDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ContainerDetailDialog(QString containerId, QWidget *parent = nullptr);

public slots:
    // 接收实时数据
    void updateRealtimeData(QString id, double temp, double pressure, double superheat, int valve, int rssi);

// 【新增】信号区域
signals:
    // 发送操作日志信号 (用于主界面记录：谁做了什么操作，结果如何)
    void logOperation(QString nodeId, QString action, QString result);

private slots:
    void onBtnSetClicked();   // 修改设定点
    void onBtnFrostClicked(); // 强制除霜
    void onBtnStopClicked();  // 紧急停机

private:
    void setupUI(QString id);
    void setupStyle();

    // 辅助函数：发送指令到数据库
    void sendCommandToDB(int cmdType, double val);

    QFrame* createDetailCard(QString title, QLabel* &valLabel, QString unit, QString colorHex);

    // 成员变量
    QLabel *valTemp;
    QLabel *valPress;
    QLabel *valSuperheat;
    QLabel *valValve;
    QLabel *valRssi;

    QChart *chart;
    QLineSeries *seriesTemp;
    QLineSeries *seriesSuperheat;

    // Y 轴成员变量 (用于自适应量程)
    QValueAxis *axisYTemp;
    QValueAxis *axisYSH;

    QString currentId; // 记录当前弹窗的ID
    int timeCounter;   // 曲线图的时间轴计数
};

#endif // CONTAINERDETAILDIALOG_H
