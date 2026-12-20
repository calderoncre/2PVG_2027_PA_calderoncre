/** @file tipo_puesto.hpp
 * @brief Occupant types for a table seat.
 */
#pragma once

namespace blackjack
{
    /** @brief Occupant types for a table seat. */
    enum class SeatType
    {
        kEmpty,
        kHuman,
        kBot,
        kDumb_bot,
        kSmart_bot
    };
}