/** @file calita_bot.hpp
 * @brief Basic strategy player with Hi-Lo betting.
 */
#pragma once
#ifndef BOT_PLAYER_H
#define BOT_PLAYER_H
#include "blackjack/Iplayer.hpp"
#include "blackjack/event.hpp"
namespace blackjack
{
    /** @brief Basic strategy player with Hi-Lo betting. */
    class BotPlayer : public IPlayer, public IGameObserver
    {
    public:
        /**
         * @brief Creates a bot with an initial running count of zero.
         */
        BotPlayer() {};

        /**
         * @brief Destroys the bot using the default destructor.
         */
        ~BotPlayer() = default;

        /**
         * @brief Retrieves the bot's name.
         * @return The name used to identify the bot in the game.
         */
        const char *name() const override;

        /**
         * @brief Calculates the initial bet for the current round.
         *
         * Increases the minimum bet according to the true count,
         * respecting the table limits and the available chips.
         * The resulting bet is adjusted to an even amount.
         *
         * @param table Current table state.
         * @param seat Index of the bot's seat.
         * @return The amount to bet, or kSitOut if the bot cannot
         * place a valid bet.
         */
        int bet(const ITable &table, int seat) override;

        /**
         * @brief Determines whether the bot accepts insurance.
         *
         * The current strategy always rejects insurance.
         *
         * @param table Current table state.
         * @param seat Index of the bot's seat.
         * @return Answer::No.
         */
        Answer insurance(const ITable &table, int seat) override;

        /**
         * @brief Selects the next action for the current hand.
         *
         * Applies a simplified Blackjack strategy that considers
         * the hand value, the dealer's visible card and the
         * available actions.
         *
         * Distinguishes between soft and hard hands and evaluates
         * splitting and doubling opportunities.
         *
         * @param table Current table state.
         * @param seat Index of the bot's seat.
         * @param hand Index of the current hand.
         * @param state Current state of the hand.
         * @param dealer_up Visible cards of the dealer.
         * @return The selected move for the current hand.
         */
        Move play(const ITable &table, int seat, int hand,
                  const HandState &state,
                  std::span<const Card> dealer_up) override;

        /**
         * @brief Updates the running count through game events.
         *
         * Counts all player cards and visible dealer cards at
         * the end of each round. Resets the running count
         * whenever a shuffle event is received.
         *
         * @param event Game event received from the controller.
         * @param table Current table state.
         */
        void onEvent(const GameEvent &event,
                     const ITable &table) override;

        /**
         * @brief Determines whether a hand is soft.
         *
         * A hand is soft when an ace can be counted as eleven
         * without exceeding a total value of 21.
         *
         * @param cards Cards belonging to the current hand.
         * @return True if the hand is soft, false otherwise.
         */
        bool isSoftHand(std::span<const Card> cards) const;

    private:
        /// Accumulated Hi-Lo count since the last shuffle.
        int running_count_ = 0;

        /**
         * @brief Calculates the Hi-Lo value of a card.
         *
         * Cards from 2 to 6 increase the count by one.
         * Cards from 7 to 9 have no effect.
         * Tens, face cards and aces decrease the count by one.
         *
         * @param card Card to evaluate.
         * @return The corresponding Hi-Lo value (-1, 0 or 1).
         */
        int countCard(const Card &card) const;

        /**
         * @brief Calculates the true count of the remaining shoe.
         *
         * Divides the running count by the estimated number of
         * remaining decks.
         *
         * @param table Current table state.
         * @return The true count, or zero if the shoe is empty.
         */
        float getTrueCount(const ITable &table) const;
    };
}
#endif