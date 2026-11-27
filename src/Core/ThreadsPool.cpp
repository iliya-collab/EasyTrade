#include <QDebug>
#include <QCoreApplication>
#include <QMetaObject>
#include <QElapsedTimer>
#include "ThreadsPool.hpp"

Core::ThreadsPool& Core::ThreadsPool::instance()
{
    static ThreadsPool inst;
    return inst;
}

Core::ThreadsPool::ThreadsPool(QObject *parent)
    : QObject{parent}
{
    if (auto app = QCoreApplication::instance())
    {
        moveToThread(app->thread());
        connect(app, &QCoreApplication::aboutToQuit, this, &ThreadsPool::onCloseApp);
    }
    else
        qWarning() << "ThreadsPool created before QCoreApplication: aboutToQuit not connected";
}

Core::ThreadsPool::~ThreadsPool()
{
    // if (!killAllThreadsWithWait(1000))
    //     terminateAll();
    killAllThreadsWithWait();
}

void Core::ThreadsPool::cleanupThread(QThread* th)
{
    const QString name = th ? th->objectName() : QString();

    if (th)
    {
        th->wait();
        th->deleteLater();
    }

    emit finished(name);
}

void Core::ThreadsPool::cleanupThreadIfRemoved(const QString& name, QThread *th)
{
    if (!th)
        return;
    {
        QMutexLocker locker(&m_mutex);
        auto it = m_pool.find(name);
        if (it == m_pool.end() || it->data() != th)
            return;
        m_pool.erase(it);
    }
    cleanupThread(th);
}

void Core::ThreadsPool::terminateAll()
{
    QList<QPointer<QThread>> ths;
    {
        QMutexLocker locker(&m_mutex);
        for (auto th : std::as_const(m_pool))
            if (th)
                ths << th;
    }

    for (auto th : std::as_const(ths))
    {
        if (th->isRunning())
        {
            qCritical() << "Force terminating" << th->objectName();
            th->terminate();
            th->wait();
        }
    }
}

bool Core::ThreadsPool::createThread(const QString &name)
{
    QMutexLocker locker(&m_mutex);
    if (m_pool.contains(name))
        return false;

    QThread* th = new QThread;
    th->moveToThread(this->thread());
    th->setObjectName(name);

    // connect(th, &QThread::started, this, &ThreadsPool::onStarted);
    // connect(th, &QThread::finished, this, &ThreadsPool::onFinished);

    connect(th, &QThread::started,  this, [this, name] { emit started(name); });
    connect(th, &QThread::finished, this, [this, name, th] { cleanupThreadIfRemoved(name, th); });

    m_pool.insert(name, th);

    return true;
}

bool Core::ThreadsPool::startThread(const QString &name, QThread::Priority priority)
{
    QMutexLocker locker(&m_mutex);
    auto it = m_pool.find(name);
    if (it == m_pool.end() || !it->data())
        return false;

    QThread* th = *it;
    if (th->isRunning() || th->isFinished())
        return false;

    th->start(priority);
    return true;
}

bool Core::ThreadsPool::killThread(const QString &name)
{
    QPointer<QThread> th;
    {
        QMutexLocker locker(&m_mutex);
        auto it = m_pool.find(name);
        if (it == m_pool.end())
            return false;
        th = *it;
    }

    if (!th)
        return false;

    if (th->isFinished())
    {
        cleanupThreadIfRemoved(name, th);
        return true;
    }

    if (!th->isRunning())
        th->start();

    th->requestInterruption();
    th->quit();

    return true;
}

bool Core::ThreadsPool::killThreadWithWait(const QString &name, int timeoutMs)
{
    QPointer<QThread> th;
    {
        QMutexLocker locker(&m_mutex);
        auto it = m_pool.find(name);
        if (it == m_pool.end())
            return true;
        th = *it;
    }

    if (th == QThread::currentThread())
    {
        qWarning() << "killThreadWithWait: cannot wait for current thread" << name;
        return false;
    }

    if (th && th->isRunning() && !th->isFinished())
    {
        th->requestInterruption();
        th->quit();

        if (!th->wait(timeoutMs))
        {
            qWarning() << "killThreadWithWait: timeout waiting for" << name;
            emit threadTimeout(name);
            return false;
        }
    }

    cleanupThreadIfRemoved(name, th);
    return true;
}

