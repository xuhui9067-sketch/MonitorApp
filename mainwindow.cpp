#include "mainwindow.h"
#include "databasemanager.h"
#include "ui_mainwindow.h"
#include <QHeaderView>
#include <QFile>
#include <QDir>
#include <QCoreApplication>
#include <QDebug>


// 构造函数
MainWindow::MainWindow(QWidget *parent): QMainWindow(parent), ui(new Ui::MainWindow)
{
    // 加载UI界面
    ui->setupUi(this);

    // 设置窗口标题
    setWindowTitle("监控中心平台");

    // 加载外部 QSS 样式表
    loadStyleSheet("style.qss");

    // 添加日志
    ui->systemLogWidget->addItem("[System] 平台初始化完成...");

    // 将四个摄像头添加进vector容器中
    videoMonitors.push_back(ui->monitorLeftUpon);
    videoMonitors.push_back(ui->monitorRightUpon);
    videoMonitors.push_back(ui->monitorLeftDown);
    videoMonitors.push_back(ui->monitorRightDown);

    // 遍历四个监控画面控件
    for (auto monitor : videoMonitors)
    {
        // 设置初始文字，表示尚未接收到视频信号
        monitor->setText("[SIGNAL LOST]");

        // 设置大小策略为“忽略”
        monitor->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);

        // 设置文字内容居中对齐
        monitor->setAlignment(Qt::AlignCenter);
    }

    // 初始化数据库
    setupDatabase();

    // 设置每个摄像头
    for (int i = 0; i < 4; ++i)
    {
        // 为不同通道分配不同的视频源
        QString videoSource;
        if (i == 0) videoSource = "0";
        else if (i == 1) videoSource = "D:/QMLProject/Project/MonitorApp/test1.mp4";
        else if (i == 2) videoSource = "D:/QMLProject/Project/MonitorApp/test2.mp4";
        else if (i == 3) videoSource = "D:/QMLProject/Project/MonitorApp/test3.avi";

        // 在堆上创建 CameraWorkerThread 对象
        CameraWorkerThread* thread = new CameraWorkerThread(i, videoSource, this);

        // 存入线程指针容器中
        m_threads.push_back(thread);

        // 连接信号槽：实时更新视频画面
        connect(thread, &CameraWorkerThread::frameReady, this, &MainWindow::handleFrameReady);

        // 连接信号槽：处理入侵报警
        connect(thread, &CameraWorkerThread::intrusionDetected, this, &MainWindow::handleIntrusionDetected);

        // 启动线程
        thread->start();
    }

    // 添加日志
    ui->systemLogWidget->addItem("[System] 四路摄像头启动成功");
}

// 析构函数
MainWindow::~MainWindow()
{
    // 遍历每一个工作线程指针
    for (auto thread : m_threads)
    {
        // 若线程还在运行
        if (thread->isRunning())
        {
            // 线程停止
            thread->stop();

            // 等待线程退出
            thread->wait();
        }
    }

    // 释放ui对象
    delete ui;
}

// 初始化数据库
void MainWindow::setupDatabase()
{
    // 初始化数据库，删除旧数据并创建表结构
    DatabaseManager::instance().initDb();

    // 指定模型关联的数据表
    dbModel = new QSqlTableModel(this);
    dbModel->setTable("alerts");

    // 设置表格列标题
    dbModel->setHeaderData(0, Qt::Horizontal, "ID");
    dbModel->setHeaderData(1, Qt::Horizontal, "告警时间");
    dbModel->setHeaderData(2, Qt::Horizontal, "监控源");
    dbModel->setHeaderData(3, Qt::Horizontal, "详情描述");
    dbModel->setHeaderData(4, Qt::Horizontal, "抓拍图路径");

    // 从表中读取所有数据，填充到模型
    dbModel->select();

    // 将模型与表格视图控件关联
    ui->tableView->setModel(dbModel);

    // 隐藏表格最左侧的行号列（垂直表头）
    ui->tableView->verticalHeader()->setVisible(false);

    // 设置表格的选择行为为选中整行
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);

    // 禁止用户编辑表格内容
    ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);

    // 设置每一列的水平尺寸调整模式
    ui->tableView->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    ui->tableView->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    ui->tableView->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    ui->tableView->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    ui->tableView->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
}

// 读取并应用 QSS 文件
void MainWindow::loadStyleSheet(const QString& sheetName)
{
    // 获取 QSS 文件路径
    QString qssPath = QCoreApplication::applicationDirPath() + QDir::separator() + sheetName;

    // 打开文件
    QFile file(qssPath);
    if (file.open(QFile::ReadOnly))
    {
        // 读取整个文件内容
        QString styleSheet = QLatin1String(file.readAll());

        // 应用样式
        this->setStyleSheet(styleSheet);

        // 关闭文件
        file.close();
    }

    // 打开失败，输出警告信息
    else qWarning() << "加载样式表失败，确认文件地址:" << qssPath;
}

// 处理工作线程传来的帧图像
void MainWindow::handleFrameReady(int channelId, const QImage& image)
{
    // 根据通道ID找到对应的QLabel
    if (channelId >= 0 && channelId < (int)videoMonitors.size())
    {
        // 获取当前通道对应的 QLabel 指针
        QLabel* monitor = videoMonitors[channelId];

        // 将 QImage 转换为 QPixmap
        QPixmap originalPixmap = QPixmap::fromImage(image);

        // 对 QPixmap 进行缩放
        QPixmap scaledPixmap = originalPixmap.scaled(monitor->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);

        // 将缩放后的图片设置到 QLabel 上显示
        monitor->setPixmap(scaledPixmap);
    }
}

//处理入侵检测事件
void MainWindow::handleIntrusionDetected(int channelId, const QString& timestamp, const QString& snapshotPath)
{
    // 构造告警消息字符串
    QString alertMsg = QString("侦测到动态入侵目标! (信号源: CAM 0%1)").arg(channelId + 1);

    // 构造完整的日志条目：包含时间戳、告警消息、抓拍图片路径
    QString logMsg = QString("[%1] ⚠️ 警告: %2 [已生成抓拍: %3]").arg(timestamp, alertMsg, snapshotPath);

    // 在系统日志列表控件中添加一行日志
    ui->systemLogWidget->addItem(logMsg);

    // 自动滚动到底部，让用户立即看到最新报警
    ui->systemLogWidget->scrollToBottom();

    // 调用数据库管理器的插入方法，将告警记录写入数据库
    DatabaseManager::instance().insertAlert(channelId + 1, timestamp, alertMsg, snapshotPath);

    // 刷新表格模型，重新从数据库读取所有记录
    dbModel->select();

    // 将表格视图滚动到底部，显示最新一条告警
    ui->tableView->scrollToBottom();
}
