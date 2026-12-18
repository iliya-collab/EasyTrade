#ifndef BASEMEDIATOR_HPP
#define BASEMEDIATOR_HPP
#include "Streamer/IStreamer.hpp"
#include "Streamer/StreamerSignals.hpp"
#include "Service/ServiceSignals.hpp"
#include "BaseMediatorSignals.hpp"

namespace Core {

class BaseMediator : public BaseMediatorSignals
{
    Q_OBJECT
public:

    explicit BaseMediator(QObject* parent = nullptr);
    virtual ~BaseMediator();

signals:

    void downloadProgress(qint64 bytesReceived, qint64 bytesTotal);
    void streamerStarted(const QString& id);
    void streamerStopped(const QString& id);
    void pingMeasured(const QString& id, qint64 pingMs);

protected:

    void bindStreamer(Streamer::StreamerSignals* s);
    void bindService(Service::ServiceSignals* s);
};

}

#endif // BASEMEDIATOR_HPP
