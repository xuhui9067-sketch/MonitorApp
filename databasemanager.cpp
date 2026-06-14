#include "databasemanager.h"
#include <QDir>
#include <QFile>
#include <QCoreApplication>


// 构造函数
DatabaseManager& DatabaseManager::instance()
{
    // 声明一个静态局部变量
    static DatabaseManager instance;

    // 返回单例对象的引用
    return instance;
}

// 初始化数据库
bool DatabaseManager::initDb(const QString& dbName)
{
    // 目录存在，则删除该目录及其所有内容
    QDir snapshotDir("snapshots");
    if (snapshotDir.exists()) snapshotDir.removeRecursively();

    // 构造数据库文件的完整路径
    QString dbPath = QCoreApplication::applicationDirPath() + QDir::separator() + dbName;

    // 数据库文件存在，就删除该文件
    QFile dbFile(dbPath);
    if (dbFile.exists()) dbFile.remove();

    // 数据库已连接
    if (QSqlDatabase::contains("qt_sql_default_connection"))
    {
        // 获取连接对象
        m_db = QSqlDatabase::database("qt_sql_default_connection");
    }

    // 连接不存在，添加一个新的数据库连接
    else m_db = QSqlDatabase::addDatabase("QSQLITE");

    // 设置数据库连接的数据库文件名
    m_db.setDatabaseName(dbPath);

    // 打开数据库连接
    if (!m_db.open())
    {
        // 输出失败信息
        qCritical() << "数据库打开失败:" << m_db.lastError().text();
        return false;
    }

    // 建表
    QSqlQuery query;
    QString createTableQuery = R"(
        CREATE TABLE IF NOT EXISTS alerts (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            timestamp TEXT NOT NULL,
            channel INTEGER NOT NULL,
            message TEXT NOT NULL,
            snapshot_path TEXT
        )
    )";

    // 执行建表
    if (!query.exec(createTableQuery))
    {
        // 输出失败信息
        qCritical() << "创建告警表失败:" << query.lastError().text();
        return false;
    }

    qDebug() << "SQLite 数据库初始化与最新表结构构建成功";
    return true;
}

// 插入一条告警记录
bool DatabaseManager::insertAlert(int channelId, const QString& timestamp, const QString& message, const QString& snapshotPath)
{
    // 检查数据库连接是否打开
    if (!m_db.isOpen()) return false;

    // 预编译
    QSqlQuery query;
    query.prepare("INSERT INTO alerts (timestamp, channel, message, snapshot_path) VALUES (:timestamp, :channel, :message, :snapshot_path)");

    // 绑定数值到占位符
    query.bindValue(":timestamp", timestamp);
    query.bindValue(":channel", channelId);
    query.bindValue(":message", message);
    query.bindValue(":snapshot_path", snapshotPath);

    // 执行准备好的插入语句
    if (!query.exec())
    {
        // 输出失败信息
        qWarning() << "插入告警记录失败:" << query.lastError().text();
        return false;
    }

    return true;
}
