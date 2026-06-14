#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "cameraworkerthread.h"
#include <QMainWindow>
#include <QLabel>
#include <QSqlTableModel>
#include <vector>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // 处理接收到的帧图像
    void handleFrameReady(int channelId, const QImage& image);

    // 处理入侵检测事件
    void handleIntrusionDetected(int channelId, const QString& timestamp, const QString& snapshotPath);

private:
    // 初始化数据库
    void setupDatabase();

    // 加载 QSS 样式表
    void loadStyleSheet(const QString& sheetName);

    // UI界面
    Ui::MainWindow *ui;

    // 显示视频的QLabel指针
    std::vector<QLabel*> videoMonitors;

    // SQL表格模型
    QSqlTableModel* dbModel;

    // 摄像头工作线程
    std::vector<CameraWorkerThread*> m_threads;
};

#endif // MAINWINDOW_H
