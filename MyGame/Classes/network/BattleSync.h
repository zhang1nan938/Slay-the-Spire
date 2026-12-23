#pragma once

#include "RoomState.h"
#include <memory>

namespace net {

enum class Link { Offline, Listening, Connecting, Online, Disconnected };

// RoomScene 每帧调用 poll。所有公开函数都在 Cocos 主线程执行。
class BattleSync {
public:
    BattleSync();
    ~BattleSync();
    BattleSync(const BattleSync&) = delete;
    BattleSync& operator=(const BattleSync&) = delete;

    bool host(unsigned short port = 9527);
    bool join(const std::string& ip, unsigned short port = 9527);
    void leave();
    void poll();

    Link link() const;
    int seat() const;
    unsigned short localPort() const;
    const RoomState& state() const;
    const std::string& message() const;
    bool pending() const;

    bool selectHero(int hero);
    bool ready(bool value);
    bool start();
    bool play(int handIndex, int target = 0);
    bool endTurn();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}  // namespace net
