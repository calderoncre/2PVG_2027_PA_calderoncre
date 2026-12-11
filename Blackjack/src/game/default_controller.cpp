#include "default_controller.hpp"
#include "esat/input.h"
#include "esat/time.h"
#include <cstdio>
using namespace blackjack;

bool Controller::step()
{
    return false;
}

bool Controller::isGameOver() const
{

    if (rondas_actuales >= rondas_totales)
        return true;

    for (int seat = 0; seat < kMaxSeats; ++seat)
    {
        if (puestos[seat] != Puesto::Empty)
            return false;
    }
    return true; // no queda nadie
}
bool vaAntes(const ResultadoJugador &a, const ResultadoJugador &b)
{
    // A juega y B eliminado
    if (a.ronda_eliminacion == 0 && b.ronda_eliminacion > 0)
        return true;
    // A eliminado y B sigue jugando
    if (a.ronda_eliminacion > 0 && b.ronda_eliminacion == 0)
        return false;
    // los dos siguen jugando
    if (a.ronda_eliminacion == 0 && b.ronda_eliminacion == 0)
        return a.fichas > b.fichas;
    // los dos eliminados
    return a.ronda_eliminacion > b.ronda_eliminacion;
}

void Controller::prepararClasificacion()
{
    clasificacion.clear();

    // 1. quien participa en la clasificacion
    for (int seat = 0; seat < kMaxSeats; ++seat)
    {
        if (puestos[seat] == Puesto::Empty && ronda_eliminacion[seat] == 0)
            continue;
        ResultadoJugador resultado{};
        resultado.seat = seat;
        resultado.fichas = model.chips(seat);
        resultado.ronda_eliminacion = ronda_eliminacion[seat];
        clasificacion.push_back(resultado);
    }

    // 2 ordenar
    std::sort(clasificacion.begin(), clasificacion.end(), vaAntes);

    // asignar posiciones y respetar empates
    for (int i = 0; i < static_cast<int>(clasificacion.size()); ++i)
    {
        ResultadoJugador &actual = clasificacion[i];
        actual.posicion = i + 1;
        if (i == 0)
            continue;

        const ResultadoJugador &anterior = clasificacion[i - 1];
        bool empate = false;
        if (actual.ronda_eliminacion == 0 && anterior.ronda_eliminacion == 0)
            empate = actual.fichas == anterior.fichas;
        else if (actual.ronda_eliminacion > 0 && anterior.ronda_eliminacion > 0)
            empate = actual.ronda_eliminacion == anterior.ronda_eliminacion;

        if (empate)
            actual.posicion = anterior.posicion;
    }
}

bool haPasadoTiempo(double inicio_espera, double duracion_espera)
{
    return esat::Time() - inicio_espera >= duracion_espera;
}

void Controller::crearHumanos()
{
    int cantidad_players = vista.getPlayers_SettedOnMENU();

    humanos.resize(cantidad_players);
    for (int i = 0; i < cantidad_players; i++)
    {
        puestos[i] = Puesto::Human;
        jugadores[i] = &humanos[i];
        vista.setPuestoTipo(i, puestos[i]);
    }
}

void Controller::crearBots()
{
    int cantidad_bots = vista.getBotsSettedOnMENU();
    int cantidad_players = vista.getPlayers_SettedOnMENU();

    bots.resize(cantidad_bots);
    for (int i = 0; i < cantidad_bots; ++i)
    {
        int seat = cantidad_players + i;
        puestos[seat] = Puesto::Bot;
        jugadores[seat] = &bots[i];
        vista.setPuestoTipo(seat, puestos[seat]);
    }
}

void Controller::crearPuestosVacios()
{
    int total_jugadores = vista.getPlayers_SettedOnMENU() + vista.getBotsSettedOnMENU();
    for (int i = total_jugadores; i < kMaxSeats; ++i)
    {
        puestos[i] = Puesto::Empty;
        jugadores[i] = nullptr;
        vista.setPuestoTipo(i, puestos[i]);
    }
}

void Controller::processEvents()
{
    ModelEvent model_event{};

    while (model.popEvent(&model_event)) //! popEvent
    {
        switch (model_event.type)
        {
        case ModelEventType::HandBust:
        {
            GameEvent event{};
            event.type = EventType::HandBust;
            event.seat = model_event.seat;
            event.hand = model_event.hand;
            vista.onEvent(event, model);
            break;
        }
        case ModelEventType::OnBlackjack:
        {
            GameEvent event{};
            event.type = EventType::OnBlackjack;
            event.seat = model_event.seat;
            event.hand = model_event.hand;
            vista.onEvent(event, model);
            break;
        }

        default:
            break;
        }
    }
}

