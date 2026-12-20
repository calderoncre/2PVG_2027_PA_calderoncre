/** @file game_Phases.hpp
 * @brief States of the game controller.
 */
#pragma once
#ifndef GAME_PHASES_H
#define GAME_PHASES_H
namespace blackjack
{
    /** @brief States of the game controller. */
    enum class GamePhases
    {
        kBETTING,
        kDEALING,
        kGAME,
        kDEALER,
        kSETTLE_BETS,
        kINSURANCE,
        kMENU,
        kPREMENU,
        kFINAL_SCORE
    };
} // namespace blackjack

#endif