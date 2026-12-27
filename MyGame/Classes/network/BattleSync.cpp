#include "network/BattleSync.h"

#include "network/CommandCodec.h"
#include "network/CoopBattle.h"
#include "network/NetworkTransport.h"
#include "content/CardDatabase.h"
#include "content/CharacterDefinition.h"
#include "content/RelicDefinition.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <random>
#include <utility>

namespace net {
namespace {
using Clock = std::chrono::steady_clock;
using SocketState = NetworkTransport::State;
constexpr const char* kHello = R"({"v":2,"type":"hello"})";
constexpr const char* kHeartbeat = R"({"v":1,"type":"heartbeat"})";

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

    void addLog(const std::string& line) {
        room.log.push_back(line);
        if (room.log.size() > 12) room.log.erase(room.log.begin());
    }

    void initializeMap() {
        room.map.clear();
        room.mapVisited.clear();
        std::mt19937 rng(20261227u);
        const int counts[] = {3,2,4,3,2,3,4,2,3,4,3,2,3,4,2};
        const int layerCount = static_cast<int>(sizeof(counts) / sizeof(*counts));
        std::vector<int> special(layerCount, 0);
        static const int kElitePatterns[][3] = {
            {3, 7, 11}, {3, 7, 12}, {3, 8, 12}, {4, 8, 12}, {4, 9, 12}
        };
        const int* elitePattern = kElitePatterns[rng() % 5];
        for (int i = 0; i < 3; ++i) special[elitePattern[i]] = 1;
        for (int base = 0; base < layerCount; base += 5) {
            std::vector<int> candidates;
            for (int layer = base; layer < base + 5 && layer < layerCount; ++layer) {
                if (special[layer] == 0) candidates.push_back(layer);
            }
            std::shuffle(candidates.begin(), candidates.end(), rng);
            if (candidates.size() >= 2) {
                special[candidates[0]] = 3; // 宝箱
                special[candidates[1]] = 2; // 休息
            }
        }

        static const float kLanes2[2] = {360.0f, 920.0f};
        static const float kLanes3[3] = {220.0f, 640.0f, 1060.0f};
        static const float kLanes4[4] = {190.0f, 510.0f, 790.0f, 1090.0f};
        std::vector<std::vector<int>> layers(layerCount);
        for (int layer = 0; layer < layerCount; ++layer) {
            const int count = counts[layer];
            std::vector<float> lanes;
            if (count == 2) lanes.assign(kLanes2, kLanes2 + 2);
            else if (count == 3) lanes.assign(kLanes3, kLanes3 + 3);
            else lanes.assign(kLanes4, kLanes4 + 4);
            std::shuffle(lanes.begin(), lanes.end(), rng);
            for (int k = 0; k < count; ++k) {
                MapNodeView node;
                node.id = static_cast<int>(room.map.size());
                node.type = 0;
                float x = lanes[k] + static_cast<float>(static_cast<int>(rng() % 41) - 20);
                x = (std::max)(130.0f, (std::min)(1150.0f, x));
                node.x = static_cast<int>(std::lround(x));
                node.y = static_cast<int>(std::lround(
                    160.0f + layer * 130.0f +
                    static_cast<float>(static_cast<int>(rng() % 25) - 12)));
                room.map.push_back(node);
                layers[layer].push_back(node.id);
            }
            if (special[layer] == 1) {
                for (int id : layers[layer]) room.map[id].type = 1;
            } else if (special[layer] != 0) {
                const int pick = static_cast<int>(rng() % count);
                room.map[layers[layer][pick]].type = special[layer];
            }
        }
        MapNodeView boss;
        boss.id = static_cast<int>(room.map.size());
        boss.type = 4;
        boss.x = 640;
        boss.y = 160 + layerCount * 130;
        room.map.push_back(boss);
        for (int id : layers.back()) room.map[id].next = {boss.id};

        auto addEdge = [this](int from, int to) {
            auto& next = room.map[static_cast<std::size_t>(from)].next;
            if (std::find(next.begin(), next.end(), to) == next.end()) next.push_back(to);
        };
        for (int layer = 0; layer + 1 < layerCount; ++layer) {
            for (int from : layers[layer]) {
                std::vector<int> order = layers[layer + 1];
                std::sort(order.begin(), order.end(), [this, from](int a, int b) {
                    return std::abs(room.map[a].x - room.map[from].x) <
                           std::abs(room.map[b].x - room.map[from].x);
                });
                for (int i = 0; i < (std::min)(2, static_cast<int>(order.size())); ++i)
                    addEdge(from, order[i]);
            }
            for (int to : layers[layer + 1]) {
                bool incoming = false;
                for (int from : layers[layer]) {
                    incoming = incoming || std::find(room.map[from].next.begin(),
                        room.map[from].next.end(), to) != room.map[from].next.end();
                }
                if (!incoming) {
                    int nearest = layers[layer][0];
                    for (int from : layers[layer]) {
                        if (std::abs(room.map[from].x - room.map[to].x) <
                            std::abs(room.map[nearest].x - room.map[to].x)) {
                            nearest = from;
                        }
                    }
                    addEdge(nearest, to);
                }
            }
        }
        room.mapCurrent = -1;
        room.mapOptions = layers.front();
        room.rewardNodeType = -1;
        room.rewardChooser = -1;
    }

