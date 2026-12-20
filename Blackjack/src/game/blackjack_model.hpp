/**
 * @file blackjack_model.hpp
 * @brief Implements the game logic and table state of Blackjack.
 *
 * Manages cards, player hands, bets, dealer actions and round
 * settlement according to the provided game rules.
 *
 * @author Beltran Calderon Crespo
 * @date 2026-12-04
 */
#pragma once
#ifndef BLACKJACK_MODEL
/** @brief Header inclusion guard. */
#define BLACKJACK_MODEL 1

#include <vector>
#include <queue>
#include <random>
#include "blackjack/Imodel.hpp"
#include "game_rules.hpp"

namespace blackjack
{
    /** @brief Stores the cards and state of a single hand. */
    struct HandData
    {
        std::vector<Card> cards; ///< Cards belonging to the hand.
        HandState state{};       ///< Current hand information.
    };
    /** @brief Stores the information associated with a table seat. */
    struct SeatState
    {
        int chips = 0;              ///< Available player chips
        std::vector<HandData> hand; ///< Hands played by the player
        int insurance_bet = 0;      ///< Amount wagered on insurance
        int insurance_result = 0;   ///< Result of the insurance bet
    };

    /**
     * @brief Implements the Blackjack game model
     *
     * Maintains the table state, processes player actions and
     * generates events whenever relevant game changes occur
     */
    class BlackjackModel : public IModel
    {

    public:
        /**
         * @brief Initializes the Blackjack model and its card shoe.
         *
         * @param rules Game rules used throughout the game.
         *              The rules must outlive the model.
         */
        BlackjackModel(const IRules &rules)
            : model_rules_(rules),
              turn_{0},
              players_waiting_{true},
              current_playing_{0},
              hand_count_{0},
              n_active_players_{0},
              current_vuelta_{0},
              current_spot_{0},
              round_settled_{false},
              need_to_shuffle_{true},
              mark_cut_{false}
        {
            initTableSettings();
            generator_.seed(static_cast<unsigned int>(table_settings_.seed));
            initDealerCards(4);
        }

        /**
         * @brief Identifies the active rule set.
         * @return Name supplied by the rules.
         */
        const char *rulesName() const override;
        /**
         * @brief Reads the lower betting limit.
         * @return Minimum bet in chips.
         */
        int minBet() const override;
        /**
         * @brief Reads the upper betting limit.
         * @return Maximum bet in chips.
         */
        int maxBet() const override;
        /**
         * @brief Counts undealt cards.
         * @return Cards still available.
         */
        int cardsLeftInShoe() const override;
        /**
         * @brief Reports the size of the table.
         * @return Total number of seats.
         */
        int seatCount() const override;
        /**
         * @brief Reads the balance after wagers.
         * @param seat Seat index.
         * @return Uncommitted chips.
         */
        int chips(int seat) const override;
        /**
         * @brief Counts hands after any splits.
         * @param seat Seat index.
         * @return Number of hands for this seat.
         */
        int handCount(int seat) const override;
        /**
         * @brief Reads the public state of one hand.
         * @param seat Seat index.
         * @param hand Hand index at this seat.
         * @return Cards and wager details.
         */
        HandState hand(int seat, int hand) const override;
        /**
         * @brief Counts face-down dealer cards.
         * @return Number of hidden cards.
         */
        int dealerHiddenCount() const override;
        /**
         * @brief Reads the settled insurance result.
         * @param seat Seat index.
         * @return Net change in chips.
         */
        int insuranceResult(int seat) const override;
        /**
         * @brief Checks an action against the game rules.
         * @param seat Seat index.
         * @param hand Hand index at this seat.
         * @param action Action to check.
         * @return True if the action is legal.
         */
        bool isAllowed(int seat, int hand, Action action) const override;
        /**
         * @brief Checks the permitted buy amounts.
         * @param seat Seat index.
         * @param hand Hand index at this seat.
         * @return An empty range in classic Blackjack.
         */
        BuyRange buyRange(int seat, int hand) const override;
        /**
         * @brief Exposes the visible dealer cards.
         * @return View of the face-up cards.
         */
        std::span<const Card> dealerUpCards() const override;
        /**
         * @brief Identifies the active player.
         * @return Seat index or -1 outside a turn.
         */
        virtual int currentSeat() const override;
        /**
         * @brief Identifies the active hand.
         * @return Hand index for the current player.
         */
        virtual int currentHand() const override;

