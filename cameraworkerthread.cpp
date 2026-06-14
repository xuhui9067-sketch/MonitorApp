#include "cameraworkerthread.h"
#include <QDateTime>
#include <QDir>
#include <QDebug>


// 构造函数初始化列表
CameraWorkerThread::CameraWorkerThread(int channelId, const QString& sourcePath, QObject *parent)
    : QThread(parent), m_channelId(channelId), m_sourcePath(sourcePath), m_stop(false) {}

// 析构函数
CameraWorkerThread::~CameraWorkerThread()
{
    // 设置停止标志
    stop();

    // 等待线程结束
    wait();
}

// 停止方法
void CameraWorkerThread::stop()
{
    // 互斥锁
    QMutexLocker locker(&m_mutex);

    // 设置停止标志
    m_stop = true;
}

// 子线程
void CameraWorkerThread::run()
{
    // 创建视频捕获对象
    cv::VideoCapture cap;

    // 模拟模式标志为false
    bool isSimulation = false;

    // 视频源为空
    if (m_sourcePath.isEmpty())
    {
        // 进入模拟模式
        isSimulation = true;
    }

    // 视频源不为空
    else
    {
        // 将地址转换为整数，以判断是否为摄像头索引
        bool isInt;
        int camIdx = m_sourcePath.toInt(&isInt);

        // 作为摄像头设备索引打开摄像头
        if (isInt) cap.open(camIdx);

        // 作为文件路径打开摄像头
        else cap.open(m_sourcePath.toLocal8Bit().constData());

        // 打开失败
        if (!cap.isOpened())
        {
            // 输出警告
            qWarning() << "CAM" << m_channelId + 1 << "无法打开源，切入离线待机模式";

            // 切换为模拟模式
            isSimulation = true;
        }
    }

    // 运动检测器初始化
    cv::Ptr<cv::BackgroundSubtractorMOG2> mog2 = cv::createBackgroundSubtractorMOG2(500, 16, true);

    // frame存储当前帧，fgMask存储前景掩码
    cv::Mat frame, fgMask;

    // 流计数器，防止连续帧频繁触发报警和写硬盘
    int alertThrottle = 0;

    // 无限循环
    while (true)
    {
        // 检查停止标志
        {
            QMutexLocker locker(&m_mutex);

            // 若需要停止则跳出循环
            if (m_stop) break;
        }

        // 模拟模式
        if (isSimulation)
        {
            // 生成一帧模拟图像
            frame = generateSimulationFrame();

            // 睡眠33毫秒
            QThread::msleep(33);

            // 将cv::Mat的BGR格式转换为Qt的QImage格式
            QImage img(frame.data, frame.cols, frame.rows, (int)frame.step, QImage::Format_BGR888);

            // 发射帧就绪信号
            emit frameReady(m_channelId, img.copy());

            // 跳过本次循环继续
            continue;
        }

        // 真实模式
        else
        {
            // 从视频捕获对象读取一帧
            cap >> frame;

            // 空帧
            if (frame.empty())
            {
                // 将视频位置重置到开头
                cap.set(cv::CAP_PROP_POS_FRAMES, 0);

                // 跳过本次循环继续
                continue;
            }
        }

        // 调整大小
        cv::resize(frame, frame, cv::Size(640, 480));

        // 运动检测处理
        mog2->apply(frame, fgMask);

        // 结构元素（核）
        cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));

        // 形态学开运算，去除噪点和小区域
        cv::morphologyEx(fgMask, fgMask, cv::MORPH_OPEN, kernel);

        // 查找轮廓
        std::vector<std::vector<cv::Point>> contours;
        cv::findContours(fgMask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

        // 遍历每个轮廓
        bool hasIntrusion = false;
        for (const auto& contour : contours)
        {
            // 计算面积
            double area = cv::contourArea(contour);

            // 若面积大于1500像素，判定为入侵（运动物体）
            if (area > 1500)
            {
                // 设置入侵标志
                hasIntrusion = true;

                // 计算轮廓的外接矩形
                cv::Rect box = cv::boundingRect(contour);

                // 在原图上绘制红色矩形框
                cv::rectangle(frame, box, cv::Scalar(0, 0, 255), 2);
            }
        }

        // 检测到入侵
        if (hasIntrusion)
        {
            // 节流计数器自增
            alertThrottle++;

            // 每 45 帧（约 1.5 秒）触发一次报警
            if (alertThrottle % 45 == 0)
            {
                // 获取当前时间，两种格式
                QString currentTime = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
                QString timeForFile = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss_zzz");

                // 文件夹不存在则创建
                QDir dir;
                if (!dir.exists("snapshots")) dir.mkpath("snapshots");

                // 拼接抓拍图片保存路径
                QString snapshotPath = QString("snapshots/CAM%1_%2.jpg").arg(m_channelId + 1).arg(timeForFile);

                // 将带有红色追踪框的画面硬写入硬盘
                cv::imwrite(snapshotPath.toLocal8Bit().constData(), frame);

                // 发射入侵检测信号，传递通道ID、时间戳和抓拍路径
                emit intrusionDetected(m_channelId, currentTime, snapshotPath);
            }
        }

        // 将cv::Mat的BGR格式转换为Qt的QImage格式
        QImage img(frame.data, frame.cols, frame.rows, (int)frame.step, QImage::Format_BGR888);

        // 发射帧就绪信号
        emit frameReady(m_channelId, img.copy());
    }

    // 线程停止后，释放资源
    if (cap.isOpened()) cap.release();
}

// 模拟模式
cv::Mat CameraWorkerThread::generateSimulationFrame()
{
    // 创建 480x640 的纯黑背景
    cv::Mat scene = cv::Mat::zeros(480, 640, CV_8UC3);

    // 在画面正中央绘制 "NO SIGNAL" 警告字样
    cv::putText(scene, "NO SIGNAL", cv::Point(200, 230), cv::FONT_HERSHEY_DUPLEX, 1.2, cv::Scalar(0, 0, 255), 2);

    // 标注离线通道的ID
    QString camText = QString("CAM 0%1 OFFLINE").arg(m_channelId + 1);
    cv::putText(scene, camText.toStdString(), cv::Point(230, 280), cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(150, 150, 150), 2);

    // 返回画面
    return scene;
}
