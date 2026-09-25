/* Copyright (c) 2026 The reone project contributors */

#include "reone/net/transport.h"

#ifdef REONE_HAVE_GNS

#include <algorithm>
#include <cstdio>
#include <map>
#include <mutex>
#include <set>

#include <steam/isteamnetworkingutils.h>
#include <steam/steamnetworkingsockets.h>

#include "reone/system/logutil.h"

namespace reone {

namespace net {

namespace {

class GnsTransport;

std::mutex g_mutex;
std::vector<GnsTransport *> g_instances;
int g_initCount = 0;

void debugOutput(ESteamNetworkingSocketsDebugOutputType type, const char *message) {
    if (type <= k_ESteamNetworkingSocketsDebugOutputType_Warning) {
        warn(std::string("GNS: ") + message);
    } else {
        info(std::string("GNS: ") + message);
    }
}

bool acquireLibrary(std::string &error) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_initCount == 0) {
        SteamNetworkingErrMsg message;
        if (!GameNetworkingSockets_Init(nullptr, message)) {
            error = std::string("GameNetworkingSockets_Init failed: ") + message;
            return false;
        }
        SteamNetworkingUtils()->SetDebugOutputFunction(k_ESteamNetworkingSocketsDebugOutputType_Warning, debugOutput);
    }
    ++g_initCount;
    return true;
}

void releaseLibrary() {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (--g_initCount == 0) {
        GameNetworkingSockets_Kill();
    }
}

void onStatusChanged(SteamNetConnectionStatusChangedCallback_t *info);

class GnsTransport : public ITransport {
public:
    GnsTransport(bool host, int maxClients) :
        _host(host),
        _maxClients(maxClients) {
        _sockets = SteamNetworkingSockets();
        std::lock_guard<std::mutex> lock(g_mutex);
        g_instances.push_back(this);
    }

    ~GnsTransport() override {
        for (auto connection : _connections) {
            _sockets->CloseConnection(connection, 0, "shutdown", true);
        }
        if (_listen != k_HSteamListenSocket_Invalid) {
            _sockets->CloseListenSocket(_listen);
        }
        if (_pollGroup != k_HSteamNetPollGroup_Invalid) {
            _sockets->DestroyPollGroup(_pollGroup);
        }
        if (_outgoing != k_HSteamNetConnection_Invalid && !_connections.count(_outgoing)) {
            _sockets->CloseConnection(_outgoing, 0, "shutdown", false);
        }
        {
            std::lock_guard<std::mutex> lock(g_mutex);
            g_instances.erase(std::remove(g_instances.begin(), g_instances.end(), this), g_instances.end());
        }
        releaseLibrary();
    }

    bool listen(uint16_t port, std::string &error) {
        SteamNetworkingIPAddr address;
        address.Clear();
        address.m_port = port;
        SteamNetworkingConfigValue_t options[3];
        options[0].SetPtr(k_ESteamNetworkingConfig_Callback_ConnectionStatusChanged, reinterpret_cast<void *>(onStatusChanged));
        options[1].SetInt32(k_ESteamNetworkingConfig_TimeoutConnected, 30000);
        options[2].SetInt32(k_ESteamNetworkingConfig_TimeoutInitial, 15000);
        _listen = _sockets->CreateListenSocketIP(address, 3, options);
        if (_listen == k_HSteamListenSocket_Invalid) {
            error = "cannot listen on UDP port " + std::to_string(port);
            return false;
        }
        _pollGroup = _sockets->CreatePollGroup();
        if (_pollGroup == k_HSteamNetPollGroup_Invalid) {
            error = "cannot create a poll group";
            return false;
        }
        _description = "host on UDP port " + std::to_string(port);
        return true;
    }

    bool connect(const std::string &text, std::string &error) {
        SteamNetworkingIPAddr address;
        address.Clear();
        if (!address.ParseString(text.c_str()) || address.m_port == 0) {
            error = "not an ip:port address: " + text;
            return false;
        }
        SteamNetworkingConfigValue_t options[3];
        options[0].SetPtr(k_ESteamNetworkingConfig_Callback_ConnectionStatusChanged, reinterpret_cast<void *>(onStatusChanged));
        options[1].SetInt32(k_ESteamNetworkingConfig_TimeoutConnected, 30000);
        options[2].SetInt32(k_ESteamNetworkingConfig_TimeoutInitial, 15000);
        _outgoing = _sockets->ConnectByIPAddress(address, 3, options);
        if (_outgoing == k_HSteamNetConnection_Invalid) {
            error = "cannot connect to " + text;
            return false;
        }
        _description = "client of " + text;
        return true;
    }

    bool isHost() const override { return _host; }

    void poll(std::vector<TransportEvent> &events) override {
        _sockets->RunCallbacks();
        for (auto &event : _pending) {
            events.push_back(std::move(event));
        }
        _pending.clear();

        SteamNetworkingMessage_t *messages[64];
        for (;;) {
            int count = _host ? _sockets->ReceiveMessagesOnPollGroup(_pollGroup, messages, 64)
                              : (_connections.count(_outgoing) ? _sockets->ReceiveMessagesOnConnection(_outgoing, messages, 64) : 0);
            if (count <= 0) {
                break;
            }
            for (int i = 0; i < count; ++i) {
                auto *message = messages[i];
                TransportEvent event;
                event.type = TransportEventType::Message;
                event.connection = message->m_conn;
                auto *data = static_cast<const uint8_t *>(message->m_pData);
                event.data.assign(data, data + message->m_cbSize);
                _stats.bytesReceived += static_cast<uint64_t>(message->m_cbSize);
                ++_stats.messagesReceived;
                message->Release();
                if (_connections.count(event.connection)) {
                    events.push_back(std::move(event));
                }
            }
        }
    }

