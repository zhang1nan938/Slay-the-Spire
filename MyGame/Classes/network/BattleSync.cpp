#include "network/BattleSync.h"

#include "network/CommandCodec.h"
#include "network/CoopBattle.h"
#include "network/NetworkTransport.h"

#include <chrono>
#include <utility>

namespace net {
namespace {
using Clock = std::chrono::steady_clock;
using SocketState = NetworkTransport::State;
constexpr const char* kHello = R"({"v":1,"type":"hello"})";
constexpr const char* kHeartbeat = R"({"v":1,"type":"heartbeat"})";
constexpr unsigned kDemoSeed = 20261220u;

bool reject(std::string& error, const char* reason) {
    error = reason;
    return false;
}
}  // namespace

struct BattleSync::Impl {
    NetworkTransport socket;
    Link link = Link::Offline;
    int seat = -1;
    RoomState room;
    std::unique_ptr<CoopBattle> battle;
    std::string message;
    bool handshake = false;
    int sent = 0;
    int acknowledged = 0;
    Clock::time_point lastSeen, lastHeartbeat;

    void disconnect(std::string reason) {
        socket.close();
        link = Link::Disconnected;
        message = std::move(reason);
        // 保留最后一张快照，避免对方离开后自己的结算页消失。
        acknowledged = sent;
    }

    bool send(const std::string& body) {
        if (socket.send(body)) return true;
        disconnect("无法发送数据，请退出后重新创建或加入房间。");
        return false;
    }

    bool apply(int actor, const Command& c, std::string& error) {
        // 大厅内各自选角/准备互不影响。战斗必须严格匹配当前版本，
        // 否则移过牌的手牌下标可能指向另一张牌。
        if (c.revision > room.revision ||
            (room.phase != Phase::Lobby && c.revision != room.revision))
            return reject(error, "状态已更新，请按当前手牌重试。");
        if (room.phase == Phase::Lobby) {
            auto& player = room.players[actor];
            switch (c.action) {
            case Action::Choose:
                if (player.ready) return reject(error, "请先取消准备。");
                if (c.value < 0 || c.value > 1) return reject(error, "角色无效。");
                player.hero = c.value;
                return true;
            case Action::Ready:
                if (c.value != 0 && c.value != 1) return reject(error, "准备状态无效。");
                player.ready = c.value == 1;
                return true;
            case Action::Start:
                if (actor != 0) return reject(error, "只有房主可以开战。");
                if (!room.players[0].ready || !room.players[1].ready)
                    return reject(error, "双方准备后才能开始。");
                battle = std::make_unique<CoopBattle>();
                if (!battle->start(room, kDemoSeed))
                    return reject(error, "开战失败，请核对卡牌和遗物数据。");
                return true;
            default: return reject(error, "请先开始战斗。");
            }
        }
        if (room.phase != Phase::Fighting || !battle)
            return reject(error, "本场战斗已经结束。");
        if (c.action == Action::Play) return battle->play(room, actor, c.value, c.target, error);
        if (c.action == Action::End) return battle->endTurn(room, actor, error);
        return reject(error, "进入战斗后不能再修改房间设置。");
    }

    bool publish(const std::string& reason = {}) {
        return send(CommandCodec::encode(Snapshot{room, acknowledged, reason}));
    }

    bool submit(Action action, int value = 0, int target = 0) {
        if (link != Link::Online) return reject(message, "请等待两人连接。");
        if (seat == 1 && sent != acknowledged)
            return reject(message, "正在等待房主确认。");
        if (value < 0 || value > 1000000 || target < 0 || target > 1000000)
            return reject(message, "操作参数无效。");
        message.clear();
        Command c{action, room.revision, value, target, 0};
        if (seat == 1) {
            c.request = ++sent;
            return send(CommandCodec::encode(c));
        }
        if (!apply(0, c, message)) return false;
        ++room.revision;
        return publish();
    }

