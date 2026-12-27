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
constexpr int kVersion = 2;
constexpr int kMaxId = 100000000;
const char* const kActions[] = {
    "choose", "ready", "start", "play", "end",
    "choose_map", "choose_card_reward", "skip_card_reward",
    "choose_relic_reward", "continue_room"
};

void field(JsonWriter& w, const char* key, int value) {
    w.Key(key);
    w.Int(value);
}
void field(JsonWriter& w, const char* key, const std::string& value) {
    w.Key(key);
    w.String(value.data(), static_cast<SizeType>(value.size()));
}
void writeStrings(JsonWriter& w, const char* key, const std::vector<std::string>& values) {
    w.Key(key);
    w.StartArray();
    for (const auto& value : values) w.String(value.c_str());
    w.EndArray();
}
void writeInts(JsonWriter& w, const char* key, const std::vector<int>& values) {
    w.Key(key);
    w.StartArray();
    for (int value : values) w.Int(value);
    w.EndArray();
}
void writeBools(JsonWriter& w, const char* key, const std::vector<bool>& values) {
    w.Key(key);
    w.StartArray();
    for (bool value : values) w.Int(value ? 1 : 0);
    w.EndArray();
}

bool readInt(const Value& v, const char* key, int& n, int max = 1000000) {
    if (!v.HasMember(key) || !v[key].IsInt()) return false;
    n = v[key].GetInt();
    return n >= 0 && n <= max;
}
bool readSigned(const Value& v, const char* key, int& n, int min, int max) {
    if (!v.HasMember(key) || !v[key].IsInt()) return false;
    n = v[key].GetInt();
    return n >= min && n <= max;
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
bool readStrings(const Value& v, const char* key, std::vector<std::string>& out,
                 SizeType maxCount = 64, SizeType maxText = 128) {
    if (!v.HasMember(key) || !v[key].IsArray() || v[key].Size() > maxCount) return false;
    out.clear();
    for (const auto& item : v[key].GetArray()) {
        std::string value;
        if (!textValue(item, value, maxText)) return false;
        out.push_back(std::move(value));
    }
    return true;
}
bool readBools(const Value& v, const char* key, std::vector<bool>& out,
               SizeType maxCount = 128) {
    if (!v.HasMember(key) || !v[key].IsArray() || v[key].Size() > maxCount) return false;
    out.clear();
    for (const auto& item : v[key].GetArray()) {
        if (!item.IsInt() || (item.GetInt() != 0 && item.GetInt() != 1)) return false;
        out.push_back(item.GetInt() != 0);
    }
    return true;
}
bool readInts(const Value& v, const char* key, std::vector<int>& out,
              SizeType maxCount = 128, int maxValue = 1000000) {
    if (!v.HasMember(key) || !v[key].IsArray() || v[key].Size() > maxCount) return false;
    out.clear();
    for (const auto& item : v[key].GetArray()) {
        if (!item.IsInt() || item.GetInt() < -1 || item.GetInt() > maxValue) return false;
        out.push_back(item.GetInt());
    }
    return true;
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
    writeStrings(w, "deck", p.deck);
    writeBools(w, "upgraded", p.upgraded);
    writeStrings(w, "relics", p.relics);
    writeStrings(w, "cardRewards", p.cardRewards);
    field(w, "rewardChosen", p.rewardChosen ? 1 : 0);
    field(w, "sukunaFingerCount", p.sukunaFingerCount);
    w.EndObject();
}

bool readPlayer(const Value& v, PlayerView& p) {
    int ready;
    int rewardChosen;
    if (!v.IsObject() || v.MemberCount() != 16 ||
        !readInt(v, "hero", p.hero, 1) || !readInt(v, "ready", ready, 1) ||
        !readInt(v, "hp", p.hp) || !readInt(v, "maxHp", p.maxHp) || p.hp > p.maxHp ||
        !readInt(v, "block", p.block) || !readInt(v, "energy", p.energy) ||
        !readInt(v, "draw", p.draw) || !readInt(v, "discard", p.discard) ||
        !readText(v, "status", p.status) || !v.HasMember("hand") ||
        !v["hand"].IsArray() || v["hand"].Size() > 10 ||
        !readStrings(v, "deck", p.deck) || !readBools(v, "upgraded", p.upgraded) ||
        !readStrings(v, "relics", p.relics) ||
        !readStrings(v, "cardRewards", p.cardRewards, 3, 96) ||
        !readInt(v, "rewardChosen", rewardChosen, 1) ||
        !readInt(v, "sukunaFingerCount", p.sukunaFingerCount)) return false;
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
    p.rewardChosen = rewardChosen != 0;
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
    field(w, "mapCurrent", r.mapCurrent);
    field(w, "rewardNodeType", r.rewardNodeType);
    field(w, "rewardChooser", r.rewardChooser);
    w.Key("players");
    w.StartArray();
    for (const auto& p : r.players) writePlayer(w, p);
    w.EndArray();
    writeInts(w, "mapOptions", r.mapOptions);
    w.Key("map");
    w.StartArray();
    for (const auto& node : r.map) {
        w.StartObject();
        field(w, "id", node.id);
        field(w, "type", node.type);
        field(w, "x", node.x);
        field(w, "y", node.y);
        writeInts(w, "next", node.next);
        w.EndObject();
    }
    w.EndArray();
    writeStrings(w, "relicRewards", r.relicRewards);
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
    if (!parse(body, d, 22) || !readText(d, "type", type, 12) || type != "state" ||
        !readInt(d, "ack", s.ack, kMaxId) || !readText(d, "error", s.error) ||
        !readInt(d, "rev", r.revision, kMaxId) || !readInt(d, "phase", phase, 7) ||
        !readInt(d, "round", r.round) || !readInt(d, "active", r.active, 1) ||
        !readText(d, "enemy", r.enemy, 96) || !readText(d, "intent", r.intent) ||
        !readText(d, "enemyStatus", r.enemyStatus) ||
        !readInt(d, "enemyHp", r.enemyHp) || !readInt(d, "enemyMaxHp", r.enemyMaxHp) ||
        r.enemyHp > r.enemyMaxHp || !readInt(d, "enemyBlock", r.enemyBlock) ||
        !readSigned(d, "mapCurrent", r.mapCurrent, -1, kMaxId) ||
        !readSigned(d, "rewardNodeType", r.rewardNodeType, -1, 4) ||
        !readSigned(d, "rewardChooser", r.rewardChooser, -1, 1) ||
        !d.HasMember("players") || !d["players"].IsArray() || d["players"].Size() != 2 ||
        !readPlayer(d["players"][0], r.players[0]) || !readPlayer(d["players"][1], r.players[1]) ||
        !readInts(d, "mapOptions", r.mapOptions) ||
        !d.HasMember("map") || !d["map"].IsArray() || d["map"].Size() > 256 ||
        !readStrings(d, "relicRewards", r.relicRewards, 2, 96) ||
        !d.HasMember("log") || !d["log"].IsArray() || d["log"].Size() > 12) return false;
    r.phase = static_cast<Phase>(phase);
    for (const auto& item : d["map"].GetArray()) {
        MapNodeView node;
        if (!item.IsObject() || item.MemberCount() != 5 ||
            !readInt(item, "id", node.id, kMaxId) ||
            !readInt(item, "type", node.type, 4) ||
            !readInt(item, "x", node.x, 2000) ||
            !readInt(item, "y", node.y, 2000) ||
            !readInts(item, "next", node.next, 8, kMaxId)) return false;
        r.map.push_back(std::move(node));
    }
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
