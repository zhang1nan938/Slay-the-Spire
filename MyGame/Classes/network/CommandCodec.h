#pragma once

#include "RoomState.h"

namespace net {

enum class Action { Choose, Ready, Start, Play, End };

// 对端只能提交操作，不允许指定操作者、伤害或结算结果。
// revision + index 在一个快照内唯一确定一张手牌，包括同名牌。
struct Command {
    Action action = Action::Ready;
    int revision = 0;
    int value = 0;     // 角色编号、准备标志或手牌位置
    int target = 0;
    int request = 0;   // 客机单调递增，房主本地操作为 0
};

struct Snapshot {
    RoomState room;
    int ack = 0;
    std::string error;
};

namespace CommandCodec {
std::string encode(const Command& command);
std::string encode(const Snapshot& snapshot);
bool decode(const std::string& body, Command& out);
bool decode(const std::string& body, Snapshot& out);
}  // namespace CommandCodec
}  // namespace net
