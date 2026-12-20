/** @file resultado_jugador.hpp
 * @brief Final standings for one participant.
 */
#pragma once
#include <string>
namespace blackjack
{
    /** @brief Final standings for one participant. */
    struct PlayerResult
    {
        int seat; ///< Original seat index.
        int fichas; ///< Final chip balance.
        std::string nombre; ///< Player name.
        int ronda_eliminacion; ///< Elimination round, or zero for survivors.
        int posicion; ///< Final position.
    };
}