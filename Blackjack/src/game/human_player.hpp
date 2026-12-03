#pragma once
#ifndef HUMAN_PLAYER_H
#define HUMAN_PLAYER_H
#include "blackjack/Iplayer.hpp"
namespace blackjack
{
    class Human_Player : public IPlayer
    {
    private:
        Move wanted_move;
        int wanted_bet;
        Answer wanted_insurance;

    public:
        Human_Player() : wanted_move{}
        {
            wanted_move.action = Action::None;
            wanted_move.amount = 1;
            wanted_bet = kBetPending;
            wanted_insurance = Answer::None;
        };
        ~Human_Player() = default;

        void setMove(Move movimiento);
        void setBet(int cantidad);
        void setInsurance(Answer respuesta);

        /** @return Display name; stays valid while the player exists. */
        const char *name() const override;
        /**
         * @brief Asks for the bet of a new round (R7).
         *
         * The bet must be even, between table.minBet() and table.maxBet(), and
         * not larger than table.chips(seat). An invalid bet sits the player out.
         *
         * @param table The table.
         * @param seat Seat of this player.
         * @return The bet, kSitOut, or kBetPending if still deciding.
         */
        int bet(const ITable &table, int seat) override;

        /**
         * @brief Asks whether to take insurance (R13, R14).
         * @param table The table.
         * @param seat Seat of this player.
         * @return Answer::Yes, Answer::No, or Answer::None if still deciding.
         */
        Answer insurance(const ITable &table, int seat) override;

        /**
         * @brief Asks for the next action on one of the player's hands.
         *
         * @param table The table.
         * @param seat Seat of this player.
         * @param hand Index of the hand to play.
         * @param state The hand to play.
         * @param dealer_up The dealer's face-up cards, in the order dealt
         *        (empty in Pontoon, where both are face down).
         * @return The move, or a move with Action::None if still deciding.
         */
        Move play(const ITable &table, int seat, int hand,
                  const HandState &state, std::span<const Card> dealer_up) override;
    };
}
#endif