bool Core::ThreadsPool::killAllThreadsWithWait(int timeoutMs)
{
    QStringList names;
    QList<QPointer<QThread>> ths;
    {
        QMutexLocker locker(&m_mutex);
        for (auto it = m_pool.cbegin(); it != m_pool.cend(); ++it)
        {
            names << it.key();
            ths << it.value();
        }
    }

    for (auto& th : std::as_const(ths))
        if (th && th->isRunning())
        {
            th->requestInterruption();
            th->quit();
        }

    QElapsedTimer timer; timer.start();
    bool ok = true;
    for (int i = 0; i < ths.size(); ++i)
    {
        QThread* th = ths[i];

        if (!th)
            continue;

        if (th == QThread::currentThread())
        {
            ok = false;
            continue;
        }

        if (th->isRunning())
        {
            const int left = int(qMax<qint64>(0, timeoutMs - timer.elapsed()));
            if (!th->wait(left))
            {
                qWarning() << "timeout waiting for" << names[i];
                emit threadTimeout(names[i]);
                ok = false;
                continue;
            }
        }
        cleanupThreadIfRemoved(names[i], th);
    }
    return ok;
}

bool Core::ThreadsPool::moveWorkerToThread(const QString &name, QObject *worker, bool deleteOnFinish)
{
    if (!worker)
        return false;

    if (worker->parent() != nullptr)
    {
        qWarning() << "moveWorkerToThread: worker must not have a parent" << worker;
        return false;
    }

    if (worker->thread() != QThread::currentThread())
    {
        qWarning() << "moveWorkerToThread: must be called from the worker's current thread" << worker;
        return false;
    }

    QMutexLocker locker(&m_mutex);
    auto it = m_pool.constFind(name);
    if (it == m_pool.cend())
    {
        qWarning() << "moveWorkerToThread: thread not found" << name;
        return false;
    }

    QThread* th = *it;

    if (th->isFinished() || th->isInterruptionRequested())
    {
        qWarning() << "moveWorkerToThread: thread already finished" << name;
        return false;
    }

    auto old = qobject_cast<QThread*>(worker->thread());
    if (old && old != th)
        disconnect(old, &QThread::finished, worker, &QObject::deleteLater);

    worker->moveToThread(th);
    if (deleteOnFinish)
        connect(th, &QThread::finished, worker, &QObject::deleteLater);

    return true;
}

bool Core::ThreadsPool::runTask(QObject* worker, std::function<void ()> task)
{
    if (!worker || !task)
        return false;

    return QMetaObject::invokeMethod(worker, std::move(task), Qt::QueuedConnection);
}

QThread *Core::ThreadsPool::getThread(const QString &name) const
{
    QMutexLocker locker(&m_mutex);
    return m_pool.value(name, nullptr);
}

bool Core::ThreadsPool::contains(const QString &name) const
{
    QMutexLocker locker(&m_mutex);
    return m_pool.contains(name);
}

bool Core::ThreadsPool::isRunning(const QString &name) const
{
    QMutexLocker locker(&m_mutex);
    auto it = m_pool.constFind(name);
    return it != m_pool.cend() && *it && (*it)->isRunning();
}

bool Core::ThreadsPool::isFinished(const QString &name) const
{
    QMutexLocker locker(&m_mutex);
    auto it = m_pool.constFind(name);
    return it != m_pool.cend() && *it && (*it)->isFinished();
}

int Core::ThreadsPool::count() const
{
    QMutexLocker locker(&m_mutex);
    return m_pool.size();
}

QStringList Core::ThreadsPool::threadNames() const
{
    QMutexLocker locker(&m_mutex);
    return m_pool.keys();
}

bool Core::ThreadsPool::killAllThreads()
{
    QStringList names;
    {
        QMutexLocker locker(&m_mutex);
        names = m_pool.keys();
    }

    bool ok = true;
    for (const QString& name : std::as_const(names))
    {
        if (!killThread(name))
            ok = false;
    }
    return ok;
}

void Core::ThreadsPool::onStarted()
{
    QThread* th = qobject_cast<QThread*>(sender());

    if (!th)
        return;

    emit started(th->objectName());
}

void Core::ThreadsPool::onFinished()
{
    QThread* th = qobject_cast<QThread*>(sender());

    if (!th)
        return;

    const QString name = th->objectName();

    cleanupThreadIfRemoved(name, th);
}

void Core::ThreadsPool::onCloseApp()
{
    // if (!killAllThreadsWithWait())
    //     terminateAll();
    killAllThreadsWithWait();
}

