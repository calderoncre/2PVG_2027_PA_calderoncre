/**
 * @file dumb_bot.hpp
 * @brief A bot that makes a random valid decision every time it is asked.
 *
 * Built as its own static library (dumb_bot); it only includes the
 * contract in include/blackjack/.
 *
 * @author Arnau Rossello
 * @date 2026-11-19
 */
#pragma once
#ifndef BOTS_DUMB_BOT_H_
#define BOTS_DUMB_BOT_H_ 1

#include <cstdint>
#include <random>

#include "blackjack/iplayer.hpp"

namespace bots {

/**
 * @brief Bets a random even amount within the limits, answers insurance at
 *        random and plays a random action among the ones the table allows
 *        (with a random amount within the allowed range for Action::Buy).
 */
class DumbBot : public blackjack::IPlayer {
 public:
  /** @brief Seeds the bot's decisions from std::random_device. */
  DumbBot();

  /**
   * @param seed Seed of the bot's decisions: the same seed repeats the same
   *        decisions in the same game.
   */
  explicit DumbBot(uint64_t seed);

  const char* name() const override;
  int bet(const blackjack::ITable& table, int seat) override;
  blackjack::Answer insurance(const blackjack::ITable& table,
                              int seat) override;
  blackjack::Move play(const blackjack::ITable& table, int seat, int hand,
                       const blackjack::HandState& state,
                       std::span<const blackjack::Card> dealer_up) override;

 private:
  /** @return A random integer in [min, max]. */
  int roll(int min, int max);

  std::mt19937_64 random_;
};

}  // namespace bots

#endif  // BOTS_DUMB_BOT_H_
