#include "network/CommandCodec.h"

#include <document.h>
#include <stringbuffer.h>
#include <writer.h>

#include <cstring>
#include <utility>

namespace net {
namespace CommandCodec {
namespace {
using namespace rapidjson;
using JsonWriter = Writer<StringBuffer>;
constexpr int kVersion = 1;
constexpr int kMaxId = 100000000;
const char* const kActions[] = {"choose", "ready", "start", "play", "end"};

void field(JsonWriter& w, const char* key, int value) {
    w.Key(key);
    w.Int(value);
}
void field(JsonWriter& w, const char* key, const std::string& value) {
    w.Key(key);
    w.String(value.data(), static_cast<SizeType>(value.size()));
}

bool readInt(const Value& v, const char* key, int& n, int max = 1000000) {
    if (!v.HasMember(key) || !v[key].IsInt()) return false;
    n = v[key].GetInt();
    return n >= 0 && n <= max;
}
bool textValue(const Value& v, std::string& out, SizeType max = 384) {
    if (!v.IsString() || v.GetStringLength() > max ||
        std::strlen(v.GetString()) != v.GetStringLength()) return false;
    out.assign(v.GetString(), v.GetStringLength());
    return true;
}
bool readText(const Value& v, const char* key, std::string& out, SizeType max = 384) {
    return v.HasMember(key) && textValue(v[key], out, max);
}
bool parse(const std::string& body, Document& d, SizeType fields) {
    if (body.empty() || body.size() > 65536 || body.find('\0') != std::string::npos)
        return false;
    // 迭代解析避免超深输入递归耗尽栈。先验证结构，再访问成员。
    d.Parse<kParseIterativeFlag | kParseValidateEncodingFlag>(body.c_str());
    int v;
    return !d.HasParseError() && d.IsObject() && d.MemberCount() == fields &&
           readInt(d, "v", v) && v == kVersion;
}

void writePlayer(JsonWriter& w, const PlayerView& p) {
    w.StartObject();
    field(w, "hero", p.hero);
    field(w, "ready", p.ready ? 1 : 0);
    field(w, "hp", p.hp);
    field(w, "maxHp", p.maxHp);
    field(w, "block", p.block);
    field(w, "energy", p.energy);
    field(w, "draw", p.draw);
    field(w, "discard", p.discard);
    field(w, "status", p.status);
    w.Key("hand");
    w.StartArray();
    for (const auto& c : p.hand) {
        w.StartObject();
        field(w, "id", c.id);
        field(w, "name", c.name);
        field(w, "cost", c.cost);
        field(w, "effect", c.effect);
        w.EndObject();
    }
    w.EndArray();
    w.EndObject();
}

bool readPlayer(const Value& v, PlayerView& p) {
    int ready;
    if (!v.IsObject() || v.MemberCount() != 10 ||
        !readInt(v, "hero", p.hero, 1) || !readInt(v, "ready", ready, 1) ||
        !readInt(v, "hp", p.hp) || !readInt(v, "maxHp", p.maxHp) || p.hp > p.maxHp ||
        !readInt(v, "block", p.block) || !readInt(v, "energy", p.energy) ||
        !readInt(v, "draw", p.draw) || !readInt(v, "discard", p.discard) ||
        !readText(v, "status", p.status) || !v.HasMember("hand") ||
        !v["hand"].IsArray() || v["hand"].Size() > 10) return false;
    p.ready = ready != 0;
    const auto& cards = v["hand"];
    for (SizeType i = 0; i < cards.Size(); ++i) {
        const auto& item = cards[i];
        HandCard c;
        if (!item.IsObject() || item.MemberCount() != 4 ||
            !readText(item, "id", c.id, 64) || c.id.empty() ||
            !readText(item, "name", c.name, 96) || c.name.empty() ||
            !readInt(item, "cost", c.cost) || !readText(item, "effect", c.effect))
            return false;
        p.hand.push_back(std::move(c));
    }
    return true;
}
}  // namespace

std::string encode(const Command& c) {
    StringBuffer buf;
    JsonWriter w(buf);
    const auto index = static_cast<unsigned>(c.action);
    if (index >= sizeof(kActions) / sizeof(*kActions)) return {};
    w.StartObject();
    field(w, "v", kVersion);
    field(w, "type", kActions[index]);
    field(w, "rev", c.revision);
    field(w, "request", c.request);
    field(w, "value", c.value);
    field(w, "target", c.target);
    w.EndObject();
    return buf.GetString();
}

bool decode(const std::string& body, Command& out) {
    Document d;
    Command c;
    std::string type;
    if (!parse(body, d, 6) || !readText(d, "type", type, 12) ||
        !readInt(d, "rev", c.revision, kMaxId) ||
        !readInt(d, "request", c.request, kMaxId) || c.request == 0 ||
        !readInt(d, "value", c.value) || !readInt(d, "target", c.target)) return false;
    for (unsigned i = 0; i < sizeof(kActions) / sizeof(*kActions); ++i) {
        if (type == kActions[i]) {
            c.action = static_cast<Action>(i);
            out = c;
            return true;
        }
    }
    return false;
}

std::string encode(const Snapshot& s) {
    StringBuffer buf;
    JsonWriter w(buf);
    const auto& r = s.room;
    w.StartObject();
    field(w, "v", kVersion);
    field(w, "type", "state");
    field(w, "ack", s.ack);
    field(w, "error", s.error);
    field(w, "rev", r.revision);
    field(w, "phase", static_cast<int>(r.phase));
    field(w, "round", r.round);
    field(w, "active", r.active);
    field(w, "enemy", r.enemy);
    field(w, "intent", r.intent);
    field(w, "enemyStatus", r.enemyStatus);
    field(w, "enemyHp", r.enemyHp);
    field(w, "enemyMaxHp", r.enemyMaxHp);
    field(w, "enemyBlock", r.enemyBlock);
    w.Key("players");
    w.StartArray();
    for (const auto& p : r.players) writePlayer(w, p);
    w.EndArray();
    w.Key("log");
    w.StartArray();
    for (const auto& line : r.log) w.String(line.c_str());
    w.EndArray();
    w.EndObject();
    return buf.GetString();
}

bool decode(const std::string& body, Snapshot& out) {
    Document d;
    Snapshot s;
    auto& r = s.room;
    std::string type;
    int phase;
    if (!parse(body, d, 16) || !readText(d, "type", type, 12) || type != "state" ||
        !readInt(d, "ack", s.ack, kMaxId) || !readText(d, "error", s.error) ||
        !readInt(d, "rev", r.revision, kMaxId) || !readInt(d, "phase", phase, 3) ||
        !readInt(d, "round", r.round) || !readInt(d, "active", r.active, 1) ||
        !readText(d, "enemy", r.enemy, 96) || !readText(d, "intent", r.intent) ||
        !readText(d, "enemyStatus", r.enemyStatus) ||
        !readInt(d, "enemyHp", r.enemyHp) || !readInt(d, "enemyMaxHp", r.enemyMaxHp) ||
        r.enemyHp > r.enemyMaxHp || !readInt(d, "enemyBlock", r.enemyBlock) ||
        !d.HasMember("players") || !d["players"].IsArray() || d["players"].Size() != 2 ||
        !readPlayer(d["players"][0], r.players[0]) || !readPlayer(d["players"][1], r.players[1]) ||
        !d.HasMember("log") || !d["log"].IsArray() || d["log"].Size() > 12) return false;
    r.phase = static_cast<Phase>(phase);
    for (SizeType i = 0; i < d["log"].Size(); ++i) {
        std::string line;
        if (!textValue(d["log"][i], line)) return false;
        r.log.push_back(std::move(line));
    }
    out = std::move(s);
    return true;
}
}  // namespace CommandCodec
}  // namespace net
