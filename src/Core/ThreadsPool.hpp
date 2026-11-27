#ifndef THREADSPOOL_HPP
#define THREADSPOOL_HPP
#include <QThread>
#include <QMutex>
#include <QObject>
#include <QHash>
#include <functional>
#include <QString>
#include <QStringList>
#include <QPointer>

namespace Core
{

class ThreadsPool : public QObject
{
    Q_OBJECT
private:

    QHash<QString, QPointer<QThread>> m_pool;
    mutable QMutex m_mutex;

    explicit ThreadsPool(QObject *parent = nullptr);
    ~ThreadsPool() override;

    void cleanupThread(QThread* th);
    void cleanupThreadIfRemoved(const QString& name, QThread* th);
    void terminateAll();

public:

    static ThreadsPool& instance();

    ThreadsPool(const ThreadsPool&) = delete;
    ThreadsPool& operator=(const ThreadsPool&) = delete;

    bool createThread(const QString& name);
    bool startThread(const QString& name, QThread::Priority priority = QThread::InheritPriority);

    bool killThread(const QString& name);
    bool killAllThreads();
    bool killThreadWithWait(const QString& name, int timeoutMs = 5000);
    bool killAllThreadsWithWait(int timeoutMs = 5000);

    bool moveWorkerToThread(const QString& name, QObject* worker, bool deleteOnFinish = true);
    bool runTask(QObject* worker, std::function<void()> task);

    QThread* getThread(const QString& name) const;
    bool contains(const QString& name) const;
    bool isRunning(const QString& name) const;
    bool isFinished(const QString& name) const;
    int count() const;
    QStringList threadNames() const;

private slots:

    void onStarted();
    void onFinished();
    void onCloseApp();

signals:

    void started(const QString& name);
    void finished(const QString& name);
    void threadTimeout(const QString& name);

};

}


#endif // THREADSPOOL_HPP
