#ifndef CONTAINERCARD_H
#define CONTAINERCARD_H

#include <QFrame>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMouseEvent> // 必须包含这个
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>

class ContainerCard : public QFrame
{
    Q_OBJECT

public:
    explicit ContainerCard(QString id, QWidget *parent = nullptr);

    // 数据更新函数
    void updateData(double temp, double sh, int rssi, bool isRunning, bool isNormal);

signals:
    // 点击整个卡片查看详情的信号
    void clicked(QString id);

    // 点击设置按钮的信号 (用于弹窗)
    void settingsClicked(int id);

protected:
    // 【核心修复】必须取消注释这一行，因为你的 cpp 文件里有这个函数的实现
    void mousePressEvent(QMouseEvent *event) override;

private:
    QString m_id;

    // UI 指针
    QLabel *lblTitle;
    QLabel *lblTemp;
    QLabel *lblSH;
    QLabel *lblStatus;

    // 设置按钮
    QPushButton *btnSettings;
};

#endif // CONTAINERCARD_H
