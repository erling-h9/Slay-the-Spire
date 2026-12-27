#pragma once

#include <algorithm>
#include <cstddef>
#include <limits>
#include <random>
#include <string>
#include <vector>

namespace battle {

class CardPile {
public:
    using CardId = std::string;
    using InstanceId = std::size_t;
    static constexpr InstanceId noInstance() { return (std::numeric_limits<InstanceId>::max)(); }
    enum class PileSource { Hand, DrawPile, DiscardPile };
    struct CardChoice {
        PileSource source;
        std::size_t index;
        CardId id;
        InstanceId instance = noInstance();
    };

    void initialize(const std::vector<CardId>& deck, unsigned int seed)
    {
        initialize(deck, seed, [](std::size_t, const CardId&) { return false; });
    }

    template<class IsInnate>
    void initialize(const std::vector<CardId>& deck, unsigned int seed, IsInnate isInnate)
    {
        instances_.clear();
        drawInstances_.clear();
        handInstances_.clear();
        discardInstances_.clear();
        exhaustInstances_.clear();
        drawPile_.clear();
        hand_.clear();
        discardPile_.clear();
        exhaustPile_.clear();
        random_.seed(seed);
        std::vector<InstanceId> innate;
        for (InstanceId i = 0; i < deck.size(); ++i) {
            instances_.push_back({deck[i], 0, false});
            if (isInnate(i, deck[i])) innate.push_back(i);
            else drawInstances_.push_back(i);
        }
        std::shuffle(drawInstances_.begin(), drawInstances_.end(), random_);
        std::shuffle(innate.begin(), innate.end(), random_);
        drawInstances_.insert(drawInstances_.end(), innate.begin(), innate.end());
        openingDrawCount_ = (std::max)(5, static_cast<int>((std::min)(innate.size(), std::size_t{10})));
        rebuildDrawPile();
    }

    void drawOpeningHand() { draw(openingDrawCount_ - static_cast<int>(hand_.size())); }

    bool drawOne(CardId& result)
    {
        if (hand_.size() >= 10) return false;
        if (drawInstances_.empty() && !discardInstances_.empty()) {
            drawInstances_.swap(discardInstances_);
            discardPile_.clear();
            std::shuffle(drawInstances_.begin(), drawInstances_.end(), random_);
            rebuildDrawPile();
        }
        if (drawInstances_.empty()) return false;
        const auto instance = drawInstances_.back();
        drawInstances_.pop_back();
        drawPile_.pop_back();
        result = instances_[instance].id;
        hand_.push_back(result);
        handInstances_.push_back(instance);
        return true;
    }

    void draw(int count, int handLimit = 10)
    {
        handLimit = (std::min)(handLimit, 10);
        while (count > 0 && static_cast<int>(hand_.size()) < handLimit) {
            CardId id;
            if (!drawOne(id)) break;
            --count;
        }
    }

    void addCardToHand(const CardId& id)
    {
        const auto instance = instances_.size();
        instances_.push_back({id, 0, false});
        if (hand_.size() < 10) {
            hand_.push_back(id);
            handInstances_.push_back(instance);
        } else finishPlayedCard(instance, false);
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
    bool moveFromHandToDiscard(std::size_t index) { return discardFromHand(index); }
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
        delta = static_cast<int>((std::max)(-100000LL, static_cast<long long>(delta) - amount));
    }
    bool isHandCardFreeThisTurn(std::size_t index) const
    {
        const auto instance = getHandInstance(index);
        return instance != noInstance() && instances_[instance].freeThisTurn;
    }
    void clearHandFreeThisTurn()
    {
        for (auto& instance : instances_) instance.freeThisTurn = false;
    }

    template<class Matches>
    std::vector<CardChoice> findChoices(Matches matches) const
    {
        std::vector<CardChoice> choices;
        auto append = [&](PileSource source, const std::vector<InstanceId>& pile) {
            for (std::size_t i = 0; i < pile.size(); ++i) {
                const auto instance = pile[i];
                if (matches(instances_[instance].id))
                    choices.push_back({source, i, instances_[instance].id, instance});
            }
        };
        append(PileSource::Hand, handInstances_);
        append(PileSource::DrawPile, drawInstances_);
        append(PileSource::DiscardPile, discardInstances_);
        return choices;
    }

    bool moveChoiceToHandFreeThisTurn(const CardChoice& choice)
    {
        std::vector<InstanceId>* instances = nullptr;
        std::vector<CardId>* cards = nullptr;
        switch (choice.source) {
        case PileSource::Hand: instances = &handInstances_; cards = &hand_; break;
        case PileSource::DrawPile: instances = &drawInstances_; cards = &drawPile_; break;
        case PileSource::DiscardPile: instances = &discardInstances_; cards = &discardPile_; break;
        }
        if (!instances || choice.index >= instances->size() ||
            (*instances)[choice.index] != choice.instance ||
            (*cards)[choice.index] != choice.id) return false;
        if (choice.source != PileSource::Hand) {
            if (hand_.size() >= 10) return false;
            handInstances_.push_back(choice.instance);
            hand_.push_back(choice.id);
            instances->erase(instances->begin() + choice.index);
            cards->erase(cards->begin() + choice.index);
        }
        instances_[choice.instance].freeThisTurn = true;
        return true;
    }

    void finishPlayedCard(InstanceId instance, bool exhaust)
    {
        if (instance >= instances_.size()) return;
        instances_[instance].freeThisTurn = false;
        if (exhaust) {
            exhaustInstances_.push_back(instance);
            exhaustPile_.push_back(instances_[instance].id);
        } else {
            discardInstances_.push_back(instance);
            discardPile_.push_back(instances_[instance].id);
        }
    }
    void finishPlayedCard(const CardId& id, bool exhaust)
    {
        const auto instance = instances_.size();
        instances_.push_back({id, 0, false});
        finishPlayedCard(instance, exhaust);
    }
    template<class ShouldRetain>
    void endTurn(ShouldRetain shouldRetain)
    {
        for (std::size_t i = hand_.size(); i > 0; --i)
            if (!shouldRetain(hand_[i - 1])) discardFromHand(i - 1);
        clearHandFreeThisTurn();
    }
    const std::vector<CardId>& getHand() const { return hand_; }
    const std::vector<CardId>& getDrawPile() const { return drawPile_; }
    const std::vector<CardId>& getDiscardPile() const { return discardPile_; }
    const std::vector<CardId>& getExhaustPile() const { return exhaustPile_; }

private:
    struct Instance { CardId id; int costDelta; bool freeThisTurn; };
    void rebuildDrawPile()
    {
        drawPile_.clear();
        for (auto instance : drawInstances_) drawPile_.push_back(instances_[instance].id);
    }
    std::vector<Instance> instances_;
    std::vector<InstanceId> drawInstances_, handInstances_, discardInstances_, exhaustInstances_;
    std::vector<CardId> drawPile_, hand_, discardPile_, exhaustPile_;
    int openingDrawCount_ = 5;
    std::mt19937 random_{};
};

} // namespace battle
