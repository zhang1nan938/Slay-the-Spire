#include "TestRunner.h"
#include "network/BattleSync.h"
#include "network/CommandCodec.h"
#include "network/NetworkTransport.h"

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
    void begin() {
        CHECK(host.ready(true));
        CHECK(guest.ready(true));
        settle();
        CHECK(host.start());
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
    CHECK(!CommandCodec::decode(R"({"v":3,"type":"play","rev":2,"request":4,"value":3,"target":0})", after));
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
    CHECK(client.send(R"({"v":2,"type":"hello"})"));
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
    CHECK(host.ready(true) && host.start() && host.endTurn());
    read(); read(); read();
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
        const int rev = state.revision;
        if (costly >= 0 && !exhausted) {
            const auto prior = serialized(state);
            CHECK(actor.play(costly) == (who == 1));
            p.settle();
            CHECK(!actor.message().empty());
            CHECK(prior == serialized(state));
            exhausted = true;
        }
        if (pick >= 0) {
            CHECK(actor.play(pick));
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
    CHECK(p.host.state().phase == Phase::Map || p.host.state().phase == Phase::CardReward);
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

int main() { return test::runAll(); }