        /**
         * @brief Checks whether a seat may take insurance.
         * @param seat Seat index.
         * @return True if insurance is available.
         */
        bool insuranceOffered(int seat) const override;
        /**
         * @brief Processes a player decision.
         * @param seat Seat index.
         * @param hand Hand index at this seat.
         * @param move Decision submitted by the player.
         * @return True if the move was accepted.
         */
        bool apply(int seat, int hand, const Move &move) override;
        /**
         * @brief Resets the table and collects the opening bets.
         * @param bets Initial wagers indexed by seat.
         */
        void startRound(const int *bets) override;
        /**
         * @brief Deals one card during the opening deal.
         * @return False when the deal is complete.
         */
        bool dealNext() override;
        /**
         * @brief Places the insurance wager.
         * @param seat Seat index.
         */
        void takeInsurance(int seat) override;
        /**
         * @brief Checks for an early dealer inspection.
         * @return NoPeek under these rules.
         */
        PeekResult peek() override;
        /**
         * @brief Selects the hand that will act next.
         * @param seat Seat index.
         * @param hand Hand index at this seat.
         */
        void startHand(int seat, int hand) override;
        /**
         * @brief Reveals or draws one dealer card.
         * @return False when the dealer is finished.
         */
        bool playDealer() override;
        /**
         * @brief Pays out completed hands and insurance.
         */
        void settle() override;
        /**
         * @brief Removes the oldest pending event.
         * @param event Destination for the next queued event.
         * @return False if the queue was empty.
         */
        bool popEvent(ModelEvent *event) override;

        /**
         * @brief Gets the insurance bet placed by a player.
         * @param seat Index of the player's seat.
         * @return Amount of chips wagered on insurance.
         */
        int get_insurance_bet(int seat) const;

        /**
         * @brief Checks whether the shoe has reached the cut point.
         * @return True if 52 or fewer cards remain in the shoe.
         */
        bool checkMarkCut() const;

        /**
         * @brief Checks whether the current round has been settled.
         * @return True if all bets have been settled.
         */
        bool get_round_settled() const;

        /**
         * @brief Retrieves the current state of a seat.
         * @param seat Index of the requested seat.
         * @return A copy of the seat's information.
         */
        SeatState get_seat(int seat) const;

        /**
         * @brief Gets the current turn index.
         * @return Index within the active players array.
         */
        int get_turn() const;

        /**
         * @brief Gets the number of active players.
         * @return Number of players participating in the current round.
         */
        int get_n_active_players() const;

        /**
         * @brief Checks whether the cut point has been marked.
         * @return True if the cut point has been marked.
         */
        bool get_mark_cut() const;

        /**
         * @brief Retrieves the dealer's face-down cards.
         * @return A read-only view of the hidden cards.
         */
        std::span<const Card> dealerHiddenCards() const;

        /**
         * @brief Assigns the initial chips to a seat.
         * @param seat Index of the seat to configure.
         * @param occupied True if the seat is occupied, false otherwise.
         */
        void configureSeat(int seat, bool occupied);

        /**
         * @brief Updates the settlement status of the current round.
         * @param settled True if the round has been settled.
         */
        void set_round_settled(bool settled);

        /**
         * @brief Attempts to remove chips from a player's balance.
         * @param quantity Amount of chips to remove.
         * @param seat Index of the player's seat.
         * @return True if the chips were successfully removed.
         */
        bool substractChips(int quantity, int seat);

        /**
         * @brief Advances to the next turn and resets the hand index.
         */
        void advanceTurn();

