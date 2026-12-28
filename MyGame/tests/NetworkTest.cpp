#include "TestRunner.h"
#include "content/RunRules.h"
#include "network/BattleSync.h"
#include "network/CommandCodec.h"
#include "network/NetworkTransport.h"

#include <algorithm>
#include <thread>
#include <chrono>

using namespace net;
using namespace std::chrono;

template<class A, class B, class Predicate>
void pump(A& host, B& guest, Predicate done) {
    const auto deadline = steady_clock::now() + seconds(4);
    while (!done() && steady_clock::now() < deadline) {
        host.poll();
        guest.poll();
        std::this_thread::sleep_for(milliseconds(1));
    }
    CHECK(done());
}

std::string serialized(const RoomState& state) {
    return CommandCodec::encode(Snapshot{state, 0, ""});
}

struct Pair {
    BattleSync host, guest;
    Pair() {
        CHECK(host.host(0));
        CHECK(guest.join("127.0.0.1", host.localPort()));
        pump(host, guest, [&] { return host.link() == Link::Online && guest.link() == Link::Online; });
        CHECK(host.seat() == 0 && guest.seat() == 1);
    }
    void settle() {
        pump(host, guest, [&] {
            return !guest.pending() && guest.state().revision == host.state().revision;
        });
        CHECK(serialized(host.state()) == serialized(guest.state()));
    }
    int firstBattleNode() const {
        const auto& state = host.state();
        for (int id : state.mapOptions) {
            for (const auto& node : state.map) {
                if (node.id == id && (node.type == 0 || node.type == 1)) return id;
            }
        }
        return state.mapOptions.empty() ? -1 : state.mapOptions.front();
    }
    void beginMap() {
        CHECK(host.ready(true));
        CHECK(guest.ready(true));
        settle();
        CHECK(host.start());
        settle();
        CHECK(host.state().phase == Phase::Map);
    }
    void begin() {
        beginMap();
        const int node = firstBattleNode();
        CHECK(node >= 0 && host.chooseMapNode(node));
        settle();
        CHECK(host.state().phase == Phase::Fighting);
    }
};

TEST_CASE(codecChecksDataBeforePublishing) {
    Command before{Action::Play, 2, 3, 0, 4}, after;
    const auto json = CommandCodec::encode(before);
    CHECK(CommandCodec::decode(json, after));
    CHECK(after.action == Action::Play && after.value == 3 && after.request == 4);
    CHECK(!CommandCodec::decode(json + "trailing", after));
    CHECK(!CommandCodec::decode(json + std::string(1, '\0'), after));
    CHECK(!CommandCodec::decode(R"({"v":2,"type":"play","rev":2,"request":4,"value":3,"target":0})", after));
    CHECK(!CommandCodec::decode(R"({"v":1,"type":"play","rev":2,"request":4,"value":3,"actor":0,"target":0})", after));
    CHECK(!CommandCodec::decode(R"({"v":1,"type":"play","rev":2,"request":4,"value":false,"target":0})", after));
    CHECK(!CommandCodec::decode(std::string(40000, '['), after));
    Snapshot valid, result;
    valid.room.log = {"测试中文、引号\"和换行\n"};
    valid.room.players[0].hand.push_back({"strike", "打击", "伤害 6", 1});
    CHECK(CommandCodec::decode(CommandCodec::encode(valid), result));
    CHECK(result.room.log == valid.room.log);
    valid.room.players[0].hand.resize(11);
    CHECK(!CommandCodec::decode(CommandCodec::encode(valid), result));
    CHECK(result.room.players[0].hand.size() == 1);
}

