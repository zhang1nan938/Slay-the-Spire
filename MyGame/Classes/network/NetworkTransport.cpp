#include "network/NetworkTransport.h"

#if defined(_WIN32)
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <chrono>
#include <cstring>
#include <limits>
#include <utility>

namespace net {
namespace {

constexpr std::intptr_t kInvalidSocket = static_cast<std::intptr_t>(-1);
constexpr std::uint64_t kConnectTimeoutMs = 10000u;

#if defined(_WIN32)
using NativeSocket = SOCKET;
constexpr int kSocketError = SOCKET_ERROR;

NativeSocket native(std::intptr_t socketValue) {
    return static_cast<NativeSocket>(socketValue);
}

std::intptr_t stored(NativeSocket socketValue) {
    return static_cast<std::intptr_t>(socketValue);
}

int lastSocketError() {
    return WSAGetLastError();
}

bool isWouldBlock(int code) {
    return code == WSAEWOULDBLOCK || code == WSAEINPROGRESS ||
           code == WSAEALREADY;
}

void closeNative(NativeSocket socketValue) {
    closesocket(socketValue);
}

bool makeNonblocking(NativeSocket socketValue) {
    u_long enabled = 1;
    return ioctlsocket(socketValue, FIONBIO, &enabled) == 0;
}

std::string socketErrorText(int code) {
    return "Winsock error " + std::to_string(code);
}
#else
using NativeSocket = int;
constexpr int kSocketError = -1;

NativeSocket native(std::intptr_t socketValue) {
    return static_cast<NativeSocket>(socketValue);
}

std::intptr_t stored(NativeSocket socketValue) {
    return static_cast<std::intptr_t>(socketValue);
}

int lastSocketError() {
    return errno;
}

bool isWouldBlock(int code) {
    return code == EAGAIN || code == EWOULDBLOCK || code == EINPROGRESS ||
           code == EALREADY;
}

void closeNative(NativeSocket socketValue) {
    ::close(socketValue);
}

bool makeNonblocking(NativeSocket socketValue) {
    const int flags = fcntl(socketValue, F_GETFL, 0);
    return flags >= 0 && fcntl(socketValue, F_SETFL, flags | O_NONBLOCK) == 0;
}

std::string socketErrorText(int code) {
    return std::strerror(code);
}
#endif

std::uint64_t monotonicMilliseconds() {
    const std::chrono::steady_clock::time_point now =
        std::chrono::steady_clock::now();
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()).count());
}

std::string operationError(const char* operation, int code) {
    return std::string(operation) + " failed: " + socketErrorText(code);
}

}  // namespace

constexpr std::size_t NetworkTransport::kMaxMessageBytes;
constexpr std::size_t NetworkTransport::kMaxQueuedSendBytes;
constexpr std::size_t NetworkTransport::kMaxQueuedReceiveBytes;
constexpr std::size_t NetworkTransport::kMaxQueuedMessages;
constexpr std::size_t NetworkTransport::kIoChunkBytes;
constexpr std::size_t NetworkTransport::kMaxBytesPerPoll;

NetworkTransport::NetworkTransport()
    : state_(State::Idle),
      listenSocket_(kInvalidSocket),
      peerSocket_(kInvalidSocket),
      localPort_(0),
      socketRuntimeReady_(false),
      receiveOffset_(0),
      queuedReceiveBytes_(0),
      sendOffset_(0),
      connectDeadlineMs_(0) {
#if defined(_WIN32)
    WSADATA data;
    const int result = WSAStartup(MAKEWORD(2, 2), &data);
    if (result == 0) {
        socketRuntimeReady_ = true;
    } else {
        state_ = State::Error;
        error_ = operationError("WSAStartup", result);
    }
#else
    socketRuntimeReady_ = true;
#endif
}

NetworkTransport::~NetworkTransport() {
    closeSockets();
#if defined(_WIN32)
    if (socketRuntimeReady_) {
        WSACleanup();
    }
#endif
}

void NetworkTransport::resetForOperation() {
    closeSockets();
    state_ = State::Idle;
    localPort_ = 0;
    error_.clear();
    receiveBuffer_.clear();
    receiveOffset_ = 0;
    queuedReceiveBytes_ = 0;
    receivedMessages_.clear();
    sendBuffer_.clear();
    sendOffset_ = 0;
    connectDeadlineMs_ = 0;
}