    void initializePlayer(int index) {
        if (index < 0 || index > 1) return;
        PlayerView& view = room.players[index];
        const content::CharacterDefinition character =
            view.hero == 1 ? content::getSukunaDefinition()
                           : content::getMilkDragonDefinition();
        view.maxHp = character.entity.maxHealth;
        view.hp = view.maxHp;
        view.block = 0;
        view.energy = 0;
        view.draw = 0;
        view.discard = 0;
        view.hand.clear();
        view.status.clear();
        view.deck = character.startingDeck;
        view.upgraded.assign(view.deck.size(), false);
        view.relics = character.startingRelics;
        view.sukunaFingerCount = 0;
        view.cardRewards.clear();
        view.rewardChosen = false;
    }

    const MapNodeView* findMapNode(int id) const {
        for (const auto& node : room.map) if (node.id == id) return &node;
        return nullptr;
    }

    void prepareCardRewards() {
        std::mt19937 rng(std::random_device{}());
        for (auto& player : room.players) {
            player.cardRewards.clear();
            player.rewardChosen = false;
            // 联机角色与单机一致：hero 0 = 奶龙，hero 1 = 宿傩。
            // 每名玩家的奖励牌池必须匹配自己的角色，否则下一场开战会校验失败。
            if (player.upgraded.size() != player.deck.size()) {
                player.upgraded.resize(player.deck.size(), false);
            }
            const std::string characterId =
                player.hero == 1 ? "sukuna" : "milk_dragon";
            std::vector<std::string> pool;
            for (const auto& card : content::getAllCards()) {
                if (card.rarity == battle::CardRarity::Starter ||
                    card.id == "milk_egg_card" || card.id == "strike" ||
                    card.id == "defend") continue;
                if (!card.characterId.empty() &&
                    card.characterId != characterId) continue;
                pool.push_back(card.id);
            }
            std::shuffle(pool.begin(), pool.end(), rng);
            for (std::size_t i = 0; i < 3 && i < pool.size(); ++i)
                player.cardRewards.push_back(pool[i]);
        }
        room.relicRewards.clear();
        room.rewardChooser = -1;
        room.phase = Phase::CardReward;
    }

    void prepareRelicRewards() {
        std::vector<std::string> pool;
        for (const auto& relic : content::getAllRelics()) {
            if (!relic.obtainable) continue;
            // 联机宝箱只抽普通遗物，不能抽角色专属遗物（如奶龙吊坠盒、宿傩的手指）。
            if (!relic.requiredCharacterId.empty()) continue;
            bool owned = false;
            for (const auto& player : room.players) {
                if (std::find(player.relics.begin(), player.relics.end(), relic.id) !=
                    player.relics.end()) {
                    owned = true;
                    break;
                }
            }
            if (!owned) pool.push_back(relic.id);
        }
        std::mt19937 rng(std::random_device{}());
        std::shuffle(pool.begin(), pool.end(), rng);
        room.relicRewards.assign(pool.begin(), pool.begin() +
            (std::min<std::size_t>)(2, pool.size()));
        if (room.relicRewards.empty()) {
            finishReward();
            return;
        }
        room.rewardChooser = 0;
        room.phase = Phase::RelicReward;
    }