TEST_CASE(readyAndAuthority) {
    Pair p;
    CHECK(!p.host.start());
    CHECK(p.guest.selectHero(0));
    CHECK(!p.guest.ready(true));
    CHECK(p.host.selectHero(1));
    p.settle();
    CHECK(p.host.state().players[0].hero == 1 && p.guest.state().players[1].hero == 0);
    CHECK(p.guest.ready(true));
    p.settle();
    CHECK(!p.host.start());
    CHECK(p.guest.selectHero(1));
    p.settle();
    CHECK(!p.guest.message().empty() && p.host.state().players[1].hero == 0);
    CHECK(p.guest.ready(false));
    p.settle();
    CHECK(!p.host.state().players[1].ready);
    CHECK(p.host.ready(true) && p.guest.ready(true));
    p.settle();
    CHECK(p.guest.start());
    p.settle();
    CHECK(!p.guest.message().empty() && p.guest.state().phase == Phase::Lobby);
    CHECK(p.host.start());
    p.settle();
    CHECK(p.host.state().phase == Phase::Map);
    const auto old = serialized(p.host.state());
    CHECK(!p.host.play(0, 1));
    CHECK(!p.host.play(88));
    CHECK(p.guest.play(0));
    p.settle();
    CHECK(!p.guest.message().empty() && serialized(p.host.state()) == old);
    p.guest.leave();
    pump(p.host, p.guest, [&] { return p.host.link() == Link::Disconnected; });
    CHECK(!p.host.endTurn());
    p.host.leave();
    CHECK(p.host.link() == Link::Offline && p.host.state().phase == Phase::Lobby);
}

TEST_CASE(staleIndexAndRepeatedRequestDoNotConsumeCards) {
    BattleSync host;
    NetworkTransport client;
    CHECK(host.host(0) && client.connect("127.0.0.1", host.localPort()));
    pump(host, client, [&]{return client.state() == NetworkTransport::State::Connected;});
    CHECK(client.send(R"({"v":1,"type":"hello"})"));
    auto read = [&]() {
        std::string body;
        pump(host, client, [&]{return !body.empty() || client.receive(body);});
        Snapshot s;
        CHECK(CommandCodec::decode(body, s));
        return s;
    };
    CHECK(read().room.revision == 0);
    CHECK(client.send(CommandCodec::encode(Command{Action::Ready,0,1,0,1})));
    CHECK(read().room.players[1].ready);
    CHECK(host.ready(true));
    read();
    CHECK(host.start());
    read();
    CHECK(host.state().phase == Phase::Map);
    int battleNode = -1;
    for (int id : host.state().mapOptions) {
        for (const auto& node : host.state().map) {
            if (node.id == id && node.type == 0) battleNode = id;
        }
        if (battleNode >= 0) break;
    }
    CHECK(battleNode >= 0 && host.chooseMapNode(battleNode));
    read();
    CHECK(host.endTurn());
    read();
    const auto old = serialized(host.state());
    Command c{Action::Play, host.state().revision - 1, 0, 0, 2};
    CHECK(client.send(CommandCodec::encode(c)));
    CHECK(!read().error.empty());
    CHECK(serialized(host.state()) == old);
    c.revision++;
    c.request++;
    CHECK(client.send(CommandCodec::encode(c)));
    CHECK(read().error.empty());
    const auto updated = serialized(host.state());
    CHECK(old != updated);
    c.revision++;
    CHECK(client.send(CommandCodec::encode(c)));
    CHECK(!read().error.empty());
    CHECK(serialized(host.state()) == updated);
    CHECK(client.send("bad json"));
    pump(host, client, [&]{return host.link() == Link::Disconnected;});
}