void NetworkTransport::closeSockets() {
    if (peerSocket_ != kInvalidSocket) {
        closeNative(native(peerSocket_));
        peerSocket_ = kInvalidSocket;
    }
    if (listenSocket_ != kInvalidSocket) {
        closeNative(native(listenSocket_));
        listenSocket_ = kInvalidSocket;
    }
}

void NetworkTransport::fail(const std::string& message) {
    closeSockets();
    state_ = State::Error;
    localPort_ = 0;
    error_ = message;
    receiveBuffer_.clear();
    receiveOffset_ = 0;
    sendBuffer_.clear();
    sendOffset_ = 0;
}

bool NetworkTransport::listen(unsigned short port) {
    resetForOperation();
    if (!socketRuntimeReady_) {
        state_ = State::Error;
        error_ = "Socket runtime is unavailable.";
        return false;
    }

    const NativeSocket listener = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == static_cast<NativeSocket>(kSocketError)) {
        fail(operationError("socket", lastSocketError()));
        return false;
    }
    listenSocket_ = stored(listener);

    int reuseAddress = 1;
    if (setsockopt(listener, SOL_SOCKET, SO_REUSEADDR,
                   reinterpret_cast<const char*>(&reuseAddress),
                   static_cast<int>(sizeof(reuseAddress))) == kSocketError) {
        fail(operationError("setsockopt(SO_REUSEADDR)", lastSocketError()));
        return false;
    }
    if (!makeNonblocking(listener)) {
        fail(operationError("make listener nonblocking", lastSocketError()));
        return false;
    }

    sockaddr_in address;
    std::memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(port);
    if (::bind(listener, reinterpret_cast<const sockaddr*>(&address),
               static_cast<int>(sizeof(address))) == kSocketError) {
        fail(operationError("bind", lastSocketError()));
        return false;
    }
    if (::listen(listener, 1) == kSocketError) {
        fail(operationError("listen", lastSocketError()));
        return false;
    }

    sockaddr_in boundAddress;
#if defined(_WIN32)
    int addressLength = static_cast<int>(sizeof(boundAddress));
#else
    socklen_t addressLength = static_cast<socklen_t>(sizeof(boundAddress));
#endif
    if (getsockname(listener, reinterpret_cast<sockaddr*>(&boundAddress),
                    &addressLength) == kSocketError) {
        fail(operationError("getsockname", lastSocketError()));
        return false;
    }
    localPort_ = ntohs(boundAddress.sin_port);
    state_ = State::Listening;
    return true;
}

bool NetworkTransport::connect(const std::string& ip, unsigned short port) {
    resetForOperation();
    if (!socketRuntimeReady_) {
        state_ = State::Error;
        error_ = "Socket runtime is unavailable.";
        return false;
    }

    sockaddr_in address;
    std::memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
#if defined(_WIN32)
    const int parsed = InetPtonA(AF_INET, ip.c_str(), &address.sin_addr);
#else
    const int parsed = inet_pton(AF_INET, ip.c_str(), &address.sin_addr);
#endif
    if (parsed != 1) {
        fail("The host must be a valid IPv4 address.");
        return false;
    }

    const NativeSocket peer = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (peer == static_cast<NativeSocket>(kSocketError)) {
        fail(operationError("socket", lastSocketError()));
        return false;
    }
    peerSocket_ = stored(peer);
    if (!makeNonblocking(peer)) {
        fail(operationError("make connection nonblocking", lastSocketError()));
        return false;
    }

    const int result = ::connect(peer, reinterpret_cast<const sockaddr*>(&address),
                                 static_cast<int>(sizeof(address)));
    if (result == 0) {
        state_ = State::Connected;
        return true;
    }
    const int code = lastSocketError();
    if (!isWouldBlock(code)) {
        fail(operationError("connect", code));
        return false;
    }

    state_ = State::Connecting;
    connectDeadlineMs_ = monotonicMilliseconds() + kConnectTimeoutMs;
    return true;
}

NetworkTransport::State NetworkTransport::state() const {
    return state_;
}

unsigned short NetworkTransport::localPort() const {
    return localPort_;
}

