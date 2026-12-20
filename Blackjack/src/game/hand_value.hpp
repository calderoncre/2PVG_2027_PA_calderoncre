/** @file hand_value.hpp
 * @brief Hand scoring for the model and view.
 */
#pragma once
#ifndef HAND_VALUE_H
#define HAND_VALUE_H
#include <span>
#include "blackjack/card.hpp"
namespace blackjack
{
    /**
     * @brief Calculates the total value of a Blackjack hand.
     *
     * Aces initially count as eleven and are reduced to one
     * whenever the total exceeds twenty-one. Face cards count
     * as ten.
     *
     * @param cards Cards belonging to the hand.
     * @return The calculated value of the hand.
     */
    inline int handValue(std::span<const Card> cards)
    {
        int total = 0;
        int ases = 0;

        for (const Card &card : cards)
        {
            int valor = static_cast<int>(card.rank);

            if (card.rank == Rank::Ace)
            {
                total += 11;
                ++ases;
            }
            else
            {
                total += valor > 10 ? 10 : valor;
            }
        }

        while (total > 21 && ases > 0)
        {
            total -= 10; // un as pasa de valer 11 a valer 1
            --ases;
        }

        return total;
    }
}
#endif