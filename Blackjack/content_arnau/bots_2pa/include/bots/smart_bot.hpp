/**
 * @file smart_bot.hpp
 * @brief A bot that plays basic strategy and does not count cards.
 *
 * Built as its own static library (smart_bot); it only includes the
 * contract in include/blackjack/.
 *
 * @author Arnau Rossello
 * @date 2026-11-07
 */
#pragma once
#ifndef BOTS_SMART_BOT_H_
#define BOTS_SMART_BOT_H_ 1

#include "blackjack/iplayer.hpp"

namespace bots {

/**
 * @brief Plays the basic strategy for a multi-deck shoe, dealer standing on
 *        soft 17 and no hole card (European rules).
 *
 * It decides only from its own hand and the dealer's up card, so the
 * result does not depend on the cards already played: it always bets the
 * table minimum and never takes insurance. When the table does not allow
 * the action the strategy asks for (double, split or surrender), it falls
 * back to the next best one.
 */
class SmartBot : public blackjack::IPlayer {
 public:
  const char* name() const override;
  int bet(const blackjack::ITable& table, int seat) override;
  blackjack::Answer insurance(const blackjack::ITable& table,
                              int seat) override;
  blackjack::Move play(const blackjack::ITable& table, int seat, int hand,
                       const blackjack::HandState& state,
                       std::span<const blackjack::Card> dealer_up) override;
};

}  // namespace bots

#endif  // BOTS_SMART_BOT_H_
