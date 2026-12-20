#pragma once
#include <string>
namespace blackjack
{
    struct ResultadoJugador
    {
        int seat;
        int fichas;
        std::string nombre;
        int ronda_eliminacion;
        int posicion;
    };
}