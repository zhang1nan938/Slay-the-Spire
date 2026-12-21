#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>
#include <string>

namespace net {

// A single-peer, nonblocking TCP connection. Call poll() regularly from the
// owning thread. Application messages use a four-byte big-endian length prefix.
class NetworkTransport {
public:
    enum class State {
        Idle,
        Listening,
        Connecting,
        Connected,
        Closed,
        Error
    };

    static constexpr std::size_t kMaxMessageBytes = 64u * 1024u;

    NetworkTransport();
    ~NetworkTransport();

    NetworkTransport(const NetworkTransport&) = delete;
    NetworkTransport& operator=(const NetworkTransport&) = delete;

    bool listen(unsigned short port = 9527);
    bool connect(const std::string& ip, unsigned short port = 9527);

    State state() const;
    unsigned short localPort() const;
    void poll();
    bool send(const std::string& body);
    bool receive(std::string& body);
    void close();
    const std::string& error() const;

private:
    static constexpr std::size_t kMaxQueuedSendBytes = 1024u * 1024u;
    static constexpr std::size_t kMaxQueuedReceiveBytes = 1024u * 1024u;
    static constexpr std::size_t kMaxQueuedMessages = 256u;
    static constexpr std::size_t kIoChunkBytes = 16u * 1024u;
    static constexpr std::size_t kMaxBytesPerPoll = 256u * 1024u;

    void resetForOperation();
    void closeSockets();
    void fail(const std::string& message);
    bool parseReceivedFrames();
    void finishPeerDisconnect();

    State state_;
    std::intptr_t listenSocket_;
    std::intptr_t peerSocket_;
    unsigned short localPort_;
    bool socketRuntimeReady_;
    std::string error_;
    std::string receiveBuffer_;
    std::size_t receiveOffset_;
    std::size_t queuedReceiveBytes_;
    std::deque<std::string> receivedMessages_;
    std::string sendBuffer_;
    std::size_t sendOffset_;
    std::uint64_t connectDeadlineMs_;
};

}  // namespace net
