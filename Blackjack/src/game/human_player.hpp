/** @file human_player.hpp
 * @brief Human decisions stored between frames.
 */
#pragma once
#ifndef HUMAN_PLAYER_H
#define HUMAN_PLAYER_H
#include "blackjack/Iplayer.hpp"
namespace blackjack
{
    /**
     * @brief Represents a human player at the Blackjack table.
     *
     * Stores the decisions received from the graphical interface
     * and provides them through the common player interface.
     */
    class HumanPlayer : public IPlayer
    {
    private:
        Move wanted_move; ///< Pending action.
        int wanted_bet; ///< Pending wager.
        Answer wanted_insurance; ///< Pending insurance decision.

    public:
        /** @brief Starts with no pending decisions. */
        HumanPlayer() : wanted_move{}
        {
            wanted_move.action = Action::None;
            wanted_move.amount = 1;
            wanted_bet = kBetPending;
            wanted_insurance = Answer::None;
        };
        /** @brief Releases the player state. */
        ~HumanPlayer() = default;

        /**
         * @brief Stores the next move.
         * @param movimiento Move selected by the human player.
         */
        void setMove(Move movimiento);
        /**
         * @brief Stores the next wager.
         * @param cantidad Number of chips selected.
         */
        void setBet(int cantidad);
        /**
         * @brief Stores the insurance decision.
         * @param respuesta Decision on insurance.
         */
        void setInsurance(Answer respuesta);

        /** @brief Identifies the human player.
         * @return Display name; stays valid while the player exists. */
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