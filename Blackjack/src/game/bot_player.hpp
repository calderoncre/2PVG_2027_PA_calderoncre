#pragma once
#ifndef BOT_PLAYER_H
#define BOT_PLAYER_H
#include "blackjack/Iplayer.hpp"
namespace blackjack
{
    class Bot_Player : public IPlayer
    {
    private:
    public:
        Bot_Player() {};
        ~Bot_Player() = default;

        void setMove(Move movimiento);
        void setBet(int cantidad);
        void setInsurance(Answer respuesta);

        const char *name() const override;

        int bet(const ITable &table, int seat) override;

        Answer insurance(const ITable &table, int seat) override;

        Move play(const ITable &table, int seat, int hand,
                  const HandState &state, std::span<const Card> dealer_up) override;
    };
}
#endif