    void handle(const std::string& body) {
        if (link != Link::Online && seat == 0) {
            if (body != kHello) return disconnect("游戏版本不匹配，请双方使用同一个运行包。");
            link = Link::Online;
            message.clear();
            publish();
            return;
        }
        if (link == Link::Online && body == kHeartbeat) return;
        if (seat == 0) {
            Command c;
            if (!CommandCodec::decode(body, c))
                return disconnect("收到无效指令，请检查两端版本。");
            if (c.request != acknowledged + 1) {
                publish("请求序号重复或不连续。");
                return;
            }
            // 身份取自连接方向，客机没有代替房主行动的入口。
            acknowledged = c.request;
            std::string error;
            if (apply(1, c, error)) {
                ++room.revision;
                message.clear();
            }
            publish(error);
        } else {
            Snapshot update;
            if (!CommandCodec::decode(body, update) ||
                update.room.revision < room.revision || update.ack > sent ||
                update.ack < acknowledged)
                return disconnect("收到无效快照，请检查两端版本。");
            room = std::move(update.room);
            acknowledged = update.ack;
            message = std::move(update.error);
            link = Link::Online;
        }
    }

    void poll() {
        if (link == Link::Offline || link == Link::Disconnected) return;
        socket.poll();
        const auto now = Clock::now();
        if (socket.state() == SocketState::Error)
            return disconnect("连接失败，请检查 IP、端口和防火墙。" + socket.error());
        if (socket.state() == SocketState::Connected && !handshake) {
            handshake = true;
            lastSeen = lastHeartbeat = now;
            if (seat == 1 && !send(kHello)) return;
        }
        std::string body;
        for (int i = 0; i < 32 && socket.receive(body); ++i) {
            lastSeen = now;
            handle(body);
            if (link == Link::Disconnected) return;
        }
        if (socket.state() == SocketState::Closed)
            return disconnect("对方已离开，退出房间后可重新连接。");
        if (!handshake) return;
        const auto limit = link == Link::Online ? 90 : 10;
        if (now - lastSeen > std::chrono::seconds(limit))
            return disconnect("对方长时间无响应，请重新连接。");
        if (link == Link::Online && now - lastHeartbeat > std::chrono::seconds(5)) {
            lastHeartbeat = now;
            send(kHeartbeat);
        }
    }
};

BattleSync::BattleSync() : impl_(std::make_unique<Impl>()) {}
BattleSync::~BattleSync() = default;
void BattleSync::leave() { impl_ = std::make_unique<Impl>(); }

bool BattleSync::host(unsigned short port) {
    leave();
    if (!impl_->socket.listen(port)) {
        impl_->message = "创建失败，请检查端口是否被占用。" + impl_->socket.error();
        return false;
    }
    impl_->seat = 0;
    impl_->room.players[1].hero = 1;
    impl_->link = Link::Listening;
    return true;
}

bool BattleSync::join(const std::string& ip, unsigned short port) {
    leave();
    if (ip.find('\0') != std::string::npos || !port || !impl_->socket.connect(ip, port)) {
        impl_->message = "加入失败，请检查房主的 IPv4 和端口。";
        return false;
    }
    impl_->seat = 1;
    impl_->link = Link::Connecting;
    return true;
}

void BattleSync::poll() { impl_->poll(); }
Link BattleSync::link() const { return impl_->link; }
int BattleSync::seat() const { return impl_->seat; }
unsigned short BattleSync::localPort() const { return impl_->socket.localPort(); }
const RoomState& BattleSync::state() const { return impl_->room; }
const std::string& BattleSync::message() const { return impl_->message; }
bool BattleSync::pending() const { return impl_->seat == 1 && impl_->sent != impl_->acknowledged; }
bool BattleSync::selectHero(int hero) { return impl_->submit(Action::Choose, hero); }
bool BattleSync::ready(bool value) { return impl_->submit(Action::Ready, value ? 1 : 0); }
bool BattleSync::start() { return impl_->submit(Action::Start); }
bool BattleSync::play(int index, int target) { return impl_->submit(Action::Play, index, target); }
bool BattleSync::endTurn() { return impl_->submit(Action::End); }
}  // namespace net
