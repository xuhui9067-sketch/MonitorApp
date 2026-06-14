#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QString>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

class DatabaseManager
{
public:
    // 单例模式：获取唯一实例的静态方法
    static DatabaseManager& instance();

    // 初始化数据库
    bool initDb(const QString& dbName = "security_logs.db");

    // 插入告警记录，包含通道ID、时间戳、消息文本、抓拍图路径
    bool insertAlert(int channelId, const QString& time, const QString& message, const QString& path);

private:
    // 私有化构造、析构、拷贝构造、赋值运算符
    DatabaseManager() = default;
    ~DatabaseManager() = default;
    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    // 数据库连接对象
    QSqlDatabase m_db;
};

#endif // DATABASEMANAGER_H