void Controller::update()
{
    switch (showing_phase)
    {
    case Game_Phases::MENU:
        vista.printMENU();
        vista.updateMENU();
        if (vista.get_MenuSettedRight())
        {
            rondas_totales = vista.getRoundsSettedMENU();
            crearHumanos();
            crearBots();
            crearPuestosVacios();
            for (int i = 0; i < kMaxSeats; ++i)
                model.configurarPuesto(i, puestos[i] != Puesto::Empty);

            //! DEBUGGING
            for (int seat = 0; seat < kMaxSeats; ++seat)
            {
                const char *tipo = "Empty";
                if (puestos[seat] == Puesto::Human)
                    tipo = "Human";
                else if (puestos[seat] == Puesto::Bot)
                    tipo = "Bot";

                printf("Puesto %d | %s | direccion: %p\n",
                       seat, tipo, static_cast<void *>(jugadores[seat]));
            }
            for (int i = 0; i < static_cast<int>(humanos.size()); ++i)
                printf("humanos[%d]: %p\n", i, static_cast<void *>(&humanos[i]));

            for (int i = 0; i < static_cast<int>(bots.size()); ++i)
                printf("bots[%d]: %p\n", i, static_cast<void *>(&bots[i]));

            showing_phase = Game_Phases::APUESTAS;
        }
        break;
    case Game_Phases::APUESTAS:
    {
        model.setRondaLiquidada(false);
        vista.printAPUESTAS(bets);
        vista.updateAPUESTAS();
        bool hay_humanos = false;
        for (int seat = 0; seat < kMaxSeats; ++seat)
        {
            if (puestos[seat] == Puesto::Human)
            {
                hay_humanos = true;
                break;
            }
        }

        int player_spot = vista.getSelectedPlayerSpot();
        int selected_chip = vista.getSelectedChip();
        if (vista.hasBetSelection() && esat::MouseButtonDown(0))
        {
            const int chip_value = vista.chipIndex_toValue(selected_chip);
            // assert(chip_value == 0 && "chip value valor inesperado");
            const int next_bet = bets[player_spot] + chip_value;

            if (next_bet <= model.chips(player_spot) && next_bet <= model.maxBet())
                bets[player_spot] = next_bet;
        }
        if (vista.get_puede_repartir() || !hay_humanos)
        {
            bool apuestas_pares = true;
            bool hay_apuesta_valida = false;
            for (int seat = 0; seat < kMaxSeats; ++seat)
            {
                if (puestos[seat] == Puesto::Empty)
                {
                    bets[seat] = 0;
                    continue;
                }
                if (puestos[seat] == Puesto::Human)
                {
                    Human_Player *humano = static_cast<Human_Player *>(jugadores[seat]);
                    humano->setBet(bets[seat]);
                }
                bets[seat] = jugadores[seat]->bet(model, seat);
            }

            for (int seat = 0; seat < kMaxSeats; ++seat)
            {
                if (bets[seat] > 0 && bets[seat] % 2 != 0)
                {
                    printf("La apuesta del puesto %d es impar.\n", seat);
                    apuestas_pares = false;
                }

                if (hasBetAt(seat))
                    hay_apuesta_valida = true;
            }

            // confirmar apuesta
            if (apuestas_pares && hay_apuesta_valida)
            {
                mano_iniciada = false;
                model.startRound(bets);
                for (int seat = 0; seat < model.seatCount(); ++seat)
                    vista.setInsuranceBet(seat, model.getInsuranceBet(seat));

                GameEvent event{};
                event.type = EventType::RoundStart;
                vista.onEvent(event, model);
                showing_phase = Game_Phases::REPARTO;
            }
        }
        break;
    }
    case Game_Phases::REPARTO:
        if (!model.dealNext())
        {
            seguro_seat = 0;
            showing_phase = Game_Phases::SEGURO;
        }
        vista.printREPARTOS(model);
        vista.draw(model);
        break;
    case Game_Phases::SEGURO:
    {
        // saltar jugadores sin mano o sin posibilidad de seguro
        while (seguro_seat < model.seatCount() &&
               (model.handCount(seguro_seat) == 0 || !model.insuranceOffered(seguro_seat)))
        {
            ++seguro_seat;
        }

        // si ya hemos consultado a todos los jugadores
        if (seguro_seat >= model.seatCount())
        {
            vista.setInInsuranceMenu(false);
            PeekResult result = model.peek();

            if (result == PeekResult::Natural)
                showing_phase = Game_Phases::LIQUIDAR_APUESTAS;
            else
                showing_phase = Game_Phases::JUEGO;
            break;
        }

        // vista.setInInsuranceMenu(true);
        // vista.updateJUEGO();
        // Answer respuesta = vista.getInsuranceAnswer();
        // vista.printJUEGO(model);
        // vista.draw(model);
        // !logica Jugadores , setear insurance
        if (puestos[seguro_seat] == Puesto::Human)
        {
            vista.setInInsuranceMenu(true);
            vista.updateJUEGO();
            Human_Player *humano = static_cast<Human_Player *>(jugadores[seguro_seat]);
            humano->setInsurance(vista.getInsuranceAnswer());
        }
        else
            vista.setInInsuranceMenu(false);

        Answer respuesta = jugadores[seguro_seat]->insurance(model, seguro_seat);
        vista.printJUEGO(model);
        vista.draw(model);

        if (respuesta == Answer::Yes)
        {
            model.takeInsurance(seguro_seat);
            vista.setInsuranceBet(seguro_seat, model.getInsuranceBet(seguro_seat));
            ++seguro_seat;
        }
        else if (respuesta == Answer::No)
            ++seguro_seat;
        break;
    }
    case Game_Phases::JUEGO:
    {
        vista.updateJUEGO();
        vista.printJUEGO(model);
        vista.draw(model);
        int current_seat = model.currentSeat();
        int current_hand = model.currentHand();

        //! logica Jugadores, registrar y guardar movimiento
        // Move action_selected = vista.getActionSelected();
        Move movimiento_player = vista.getActionSelected();
        if (puestos[current_seat] == Puesto::Human)
        {
            Human_Player *humano = static_cast<Human_Player *>(jugadores[current_seat]);
            humano->setMove(movimiento_player);
        }

        // !iniciar la mano
        if (!mano_iniciada)
        {
            model.startHand(current_seat, current_hand);
            mano_iniciada = true;
        }
        const HandState prev_hand = model.hand(current_seat, current_hand);
        if (!prev_hand.finished)
        {
            Move movimiento = jugadores[current_seat]->play(model, current_seat, current_hand, prev_hand, model.dealerUpCards());
            // !esperar una decisión
            if (movimiento.action != Action::None)
            {
                if (model.apply(current_seat, current_hand, movimiento))
                {
                    const HandState post_hand = model.hand(current_seat, current_hand);
                    if (post_hand.finished)
                    {
                        if (!model.avanzarMano(current_seat))
                        {
                            model.reiniciarHandCount();
                            model.avanzarTurno();
                        }
                        mano_iniciada = false;
                    }
                }
                else
                {
                    printf("Movimiento no permitido\n");
                }
            }
        }
        else
        {
            //! saltar a la siguiente mano pendiente
            //! si no hay manos pendientes pasar de turno
            if (!model.avanzarMano(current_seat))
                model.avanzarTurno();
            mano_iniciada = false;
        }
        if (model.getTurn() >= model.getnActivePlayers())
            showing_phase = Game_Phases::DEALER;
        break;
    }
    case Game_Phases::DEALER:
        vista.updateJUEGO();
        vista.printJUEGO(model);
        vista.draw(model);

        if (!model.playDealer())
            showing_phase = Game_Phases::LIQUIDAR_APUESTAS;

        break;
    case Game_Phases::LIQUIDAR_APUESTAS:
        vista.updateJUEGO();
        vista.printJUEGO(model);
        vista.draw(model);

        if (!model.getRondaLiquidada())
        {
            rondas_actuales++;
            model.settle();
            for (int seat = 0; seat < kMaxSeats; ++seat)
            {
                if (puestos[seat] == Puesto::Empty)
                    continue;

                if (model.chips(seat) < model.minBet())
                {
                    ronda_eliminacion[seat] = rondas_actuales;
                    puestos[seat] = Puesto::Empty;
                    jugadores[seat] = nullptr;
                    vista.setPuestoTipo(seat, Puesto::Empty);
                }
            }

            model.setRondaLiquidada(true);
            limpiarInitialBets();
            inicio_espera = esat::Time();
        }

        if (haPasadoTiempo(inicio_espera, 10.0)) //! TIMER DE ESPERA PRINCIPAL ********
        {
            if (isGameOver())
            {
                prepararClasificacion();
                showing_phase = Game_Phases::FINAL_SCORE;
            }
            else
                showing_phase = Game_Phases::APUESTAS;
        }
        break;
    case Game_Phases::FINAL_SCORE:
        vista.printFINAL_SCORE(clasificacion);
        if (haPasadoTiempo(inicio_espera, 8000.0))
        {
            reiniciarPartida(); //! reiniciar datos y valores importantes en la partida, todo lo que haga falta aqui
            showing_phase = Game_Phases::MENU;
        }
        break;
    default:
        break;
    }
    if (showing_phase != Game_Phases::MENU)
        vista.printEachPlayerChips(model);
    processEvents();
}

void Controller::reiniciarPartida()
{
    clasificacion.clear();
    limpiarInitialBets();

    rondas_actuales = 0;
    rondas_totales = 0;
    seguro_seat = 0;
    mano_iniciada = false;
    inicio_espera = 0.0;

    for (int i = 0; i < kMaxSeats; ++i)
    {
        puestos[i] = Puesto::Empty;
        jugadores[i] = nullptr;
        ronda_eliminacion[i] = 0;
    }
    humanos.clear();
    bots.clear();

    model.reiniciarPartida();
    vista.reiniciarPartida();
    showing_phase = Game_Phases::MENU;
}

void Controller::limpiarInitialBets()
{
    for (int i = 0; i < kMaxSeats; i++)
        bets[i] = 0;
}

bool Controller::hasBetAt(const int seat) const
{
    return seat >= 0 && seat < kMaxSeats && bets[seat] >= model.minBet() && bets[seat] <= model.maxBet() && bets[seat] <= model.chips(seat);
}