    bool send(ConnectionId connection, const std::vector<uint8_t> &data, SendMode mode) override {
        if (!_connections.count(connection)) {
            return false;
        }
        int flags = mode == SendMode::Reliable ? (k_nSteamNetworkingSend_Reliable | k_nSteamNetworkingSend_NoNagle)
                                               : k_nSteamNetworkingSend_UnreliableNoNagle;
        auto result = _sockets->SendMessageToConnection(connection, data.data(), static_cast<uint32>(data.size()), flags, nullptr);
        if (result != k_EResultOK) {
            return false;
        }
        _stats.bytesSent += data.size();
        ++_stats.messagesSent;
        return true;
    }

    void close(ConnectionId connection, const std::string &reason) override {
        if (!_connections.erase(connection)) {
            return;
        }
        // Linger so a final reject or bye still reaches the peer.
        _sockets->CloseConnection(connection, 0, reason.c_str(), true);
        TransportEvent event;
        event.type = TransportEventType::Disconnected;
        event.connection = connection;
        event.reason = reason;
        _pending.push_back(std::move(event));
    }

    TransportStats stats() const override { return _stats; }

    int pingMs(ConnectionId connection) const override {
        SteamNetConnectionRealTimeStatus_t status;
        if (_sockets->GetConnectionRealTimeStatus(connection, &status, 0, nullptr) != k_EResultOK) {
            return -1;
        }
        return status.m_nPing;
    }

    std::string describe() const override { return _description; }

    void handleStatus(SteamNetConnectionStatusChangedCallback_t *info) {
        bool mine = _host ? info->m_info.m_hListenSocket == _listen : info->m_hConn == _outgoing;
        if (!mine) {
            return;
        }
        auto connection = info->m_hConn;
        switch (info->m_info.m_eState) {
        case k_ESteamNetworkingConnectionState_Connecting:
            if (_host) {
                if (static_cast<int>(_connections.size()) >= _maxClients) {
                    _sockets->CloseConnection(connection, 0, "session full", false);
                    break;
                }
                if (_sockets->AcceptConnection(connection) != k_EResultOK ||
                    !_sockets->SetConnectionPollGroup(connection, _pollGroup)) {
                    _sockets->CloseConnection(connection, 0, "accept failed", false);
                }
            }
            break;
        case k_ESteamNetworkingConnectionState_Connected: {
            _connections.insert(connection);
            TransportEvent event;
            event.type = TransportEventType::Connected;
            event.connection = connection;
            char address[SteamNetworkingIPAddr::k_cchMaxString];
            info->m_info.m_addrRemote.ToString(address, sizeof(address), true);
            event.reason = address;
            _pending.push_back(std::move(event));
            break;
        }
        case k_ESteamNetworkingConnectionState_ClosedByPeer:
        case k_ESteamNetworkingConnectionState_ProblemDetectedLocally: {
            bool known = _connections.erase(connection) > 0;
            if (known || !_host) {
                TransportEvent event;
                event.type = TransportEventType::Disconnected;
                event.connection = connection;
                event.reason = info->m_info.m_szEndDebug;
                _pending.push_back(std::move(event));
            }
            _sockets->CloseConnection(connection, 0, nullptr, false);
            break;
        }
        default:
            break;
        }
    }

private:
    bool _host;
    int _maxClients;
    ISteamNetworkingSockets *_sockets {nullptr};
    HSteamListenSocket _listen {k_HSteamListenSocket_Invalid};
    HSteamNetPollGroup _pollGroup {k_HSteamNetPollGroup_Invalid};
    HSteamNetConnection _outgoing {k_HSteamNetConnection_Invalid};
    std::set<HSteamNetConnection> _connections;
    std::vector<TransportEvent> _pending;
    TransportStats _stats;
    std::string _description;
};

void onStatusChanged(SteamNetConnectionStatusChangedCallback_t *info) {
    // Callbacks run inside RunCallbacks on the polling thread, so the
    // instance list cannot change under us.
    for (auto *instance : g_instances) {
        instance->handleStatus(info);
    }
}

} // namespace

bool socketTransportAvailable() {
    return true;
}

std::unique_ptr<ITransport> createHostTransport(uint16_t port, int maxClients, std::string &error) {
    if (!acquireLibrary(error)) {
        return nullptr;
    }
    auto transport = std::make_unique<GnsTransport>(true, maxClients);
    if (!transport->listen(port, error)) {
        return nullptr;
    }
    return transport;
}

std::unique_ptr<ITransport> createClientTransport(const std::string &address, std::string &error) {
    if (!acquireLibrary(error)) {
        return nullptr;
    }
    auto transport = std::make_unique<GnsTransport>(false, 1);
    if (!transport->connect(address, error)) {
        return nullptr;
    }
    return transport;
}

} // namespace net

} // namespace reone

#else

namespace reone {

namespace net {

bool socketTransportAvailable() {
    return false;
}

std::unique_ptr<ITransport> createHostTransport(uint16_t, int, std::string &error) {
    error = "this build has no network transport (configure with REONE_NETWORK=ON and GameNetworkingSockets installed)";
    return nullptr;
}

std::unique_ptr<ITransport> createClientTransport(const std::string &, std::string &error) {
    error = "this build has no network transport (configure with REONE_NETWORK=ON and GameNetworkingSockets installed)";
    return nullptr;
}

} // namespace net

} // namespace reone

#endif
