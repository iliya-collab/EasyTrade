#pragma once
#include "BybitWebSocket.hpp"

namespace Core::Tools
{

    class BybitWebSocketCreator
    {
    public:

        static BybitWebSocket* create(SocketType socketType, EnumHelpers::MarketType marketType, const Api& api, QObject* parent = nullptr)
        {
            auto newBybitWebSocket = new BybitWebSocket(socketType, marketType, parent);
            newBybitWebSocket->setId(EnumHelpers::marketTypeToApiString(marketType));
            newBybitWebSocket->init(api);
            return newBybitWebSocket;
        }

    };

}