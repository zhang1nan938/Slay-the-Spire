//管理牌堆
#pragma once

#include <algorithm>
#include <cstddef>
#include <random>
#include <string>
#include <vector>

namespace battle {

class CardPile {
public:
    using CardId = std::string;

    void initialize(const std::vector<CardId>& deck, unsigned int seed)
    {
        drawPile_ = deck;
        hand_.clear();
        discardPile_.clear();
        exhaustPile_.clear();
        random_.seed(seed);
        std::shuffle(drawPile_.begin(), drawPile_.end(), random_);
        handCostDelta_.clear();
    }

    bool drawOne(CardId& result)
    {
        if (hand_.size() >= 10) return false;

        if (drawPile_.empty() && !discardPile_.empty()) {
            drawPile_.swap(discardPile_);
            std::shuffle(drawPile_.begin(), drawPile_.end(), random_);
        }

        if (drawPile_.empty()) return false;

        result = drawPile_.back();
        drawPile_.pop_back();
        hand_.push_back(result);
        handCostDelta_.push_back(0);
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
        if (hand_.size() < 10) {
            hand_.push_back(id);
            handCostDelta_.push_back(0);
        }
        else discardPile_.push_back(id);
    }

    bool removeFromHand(std::size_t index)
    {
        if (index >= hand_.size()) return false;
        hand_.erase(hand_.begin() + index);
        handCostDelta_.erase(handCostDelta_.begin() + index);
        return true;
    }

    bool discardFromHand(std::size_t index)
    {
        if (index >= hand_.size()) return false;
        discardPile_.push_back(hand_[index]);
        return removeFromHand(index);
    }

    bool exhaustFromHand(std::size_t index)
    {
        if (index >= hand_.size()) return false;
        const auto id = hand_[index];
        exhaustPile_.push_back(id);
        return removeFromHand(index);
    }

    bool moveFromHandToDiscard(std::size_t index)
    {
        return discardFromHand(index);
    }

    int getHandCostDelta(std::size_t index) const
    {
        return index < handCostDelta_.size() ? handCostDelta_[index] : 0;
    }

    void reduceHandCost(std::size_t index, int amount = 1)
    {
        if (index < handCostDelta_.size()) {
            handCostDelta_[index] -= (std::max)(0, amount);
        }
    }

    // 出牌正在结算时暂时不在任何牌堆；结算完才放入这里。
    void finishPlayedCard(const CardId& id, bool exhaust)
    {
        if (exhaust) exhaustPile_.push_back(id);
        else discardPile_.push_back(id);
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
    std::vector<int> handCostDelta_;
    std::mt19937 random_{};
};

} // namespace battle
