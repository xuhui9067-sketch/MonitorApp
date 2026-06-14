#ifndef CAMERAWORKERTHREAD_H
#define CAMERAWORKERTHREAD_H

#include <QThread>
#include <QImage>
#include <QString>
#include <QMutex>
#include <opencv2/opencv.hpp>

class CameraWorkerThread : public QThread
{
    Q_OBJECT

public:
    explicit CameraWorkerThread(int channelId, const QString& sourcePath = "", QObject *parent = nullptr);
    ~CameraWorkerThread();

    // 停止线程
    void stop();

signals:
    // 处理完一帧
    void frameReady(int channelId, const QImage& image);

    // 检测到运动目标
    void intrusionDetected(int channelId, const QString& timestamp, const QString& snapshotPath);

protected:
    // 线程入口点
    void run() override;

private:
    // 通道索引
    int m_channelId;

    // 视频源路径
    QString m_sourcePath;

    // 停止标志
    bool m_stop;

    // 保护 m_stop 的互斥锁
    QMutex m_mutex;

    // 生成模拟动画帧
    cv::Mat generateSimulationFrame();
};

#endif // CAMERAWORKERTHREAD_H