    void finishReward() {
        for (auto& player : room.players) {
            player.cardRewards.clear();
            player.rewardChosen = false;
        }
        room.relicRewards.clear();
        room.rewardChooser = -1;
        room.rewardNodeType = -1;
        room.phase = Phase::Map;
    }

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
            case Action::Start: {
                if (actor != 0) return reject(error, "只有房主可以开战。");
                if (!room.players[0].ready || !room.players[1].ready)
                    return reject(error, "双方准备后才能开始。");
                initializeMap();
                initializePlayer(0);
                initializePlayer(1);
                battle.reset();
                // 合作模式先进入和单机相同的路线地图，由房主选择下一节点。
                room.phase = Phase::Map;
                room.mapCurrent = -1;
                room.rewardNodeType = -1;
                room.rewardChooser = -1;
                room.enemies.clear();
                addLog("双人远征开始，请房主在地图上选择路线。");
                return true;
            }
            default: return reject(error, "请先开始战斗。");
            }
        }
        if (room.phase == Phase::Map && c.action == Action::ChooseMapNode) {
            if (actor != 0) return reject(error, "只有房主可以选择地图节点。");
            if (std::find(room.mapOptions.begin(), room.mapOptions.end(), c.value) == room.mapOptions.end())
                return reject(error, "这个地图节点当前不可进入。");
            const MapNodeView* node = findMapNode(c.value);
            if (!node) return reject(error, "找不到地图节点。");
            room.mapCurrent = node->id;
            if (std::find(room.mapVisited.begin(), room.mapVisited.end(), node->id) ==
                room.mapVisited.end()) {
                room.mapVisited.push_back(node->id);
            }
            room.mapOptions = node->next;
            room.rewardNodeType = node->type;
            if (node->type == 2) {
                for (auto& player : room.players) {
                    const int heal = player.maxHp * 30 / 100;
                    player.hp = (std::min)(player.maxHp, player.hp + heal);
                }
                room.phase = Phase::Rest;
                addLog("休息处回复了两名队员 30% 的生命。");
                return true;
            }
            if (node->type == 3) {
                prepareRelicRewards();
                return true;
            }
            battle = std::make_unique<CoopBattle>();
            if (!battle->start(room, std::random_device{}())) {
                return reject(error, "开战失败，请核对卡牌和遗物数据。");
            }
            return true;
        }
        if (room.phase == Phase::Rest && c.action == Action::ContinueRoom) {
            room.phase = Phase::Map;
            room.rewardNodeType = -1;
            return true;
        }
        if (room.phase == Phase::CardReward &&
            (c.action == Action::ChooseCardReward || c.action == Action::SkipCardReward)) {
            if (actor < 0 || actor > 1 || room.players[actor].rewardChosen)
                return reject(error, "你已经选择过本次奖励。");
            auto& rewards = room.players[actor].cardRewards;
            if (c.action == Action::ChooseCardReward) {
                if (c.value < 0 || static_cast<std::size_t>(c.value) >= rewards.size())
                    return reject(error, "卡牌奖励编号无效。");
                room.players[actor].deck.push_back(rewards[static_cast<std::size_t>(c.value)]);
                room.players[actor].upgraded.push_back(false);
            }
            room.players[actor].rewardChosen = true;
            if (room.players[0].rewardChosen && room.players[1].rewardChosen) finishReward();
            return true;
        }
        if (room.phase == Phase::RelicReward && c.action == Action::ChooseRelicReward) {
            if (c.value < 0 || static_cast<std::size_t>(c.value) >= room.relicRewards.size())
                return reject(error, "遗物奖励编号无效。");
            if (room.rewardChooser < 0 || room.rewardChooser > 1 || actor != room.rewardChooser)
                return reject(error, "现在不是你的遗物选择顺序。");
            room.players[actor].relics.push_back(room.relicRewards[static_cast<std::size_t>(c.value)]);
            room.relicRewards.erase(room.relicRewards.begin() + c.value);
            if (room.rewardChooser == 0 && !room.relicRewards.empty()) room.rewardChooser = 1;
            else finishReward();
            return true;
        }
        if (room.phase != Phase::Fighting || !battle)
            return reject(error, "当前没有可执行的战斗操作。");
        bool ok = false;
        if (c.action == Action::Play) ok = battle->play(room, actor, c.value, c.target, error);
        else if (c.action == Action::End) ok = battle->endTurn(room, actor, error);
        else return reject(error, "当前阶段不能执行这个操作。");
        if (ok && room.phase == Phase::Won && room.rewardNodeType != 4)
            prepareCardRewards();
        return ok;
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
bool BattleSync::chooseMapNode(int nodeId) { return impl_->submit(Action::ChooseMapNode, nodeId); }
bool BattleSync::chooseCardReward(int index) { return impl_->submit(Action::ChooseCardReward, index); }
bool BattleSync::skipCardReward() { return impl_->submit(Action::SkipCardReward); }
bool BattleSync::chooseRelicReward(int index) { return impl_->submit(Action::ChooseRelicReward, index); }
bool BattleSync::continueRoom() { return impl_->submit(Action::ContinueRoom); }
}  // namespace net