        /**
         * @brief Advances to the next hand of the current player.
         * @param seat Index of the player's seat.
         * @return True if another hand is available and selected.
         */
        bool advanceHand(int seat);

        /**
         * @brief Resets the current hand index to zero.
         */
        void resetHandCount();

        /**
         * @brief Checks whether any hand still depends on the dealer.
         * @return True if at least one hand requires the dealer's result.
         */
        bool hasHandsDependingOnDealer();

        /**
         * @brief Resets the game to its initial state.
         *
         * Clears all seats, cards and pending events, resets the turn
         * counters and creates a new shoe.
         */
        void restartGame();

    private:
        /**
         * @brief Checks whether the dealer has a natural blackjack.
         *
         * Evaluates both visible and hidden cards to determine whether
         * the dealer holds an ace and a ten-value card.
         *
         * @return True if the dealer has a natural blackjack.
         */
        bool dealerHasBlackjack() const;

        /**
         * @brief Initializes the table settings, including betting limits,
         * starting chips, seat count and shuffle seed.
         */
        void initTableSettings();

        /**
         * @brief Initializes the shoe with the specified number of decks.
         * @param deck_count Number of decks to generate.
         */
        void initDealerCards(int deck_count);

        /**
         * @brief Initializes the state of a new player hand.
         * @return The initialized hand state.
         */
        HandState initPlayerHand();

        /**
         * @brief Adds a card to a player's hand and checks its value.
         *
         * Generates an event if the hand reaches or exceeds 21.
         *
         * @param card Card to add.
         * @param seat Index of the player's seat.
         * @param hand Index of the player's hand.
         */
        void addCardtoPlayer(Card card, int seat, int hand);

        /**
         * @brief Adds a card to the dealer according to the game rules.
         * @param card Card to add.
         * @param vuelta Current vuelta, starting from zero.
         */
        void addCardtoDealer(Card card, int vuelta);

        /**
         * @brief Removes and returns the last card of a deck.
         * @param deck Deck from which the card is drawn.
         * @return The extracted card.
         */
        Card extractLastCard(std::vector<Card> &deck);

        /**
         * @brief Removes a card from a specific position in the shoe.
         * @param index Position of the card to extract.
         * @return The extracted card.
         */
        Card extractCard(int index);

        /**
         * @brief Updates the list and count of active players.
         *
         * Only players with at least one hand are considered active.
         */
        void set_active_players();

        /**
         * @brief Adds all player and dealer cards to the discard pile
         * at the end of the round.
         */
        void discardRoundCards();

        /**
         * @brief Refills the shoe when it runs out of cards.
         *
         * Shuffles the discarded cards and marks the shoe for a full
         * reshuffle before the next round.
         */
        void onEmptyPileDeck();

        //! Attributes
        SeatState seats_[kMaxSeats]{};
        std::vector<Card> pile_deck_; ///< Undealt cards.
        std::vector<Card> hidden_dcards_; ///< Face-down dealer cards.
        std::vector<Card> up_dcards_; ///< Visible dealer cards.
        std::vector<Card> discard_deck_; ///< Cards from completed rounds.
        const IRules &model_rules_; ///< Rules shared with the controller.
        std::queue<ModelEvent> pending_events_; ///< Events waiting for dispatch.
        TableSettings table_settings_; ///< Betting limits, starting balance and seed.
        std::mt19937 generator_; ///< Seeded shuffle generator.
        int turn_; ///< Index in the active seat list.
        bool players_waiting_; ///< Whether a hand needs the dealer result.
        int current_playing_[kMaxSeats]; ///< Active seat order.
        int hand_count_; ///< Current hand index.
        int n_active_players_; ///< Active player count.
        // dealing
        int current_vuelta_; ///< Opening deal pass.
        int current_spot_; ///< Next seat to receive a card.
        bool round_settled_; ///< Whether payouts are complete.
        bool need_to_shuffle_; ///< Reshuffle requested for next round.
        bool mark_cut_; ///< Whether the cut card was reached.
    };

}
#endif