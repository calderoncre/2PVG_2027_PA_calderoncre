#pragma once
#ifndef DEFAULT_CONTROLLER_H
#define DEFAULT_CONTROLLER_H 1
#include "blackjack/icontroller.hpp"
#include "../esat/esatView.hpp"
#include "blackjack_model.hpp"
#include "game_Phases.hpp"
#include "game_rules.hpp"
#include "human_player.hpp"
#include "bots/calita_bot.hpp"
#include "tipo_puesto.hpp"
#include "resultado_jugador.hpp"
#include "bots/dumb_bot.hpp"
#include "bots/smart_bot.hpp"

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
        bool hayHumanos() const;
        bool apuestasHumanasValidas() const;
        void limpiarInitialBets();
        void processEvents();
        void crearHumanos();
        void crearBots();
        void crearPuestosVacios();
        void crearDumbBots();
        void crearSmartBots();
        void prepararClasificacion();
        void reiniciarPartida();
        void notifyObservers(const GameEvent &event);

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
        std::vector<Bot_Player> mis_bots;
        std::vector<bots::DumbBot> dumb_bots;
        std::vector<bots::SmartBot> smart_bots;

        IPlayer *jugadores[kMaxSeats]{};

        Game_Phases showing_phase = Game_Phases::PREMENU;
        double inicio_espera = 0.0;

    public:
        void update();
        Controller() : mano_iniciada{false}, seguro_seat{0}, rondas_actuales{0}, rondas_totales{0}
        {
        }
    };
}
#endif