void NetworkTransport::poll() {
    if (state_ == State::Listening) {
        sockaddr_in peerAddress;
#if defined(_WIN32)
        int addressLength = static_cast<int>(sizeof(peerAddress));
#else
        socklen_t addressLength = static_cast<socklen_t>(sizeof(peerAddress));
#endif
        const NativeSocket accepted = ::accept(
            native(listenSocket_), reinterpret_cast<sockaddr*>(&peerAddress),
            &addressLength);
        if (accepted != static_cast<NativeSocket>(kSocketError)) {
            if (!makeNonblocking(accepted)) {
                const int code = lastSocketError();
                closeNative(accepted);
                fail(operationError("make accepted connection nonblocking", code));
                return;
            }
            peerSocket_ = stored(accepted);
            state_ = State::Connected;
        } else {
            const int code = lastSocketError();
            if (!isWouldBlock(code)) {
                fail(operationError("accept", code));
                return;
            }
        }
    }

    if (state_ == State::Connecting) {
        if (monotonicMilliseconds() >= connectDeadlineMs_) {
            fail("Connection attempt timed out.");
            return;
        }

        fd_set writable;
        fd_set exceptional;
        FD_ZERO(&writable);
        FD_ZERO(&exceptional);
        FD_SET(native(peerSocket_), &writable);
        FD_SET(native(peerSocket_), &exceptional);
        timeval timeout;
        timeout.tv_sec = 0;
        timeout.tv_usec = 0;
#if defined(_WIN32)
        const int ready = select(0, nullptr, &writable, &exceptional, &timeout);
#else
        const int ready = select(native(peerSocket_) + 1, nullptr, &writable,
                                 &exceptional, &timeout);
#endif
        if (ready == kSocketError) {
            fail(operationError("select", lastSocketError()));
            return;
        }
        if (ready == 0) {
            return;
        }
        int socketStatus = 0;
#if defined(_WIN32)
        int statusLength = static_cast<int>(sizeof(socketStatus));
#else
        socklen_t statusLength = static_cast<socklen_t>(sizeof(socketStatus));
#endif
        if (getsockopt(native(peerSocket_), SOL_SOCKET, SO_ERROR,
                       reinterpret_cast<char*>(&socketStatus),
                       &statusLength) == kSocketError) {
            fail(operationError("getsockopt(SO_ERROR)", lastSocketError()));
            return;
        }
        if (socketStatus != 0) {
            fail(operationError("connect", socketStatus));
            return;
        }
        state_ = State::Connected;
    }

    if (state_ != State::Connected) {
        return;
    }

    const bool receiveQueueHasRoom = parseReceivedFrames();
    if (!receiveQueueHasRoom && state_ != State::Connected) {
        return;
    }
    if (state_ != State::Connected) {
        return;
    }

    std::size_t sentThisPoll = 0;
    std::size_t sendIterations = 0;
    while (sendOffset_ < sendBuffer_.size() &&
           sentThisPoll < kMaxBytesPerPoll && sendIterations < 32u) {
        const std::size_t remaining = sendBuffer_.size() - sendOffset_;
        std::size_t chunk = remaining;
        if (chunk > kIoChunkBytes) chunk = kIoChunkBytes;
        if (chunk > kMaxBytesPerPoll - sentThisPoll) {
            chunk = kMaxBytesPerPoll - sentThisPoll;
        }
        if (chunk == 0) break;
#if defined(_WIN32)
        const int sent = ::send(native(peerSocket_),
                                sendBuffer_.data() + sendOffset_,
                                static_cast<int>(chunk), 0);
#else
        const ssize_t sent = ::send(native(peerSocket_),
                                    sendBuffer_.data() + sendOffset_, chunk,
                                    MSG_NOSIGNAL);
#endif
        ++sendIterations;
        if (sent > 0) {
            sendOffset_ += static_cast<std::size_t>(sent);
            sentThisPoll += static_cast<std::size_t>(sent);
            continue;
        }
        if (sent == 0) {
            finishPeerDisconnect();
            return;
        }
        const int code = lastSocketError();
        if (isWouldBlock(code)) break;
        fail(operationError("send", code));
        return;
    }
    if (sendOffset_ == sendBuffer_.size()) {
        sendBuffer_.clear();
        sendOffset_ = 0;
    } else if (sendOffset_ > kMaxQueuedSendBytes / 2u) {
        sendBuffer_.erase(0, sendOffset_);
        sendOffset_ = 0;
    }

    if (!parseReceivedFrames()) {
        return;
    }

    std::size_t receivedThisPoll = 0;
    std::size_t receiveIterations = 0;
    char chunk[kIoChunkBytes];
    while (receivedThisPoll < kMaxBytesPerPoll && receiveIterations < 32u) {
        if (!parseReceivedFrames()) break;
        const std::size_t allowance = kMaxBytesPerPoll - receivedThisPoll;
        const std::size_t request =
            allowance < sizeof(chunk) ? allowance : sizeof(chunk);
        if (request == 0) break;
#if defined(_WIN32)
        const int count = ::recv(native(peerSocket_), chunk,
                                 static_cast<int>(request), 0);
#else
        const ssize_t count = ::recv(native(peerSocket_), chunk, request, 0);
#endif
        ++receiveIterations;
        if (count > 0) {
            receiveBuffer_.append(chunk, static_cast<std::size_t>(count));
            receivedThisPoll += static_cast<std::size_t>(count);
            if (!parseReceivedFrames()) break;
            continue;
        }
        if (count == 0) {
            finishPeerDisconnect();
            return;
        }
        const int code = lastSocketError();
        if (isWouldBlock(code)) break;
        fail(operationError("receive", code));
        return;
    }
}

