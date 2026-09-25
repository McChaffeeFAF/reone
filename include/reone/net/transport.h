/* Copyright (c) 2026 The reone project contributors */

#pragma once

#include <cstdint>
#include <deque>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace reone {

namespace net {

using ConnectionId = uint32_t;

enum class TransportEventType {
    Connected,
    Disconnected,
    Message
};

struct TransportEvent {
    TransportEventType type {TransportEventType::Message};
    ConnectionId connection {0};
    std::vector<uint8_t> data;
    std::string reason;
};

enum class SendMode {
    Reliable,  // ordered, retransmitted
    Unreliable // may drop; for state that the next message supersedes
};

struct TransportStats {
    uint64_t bytesSent {0};
    uint64_t bytesReceived {0};
    uint64_t messagesSent {0};
    uint64_t messagesReceived {0};
    int pingMs {-1};
};

/**
 * Message transport under the co-op session.
 *
 * A host transport listens and reports each client as a connection; a client
 * transport has exactly one connection, to the host. poll() is called once a
 * frame and never blocks.
 */
class ITransport {
public:
    virtual ~ITransport() = default;

    virtual bool isHost() const = 0;
    virtual void poll(std::vector<TransportEvent> &events) = 0;
    virtual bool send(ConnectionId connection, const std::vector<uint8_t> &data, SendMode mode) = 0;
    virtual void close(ConnectionId connection, const std::string &reason) = 0;
    virtual TransportStats stats() const = 0;
    virtual int pingMs(ConnectionId connection) const { return -1; }
    virtual std::string describe() const = 0;
};

/** True when the engine was built with GameNetworkingSockets. */
bool socketTransportAvailable();

/**
 * Listen for co-op clients on every interface at this UDP port.
 * Returns null and sets error when the transport is unavailable or the port
 * cannot be bound. maxClients bounds accepted connections.
 */
std::unique_ptr<ITransport> createHostTransport(uint16_t port, int maxClients, std::string &error);

/** Connect to a host at "ip:port". */
std::unique_ptr<ITransport> createClientTransport(const std::string &address, std::string &error);

/**
 * Two in-memory transports wired to each other: first is the host, second a
 * client. Messages are delivered on the receiver's next poll, in order. For
 * tests, and for a same-process co-op harness.
 */
std::pair<std::unique_ptr<ITransport>, std::unique_ptr<ITransport>> createLoopbackPair();

} // namespace net

} // namespace reone
