#pragma once
#ifndef DEFAULT_CONTROLLER_H
#define DEFAULT_CONTROLLER_H 1
#include "blackjack/icontroller.hpp"
#include "../esat/esatView.hpp"
#include "blackjack_model.hpp"
#include "game_Phases.hpp"
#include "game_rules.hpp"
#include "human_player.hpp"
#include "bot_player.hpp"
#include "tipo_puesto.hpp"
#include "resultado_jugador.hpp"
using namespace blackjack;
namespace blackjack
{
    class Controller : public IController
    {
    private:
        bool step() override;
        /** @return true once no more rounds will be played. */
        bool isGameOver() const override;
        bool hasBetAt(const int seat) const;
        void limpiarInitialBets();
        void processEvents();
        void crearHumanos();
        void crearBots();
        void crearPuestosVacios();
        void prepararClasificacion();
        void reiniciarPartida();

        GameRules rules;
        BlackjackModel model{rules};
        EsatView vista;
        std::vector<ResultadoJugador> clasificacion;
        int bets[kMaxSeats]{};
        int mano_iniciada;
        int seguro_seat;
        int rondas_actuales;
        int rondas_totales;
        int ronda_eliminacion[kMaxSeats]{}; // 0 no eliminado //*para mostrar en score

        Puesto puestos[kMaxSeats]{};
        std::vector<Human_Player> humanos;
        std::vector<Bot_Player> bots;
        IPlayer *jugadores[kMaxSeats]{};

        Game_Phases showing_phase = Game_Phases::MENU;
        double inicio_espera = 0.0;

    public:
        void update();
        Controller() : mano_iniciada{false}, seguro_seat{0}, rondas_actuales{0}, rondas_totales{0}
        {
        }
    };
}
#endif
