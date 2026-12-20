#pragma once
#ifndef BOT_PLAYER_H
#define BOT_PLAYER_H
#include "blackjack/Iplayer.hpp"
#include "blackjack/event.hpp"
namespace blackjack
{
    class Bot_Player : public IPlayer, public IGameObserver
    {
    private:
        int running_count = 0;
        int countCard(const Card &card) const;
        float getTrueCount(const ITable &table) const;

    public:
        Bot_Player() {};
        ~Bot_Player() = default;
        const char *name() const override;
        int bet(const ITable &table, int seat) override;
        Answer insurance(const ITable &table, int seat) override;
        Move play(const ITable &table, int seat, int hand, const HandState &state, std::span<const Card> dealer_up) override;
        void onEvent(const GameEvent &event, const ITable &table) override;
        bool isSoftHand(std::span<const Card> cards) const;
    };
}
#endif