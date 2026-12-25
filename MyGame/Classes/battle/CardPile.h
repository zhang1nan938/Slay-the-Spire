//管理牌堆
#pragma once

#include <algorithm>
#include <cstddef>
#include <random>
#include <limits>
#include <numeric>
#include <string>
#include <vector>

namespace battle {

class CardPile {
public:
    using CardId = std::string;
    using InstanceId = std::size_t;
    static constexpr InstanceId noInstance() { return (std::numeric_limits<InstanceId>::max)(); }

    void initialize(const std::vector<CardId>& deck, unsigned int seed)
    {
        instances_.clear();
        for (const auto& id : deck) instances_.push_back({id, 0});
        drawInstances_.resize(deck.size());
        std::iota(drawInstances_.begin(), drawInstances_.end(), InstanceId{0});
        discardInstances_.clear();
        handInstances_.clear();
        hand_.clear();
        discardPile_.clear();
        exhaustPile_.clear();
        random_.seed(seed);
        shuffleDrawPile();
    }

    bool drawOne(CardId& result)
    {
        if (hand_.size() >= 10) return false;

        if (drawPile_.empty() && !discardPile_.empty()) {
            drawInstances_.swap(discardInstances_);
            discardPile_.clear();
            shuffleDrawPile();
        }

        if (drawPile_.empty()) return false;

        result = drawPile_.back();
        drawPile_.pop_back();
        hand_.push_back(result);
        handInstances_.push_back(drawInstances_.back());
        drawInstances_.pop_back();
        return true;
    }

    void draw(int count, int handLimit = 10)
    {
        handLimit = std::min(handLimit, 10);
        while (count > 0 && static_cast<int>(hand_.size()) < handLimit) {
            CardId id;
            if (!drawOne(id)) break;
            --count;
        }
    }

    // 生成牌：满手时进入弃牌堆，不改变永久牌组。
    void addCardToHand(const CardId& id)
    {
        const auto instance = instances_.size();
        instances_.push_back({id, 0});
        if (hand_.size() < 10) {
            hand_.push_back(id);
            handInstances_.push_back(instance);
        } else {
            finishPlayedCard(instance, false);
        }
    }

    bool removeFromHand(std::size_t index)
    {
        if (index >= hand_.size()) return false;
        hand_.erase(hand_.begin() + index);
        handInstances_.erase(handInstances_.begin() + index);
        return true;
    }

    bool discardFromHand(std::size_t index)
    {
        if (index >= hand_.size()) return false;
        finishPlayedCard(handInstances_[index], false);
        return removeFromHand(index);
    }

    bool exhaustFromHand(std::size_t index)
    {
        if (index >= hand_.size()) return false;
        finishPlayedCard(handInstances_[index], true);
        return removeFromHand(index);
    }

    bool moveFromHandToDiscard(std::size_t index)
    {
        return discardFromHand(index);
    }

    InstanceId getHandInstance(std::size_t index) const
    {
        return index < handInstances_.size() ? handInstances_[index] : noInstance();
    }

    int getHandCostDelta(std::size_t index) const
    {
        const auto instance = getHandInstance(index);
        return instance == noInstance() ? 0 : instances_[instance].costDelta;
    }

    void reduceHandCost(std::size_t index, int amount = 1)
    {
        const auto instance = getHandInstance(index);
        if (instance == noInstance() || amount <= 0) return;
        auto& delta = instances_[instance].costDelta;
        delta = static_cast<int>((std::max)(-100000LL,
            static_cast<long long>(delta) - amount));
    }

    // 结算完毕后，把同一个实例放回牌堆。
    void finishPlayedCard(InstanceId instance, bool exhaust)
    {
        if (instance >= instances_.size()) return;
        if (exhaust) {
            exhaustPile_.push_back(instances_[instance].id);
        } else {
            discardInstances_.push_back(instance);
            discardPile_.push_back(instances_[instance].id);
        }
    }

    void finishPlayedCard(const CardId& id, bool exhaust)
    {
        const auto instance = instances_.size();
        instances_.push_back({id, 0});
        finishPlayedCard(instance, exhaust);
    }

    template<class ShouldRetain>
    void endTurn(ShouldRetain shouldRetain)
    {
        for (std::size_t i = hand_.size(); i > 0; --i) {
            if (!shouldRetain(hand_[i - 1])) discardFromHand(i - 1);
        }
    }

    const std::vector<CardId>& getHand() const { return hand_; }
    const std::vector<CardId>& getDrawPile() const { return drawPile_; }
    const std::vector<CardId>& getDiscardPile() const { return discardPile_; }
    const std::vector<CardId>& getExhaustPile() const { return exhaustPile_; }

private:
    std::vector<CardId> drawPile_;
    std::vector<CardId> hand_;
    std::vector<CardId> discardPile_;
    std::vector<CardId> exhaustPile_;
    struct Instance {
        CardId id;
        int costDelta;
    };

    void shuffleDrawPile()
    {
        std::shuffle(drawInstances_.begin(), drawInstances_.end(), random_);
        drawPile_.clear();
        for (auto instance : drawInstances_) {
            drawPile_.push_back(instances_[instance].id);
        }
    }

    std::vector<Instance> instances_;
    std::vector<InstanceId> drawInstances_;
    std::vector<InstanceId> handInstances_;
    std::vector<InstanceId> discardInstances_;
    std::mt19937 random_{};
};

} // namespace battle