TEST_CASE(completeCooperativeVictory) {
    Pair p;
    p.begin();
    int plays[2] = {};
    bool exhausted = false;
    for (int i = 0; i < 200 && p.host.state().phase == Phase::Fighting; ++i) {
        const auto& state = p.host.state();
        int who = state.active;
        auto& actor = who == 0 ? p.host : p.guest;
        const auto& hero = state.players[who];
        int pick = -1, best = 0, costly = -1;
        for (int j = 0; j < static_cast<int>(hero.hand.size()); ++j) {
            const auto& card = hero.hand[j];
            if (card.cost > hero.energy) { costly = j; continue; }
            // 真实角色加入联机后，宿主奶龙、队友宿傩各有自己的牌；
            // 测试脚本优先打出攻击牌并避免无脑进入愤怒姿态。
            int score = card.id == "milk_egg_card" ? 8 :
                        card.id == "hachi" ? 7 : card.id == "kai" ? 6 :
                        card.id == "milk_combo" ? 5 : card.id == "strike" ? 4 :
                        card.id == "wrath" ? 0 : 2;
            if (score > best) { best = score; pick = j; }
        }
        int target = 0;
        for (int k = 0; k < static_cast<int>(state.enemies.size()); ++k) {
            if (state.enemies[k].alive) { target = k; break; }
        }
        const int rev = state.revision;
        if (costly >= 0 && !exhausted) {
            const auto prior = serialized(state);
            CHECK(actor.play(costly, target) == (who == 1));
            p.settle();
            CHECK(!actor.message().empty());
            CHECK(prior == serialized(state));
            exhausted = true;
        }
        if (pick >= 0) {
            CHECK(actor.play(pick, target));
            ++plays[who];
        } else {
            CHECK(actor.endTurn());
        }
        p.settle();
        CHECK(state.revision == rev + 1);
    }
    CHECK(exhausted && plays[0] > 0 && plays[1] > 0);
    CHECK(p.host.state().phase == Phase::CardReward && p.guest.state().enemyHp == 0);
    CHECK(p.host.chooseCardReward(0));
    p.settle();
    CHECK(p.guest.chooseCardReward(0));
    p.settle();
    CHECK(p.host.state().phase == Phase::Map);
    CHECK(!p.host.endTurn());
    std::cout << "Victory in round " << p.host.state().round << ", plays "
              << plays[0] << "/" << plays[1] << ", revision " << p.host.state().revision << "\n";
}

TEST_CASE(bothPeersSeeDefeat) {
    Pair p;
    p.begin();
    while (p.host.state().phase == Phase::Fighting && p.host.state().round < 30) {
        auto& active = p.host.state().active == 0 ? p.host : p.guest;
        CHECK(active.endTurn());
        p.settle();
    }
    CHECK(p.host.state().phase == Phase::Lost && p.guest.state().phase == Phase::Lost);
    p.host.leave();
    pump(p.host, p.guest, [&]{return p.guest.link() == Link::Disconnected;});
    CHECK(p.guest.state().phase == Phase::Lost);
}

bool hasReachableRest(const RoomState& state) {
    std::vector<int> queue = state.mapOptions;
    std::vector<int> visited;
    for (std::size_t head = 0; head < queue.size(); ++head) {
        const int id = queue[head];
        if (std::find(visited.begin(), visited.end(), id) != visited.end()) continue;
        visited.push_back(id);
        for (const auto& node : state.map) {
            if (node.id != id) continue;
            if (node.type == 2) return true;
            for (int next : node.next) queue.push_back(next);
        }
    }
    return false;
}

TEST_CASE(mapStartsWithFullHealthAndRestWorks) {
    Pair p;
    p.beginMap();
    CHECK(p.host.state().players[0].hp == 70 &&
          p.host.state().players[0].maxHp == 70);
    CHECK(p.host.state().players[1].hp == 80 &&
          p.host.state().players[1].maxHp == 80);
    CHECK(!p.host.state().map.empty());
    // Different standard libraries may shuffle the fixed seed differently, so
    // the rest node is not guaranteed to be on the first layer. Check that a
    // rest node is reachable somewhere on the route instead.
    CHECK(hasReachableRest(p.host.state()));
    // The co-op Rest phase uses the same 30% rule as single-player RunRules.
    CHECK(content::restHealAmount(70) == 21);
    CHECK(content::healthAfterRest(40, 70) == 61);
    CHECK(content::healthAfterRest(40, 80) == 64);
    CHECK(content::healthAfterRest(60, 70) == 70);
}

int main() { return test::runAll(); }
