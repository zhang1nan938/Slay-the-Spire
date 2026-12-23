#include "network/NetworkTransport.h"

#include <chrono>
#include <cstdint>
#include <iostream>
#include <string>
#include <thread>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
using TestSocket = SOCKET;
static const TestSocket kInvalidTestSocket = INVALID_SOCKET;
static void closeTestSocket(TestSocket socketValue) { closesocket(socketValue); }
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
using TestSocket = int;
static const TestSocket kInvalidTestSocket = -1;
static void closeTestSocket(TestSocket socketValue) { ::close(socketValue); }
#endif

namespace {

int failures = 0;

void check(bool condition, const char* expression, int line) {
    if (!condition) {
        std::cerr << "FAIL line " << line << ": " << expression << '\n';
        ++failures;
    }
}

#define CHECK(expression) check((expression), #expression, __LINE__)

void waitForConnection(net::NetworkTransport& server,
                       net::NetworkTransport& client) {
    for (int attempt = 0; attempt < 2000 &&
         (server.state() != net::NetworkTransport::State::Connected ||
          client.state() != net::NetworkTransport::State::Connected);
         ++attempt) {
        server.poll();
        client.poll();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

bool sendAll(TestSocket socketValue, const char* data, std::size_t size) {
    std::size_t offset = 0;
    while (offset < size) {
#if defined(_WIN32)
        const int count = ::send(socketValue, data + offset,
                                 static_cast<int>(size - offset), 0);
#else
        const ssize_t count = ::send(socketValue, data + offset, size - offset,
                                     MSG_NOSIGNAL);
#endif
        if (count <= 0) return false;
        offset += static_cast<std::size_t>(count);
    }
    return true;
}

TestSocket openRawClient(unsigned short port) {
    const TestSocket client = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (client == kInvalidTestSocket) return kInvalidTestSocket;
    sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (::connect(client, reinterpret_cast<const sockaddr*>(&address),
                  static_cast<int>(sizeof(address))) != 0) {
        closeTestSocket(client);
        return kInvalidTestSocket;
    }
    return client;
}

std::string makeFrame(const std::string& message) {
    const std::uint32_t size = static_cast<std::uint32_t>(message.size());
    std::string frame;
    frame.push_back(static_cast<char>((size >> 24) & 0xffu));
    frame.push_back(static_cast<char>((size >> 16) & 0xffu));
    frame.push_back(static_cast<char>((size >> 8) & 0xffu));
    frame.push_back(static_cast<char>(size & 0xffu));
    frame.append(message);
    return frame;
}

void testFramingAndReopen() {
    net::NetworkTransport server;
    net::NetworkTransport client;
    CHECK(server.listen(0));
    CHECK(server.localPort() != 0);
    CHECK(client.connect("127.0.0.1", server.localPort()));
    waitForConnection(server, client);
    CHECK(server.state() == net::NetworkTransport::State::Connected);
    CHECK(client.state() == net::NetworkTransport::State::Connected);

    std::string maximumBody(net::NetworkTransport::kMaxMessageBytes, 'x');
    CHECK(client.send(std::string()));
    CHECK(client.send("one"));
    CHECK(client.send("two"));
    CHECK(client.send(maximumBody));
    CHECK(!client.send(std::string(
        net::NetworkTransport::kMaxMessageBytes + 1u, 'x')));
    int received = 0;
    for (int attempt = 0; attempt < 2000; ++attempt) {
        client.poll();
        server.poll();
        std::string message;
        while (server.receive(message)) {
            if (received == 0) CHECK(message.empty());
            if (received == 1) CHECK(message == "one");
            if (received == 2) CHECK(message == "two");
            if (received == 3) CHECK(message == maximumBody);
            ++received;
        }
        if (received == 4) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    CHECK(server.send("reply"));
    client.poll();
    server.poll();
    std::string reply;
    for (int attempt = 0; attempt < 200 && !client.receive(reply); ++attempt) {
        server.poll();
        client.poll();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    CHECK(reply == "reply");

    client.close();
    CHECK(client.state() == net::NetworkTransport::State::Closed);
    for (int attempt = 0; attempt < 100 &&
         server.state() != net::NetworkTransport::State::Closed; ++attempt) {
        server.poll();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    CHECK(server.state() == net::NetworkTransport::State::Closed);

    CHECK(server.listen(0));
    net::NetworkTransport secondClient;
    CHECK(secondClient.connect("127.0.0.1", server.localPort()));
    waitForConnection(server, secondClient);
    CHECK(server.state() == net::NetworkTransport::State::Connected);
    CHECK(secondClient.state() == net::NetworkTransport::State::Connected);
}

void testFragmentedAndCombinedFrames() {
    net::NetworkTransport server;
    CHECK(server.listen(0));
    const TestSocket rawClient = openRawClient(server.localPort());
    CHECK(rawClient != kInvalidTestSocket);
    server.poll();
    CHECK(server.state() == net::NetworkTransport::State::Connected);

    const std::string first = makeFrame("split payload");
    CHECK(sendAll(rawClient, first.data(), 2u));
    server.poll();
    std::string message;
    CHECK(!server.receive(message));
    CHECK(sendAll(rawClient, first.data() + 2u, 4u));
    server.poll();
    CHECK(!server.receive(message));
    CHECK(sendAll(rawClient, first.data() + 6u, first.size() - 6u));

    const std::string combined = makeFrame("alpha") + makeFrame("beta") +
                                 makeFrame(std::string());
    CHECK(sendAll(rawClient, combined.data(), combined.size()));
    server.poll();
    for (int attempt = 0; attempt < 200 && !server.receive(message); ++attempt) {
        server.poll();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    CHECK(message == "split payload");
    CHECK(server.receive(message));
    CHECK(message == "alpha");
    CHECK(server.receive(message));
    CHECK(message == "beta");
    CHECK(server.receive(message));
    CHECK(message.empty());
    CHECK(!server.receive(message));

    closeTestSocket(rawClient);
}

void testOversizedFrameAndInvalidAddress() {
    net::NetworkTransport server;
    CHECK(server.listen(0));
    const TestSocket rawClient = openRawClient(server.localPort());
    CHECK(rawClient != kInvalidTestSocket);
    server.poll();
    const char oversizedPrefix[] = {0x00, 0x01, 0x00, 0x01};
    CHECK(sendAll(rawClient, oversizedPrefix, sizeof(oversizedPrefix)));
    server.poll();
    CHECK(server.state() == net::NetworkTransport::State::Error);
    CHECK(!server.error().empty());
    closeTestSocket(rawClient);

    net::NetworkTransport client;
    CHECK(!client.connect("not-an-ip", 9527));
    CHECK(client.state() == net::NetworkTransport::State::Error);
    CHECK(client.listen(0));
    CHECK(client.state() == net::NetworkTransport::State::Listening);
}

}  // namespace

int main() {
#if defined(_WIN32)
    WSADATA data;
    const int startup = WSAStartup(MAKEWORD(2, 2), &data);
    if (startup != 0) {
        std::cerr << "WSAStartup failed: " << startup << '\n';
        return 2;
    }
#endif

    testFramingAndReopen();
    testFragmentedAndCombinedFrames();
    testOversizedFrameAndInvalidAddress();

#if defined(_WIN32)
    WSACleanup();
#endif
    if (failures != 0) {
        std::cerr << failures << " transport check(s) failed.\n";
        return 1;
    }
    std::cout << "All transport checks passed.\n";
    return 0;
}