bool NetworkTransport::send(const std::string& body) {
    if (state_ != State::Connected || body.size() > kMaxMessageBytes) {
        return false;
    }

    const std::size_t pending = sendBuffer_.size() - sendOffset_;
    const std::size_t frameBytes = body.size() + 4u;
    if (frameBytes > kMaxQueuedSendBytes ||
        pending > kMaxQueuedSendBytes - frameBytes) {
        return false;
    }

    const std::uint32_t length = static_cast<std::uint32_t>(body.size());
    sendBuffer_.append(1, static_cast<char>((length >> 24) & 0xffu));
    sendBuffer_.append(1, static_cast<char>((length >> 16) & 0xffu));
    sendBuffer_.append(1, static_cast<char>((length >> 8) & 0xffu));
    sendBuffer_.append(1, static_cast<char>(length & 0xffu));
    sendBuffer_.append(body);
    return true;
}

bool NetworkTransport::parseReceivedFrames() {
    while (receiveBuffer_.size() - receiveOffset_ >= 4u) {
        const unsigned char* bytes = reinterpret_cast<const unsigned char*>(
            receiveBuffer_.data() + receiveOffset_);
        const std::uint32_t length =
            (static_cast<std::uint32_t>(bytes[0]) << 24) |
            (static_cast<std::uint32_t>(bytes[1]) << 16) |
            (static_cast<std::uint32_t>(bytes[2]) << 8) |
            static_cast<std::uint32_t>(bytes[3]);
        if (length > kMaxMessageBytes) {
            fail("Peer sent a frame larger than 64 KiB.");
            return false;
        }

        const std::size_t frameBytes = 4u + static_cast<std::size_t>(length);
        const std::size_t available = receiveBuffer_.size() - receiveOffset_;
        if (available < frameBytes) break;
        if (receivedMessages_.size() >= kMaxQueuedMessages ||
            static_cast<std::size_t>(length) >
                kMaxQueuedReceiveBytes - queuedReceiveBytes_) {
            return false;
        }

        receivedMessages_.push_back(receiveBuffer_.substr(
            receiveOffset_ + 4u, static_cast<std::size_t>(length)));
        queuedReceiveBytes_ += static_cast<std::size_t>(length);
        receiveOffset_ += frameBytes;
    }

    if (receiveOffset_ == receiveBuffer_.size()) {
        receiveBuffer_.clear();
        receiveOffset_ = 0;
    } else if (receiveOffset_ >= kIoChunkBytes) {
        receiveBuffer_.erase(0, receiveOffset_);
        receiveOffset_ = 0;
    }
    return true;
}

bool NetworkTransport::receive(std::string& body) {
    if (receivedMessages_.empty()) {
        return false;
    }
    body = std::move(receivedMessages_.front());
    queuedReceiveBytes_ -= body.size();
    receivedMessages_.pop_front();
    return true;
}

void NetworkTransport::finishPeerDisconnect() {
    closeSockets();
    state_ = State::Closed;
    localPort_ = 0;
    sendBuffer_.clear();
    sendOffset_ = 0;
    // Preserve complete messages for the application. A partial trailing
    // frame is discarded because it cannot be recovered after a disconnect.
    receiveBuffer_.clear();
    receiveOffset_ = 0;
}

void NetworkTransport::close() {
    closeSockets();
    state_ = State::Closed;
    localPort_ = 0;
    error_.clear();
    receiveBuffer_.clear();
    receiveOffset_ = 0;
    queuedReceiveBytes_ = 0;
    receivedMessages_.clear();
    sendBuffer_.clear();
    sendOffset_ = 0;
    connectDeadlineMs_ = 0;
}

const std::string& NetworkTransport::error() const {
    return error_;
}

}  // namespace net
