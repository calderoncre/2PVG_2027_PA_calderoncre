#include "default_controller.hpp"
#include "esat/input.h"
#include "esat/time.h"
#include <cstdio>
using namespace blackjack;

namespace
{
    // Compares player results to determine their final ranking
    bool comparePlayerResults(const PlayerResult &a, const PlayerResult &b)
    {
        // A plays y B eliminated
        if (a.ronda_eliminacion == 0 && b.ronda_eliminacion > 0)
            return true;
        // A eliminated y B still playing
        if (a.ronda_eliminacion > 0 && b.ronda_eliminacion == 0)
            return false;
        // both still playing
        if (a.ronda_eliminacion == 0 && b.ronda_eliminacion == 0)
            return a.fichas > b.fichas;
        // both eliminated
        return a.ronda_eliminacion > b.ronda_eliminacion;
    }
    // Checks whether the specified waiting time has elapsed
    bool hasTimeElapsed(double inicio_espera, double duracion_espera)
    {
        return esat::Time() - inicio_espera >= duracion_espera;
    }
}

bool Controller::step()
{
    return false;
}

bool Controller::isGameOver() const
{

    if (current_rounds_ >= total_rounds_)
        return true;

    for (int seat = 0; seat < kMaxSeats; ++seat)
    {
        if (seat_types_[seat] != SeatType::kEmpty)
            return false;
    }
    return true; // no queda nadie
}

void Controller::prepareClassification()
{
    classification_.clear();

    // 1. quien participa en la clasificacion
    for (int seat = 0; seat < kMaxSeats; ++seat)
    {
        if (seat_types_[seat] == SeatType::kEmpty && elimination_round_[seat] == 0)
            continue;
        PlayerResult resultado{};
        resultado.seat = seat;
        resultado.nombre = players_[seat]->name();
        resultado.fichas = model_.chips(seat);
        resultado.ronda_eliminacion = elimination_round_[seat];
        classification_.push_back(resultado);
    }

    // 2 ordenar
    std::sort(classification_.begin(), classification_.end(), comparePlayerResults);

    // asignar posiciones y respetar empates
    for (int i = 0; i < static_cast<int>(classification_.size()); ++i)
    {
        PlayerResult &actual = classification_[i];
        actual.posicion = i + 1;
        if (i == 0)
            continue;

        const PlayerResult &anterior = classification_[i - 1];
        bool empate = false;
        if (actual.ronda_eliminacion == 0 && anterior.ronda_eliminacion == 0)
            empate = actual.fichas == anterior.fichas;
        else if (actual.ronda_eliminacion > 0 && anterior.ronda_eliminacion > 0)
            empate = actual.ronda_eliminacion == anterior.ronda_eliminacion;

        if (empate)
            actual.posicion = anterior.posicion;
    }
}

void Controller::notifyObservers(const GameEvent &event)
{
    view_.onEvent(event, model_);
    for (BotPlayer &bot : calita_bots_)
        bot.onEvent(event, model_);
}

void Controller::createHumans()
{
    int cantidad_players = view_.get_selected_players();

    humans_.resize(cantidad_players);
    for (int i = 0; i < cantidad_players; i++)
    {
        seat_types_[i] = SeatType::kHuman;
        players_[i] = &humans_[i];
        view_.set_seat_type(i, seat_types_[i]);
    }
}

void Controller::createDumbBots()
{
    int cantidad_mis_bots = view_.get_selected_calita_bots();
    int cantidad_players = view_.get_selected_players();
    int cantidad_dumb_bots = view_.get_selected_dumb_bots();

    if (cantidad_mis_bots + cantidad_players + cantidad_dumb_bots > kMaxSeats)
        return;
    dumb_bots_.resize(cantidad_dumb_bots);

    for (int i = 0; i < cantidad_dumb_bots; i++)
    {
        int seat = cantidad_mis_bots + cantidad_players + i;
        seat_types_[seat] = SeatType::kDumb_bot;
        players_[seat] = &dumb_bots_[i];
        view_.set_seat_type(seat, seat_types_[seat]);
    }
}
void Controller::createSmartBots()
{
    const int cantidad_smart_bots = view_.get_selected_smart_bots();
    const int primer_puesto = static_cast<int>(humans_.size() + calita_bots_.size() + dumb_bots_.size());
    if (primer_puesto + cantidad_smart_bots > kMaxSeats)
        return;
    smart_bots_.resize(cantidad_smart_bots);

    for (int i = 0; i < cantidad_smart_bots; ++i)
    {
        int seat = primer_puesto + i;
        seat_types_[seat] = SeatType::kSmart_bot;
        players_[seat] = &smart_bots_[i];
        view_.set_seat_type(seat, seat_types_[seat]);
    }
}

void Controller::createCalitaBots()
{
    int cantidad_bots = view_.get_selected_calita_bots();
    int cantidad_players = view_.get_selected_players();

    calita_bots_.resize(cantidad_bots);
    for (int i = 0; i < cantidad_bots; ++i)
    {
        int seat = cantidad_players + i;
        seat_types_[seat] = SeatType::kBot;

        players_[seat] = &calita_bots_[i];

        view_.set_seat_type(seat, seat_types_[seat]);
    }
}

void Controller::createEmptySeats()
{
    int total_jugadores = static_cast<int>(humans_.size() + calita_bots_.size() + dumb_bots_.size() + smart_bots_.size());

    for (int i = total_jugadores; i < kMaxSeats; ++i)
    {
        seat_types_[i] = SeatType::kEmpty;
        players_[i] = nullptr;
        view_.set_seat_type(i, seat_types_[i]);
    }
}

void Controller::processEvents()
{
    ModelEvent model_event{};

    while (model_.popEvent(&model_event)) //! popEvent
    {
        // evitar los sonidos en la pantalla score
        if (showing_phase_ == GamePhases::kFINAL_SCORE)
            continue;
        switch (model_event.type)
        {
        case ModelEventType::HandBust:
        {
            GameEvent event{};
            event.type = EventType::HandBust;
            event.seat = model_event.seat;
            event.hand = model_event.hand;
            view_.onEvent(event, model_);
            break;
        }
        case ModelEventType::OnBlackjack:
        {
            GameEvent event{};
            event.type = EventType::OnBlackjack;
            event.seat = model_event.seat;
            event.hand = model_event.hand;
            view_.onEvent(event, model_);
            break;
        }

        default:
            break;
        }
    }
}

bool Controller::thereAreHumans() const
{
    for (int seat = 0; seat < kMaxSeats; ++seat)
    {
        if (seat_types_[seat] == SeatType::kHuman)
            return true;
    }

    return false;
}
bool Controller::humanBetsRight() const
{
    for (int seat = 0; seat < kMaxSeats; ++seat)
    {
        if (seat_types_[seat] != SeatType::kHuman)
            continue;

        if (bets_[seat] % 2 != 0 || !hasBetAt(seat))
            return false;
    }

    return true;
}

void Controller::update()
{
    switch (showing_phase_)
    {
    case GamePhases::kPREMENU:
        view_.drawkPREMENU();
        if (hasTimeElapsed(beggin_waiting_, 4000.0))
            showing_phase_ = GamePhases::kMENU;
        break;
    case GamePhases::kMENU:
        view_.drawkMENU();
        view_.updatekMENU();
        if (view_.get_menu_seted_right())
        {
            total_rounds_ = view_.get_selected_rounds();
            createHumans();
            createCalitaBots();
            createDumbBots();
            createSmartBots();
            createEmptySeats();
            for (int i = 0; i < kMaxSeats; ++i)
                model_.configureSeat(i, seat_types_[i] != SeatType::kEmpty);

            //! DEBUGGING
            for (int seat = 0; seat < kMaxSeats; ++seat)
            {
                const char *tipo = "Empty";
                if (seat_types_[seat] == SeatType::kHuman)
                    tipo = "Human";
                else if (seat_types_[seat] == SeatType::kBot)
                    tipo = "Bot";
                else if (seat_types_[seat] == SeatType::kDumb_bot)
                    tipo = "Dumb_bot";
                else if (seat_types_[seat] == SeatType::kSmart_bot)
                    tipo = "Smart-bot";

                printf("Puesto %d | %s | direccion: %p\n",
                       seat, tipo, static_cast<void *>(players_[seat]));
            }
            for (int i = 0; i < static_cast<int>(humans_.size()); ++i)
                printf("humanos[%d]: %p\n", i, static_cast<void *>(&humans_[i]));
            for (int i = 0; i < static_cast<int>(calita_bots_.size()); ++i)
                printf("bots[%d]: %p\n", i, static_cast<void *>(&calita_bots_[i]));
            for (int i = 0; i < static_cast<int>(dumb_bots_.size()); ++i)
                printf("dumb_bots[%d]: %p\n", i, static_cast<void *>(&dumb_bots_[i]));
            for (int i = 0; i < static_cast<int>(smart_bots_.size()); ++i)
                printf("dumb_bots[%d]: %p\n", i, static_cast<void *>(&smart_bots_[i]));

            showing_phase_ = GamePhases::kBETTING;
        }
        break;
    case GamePhases::kBETTING:
    {
        model_.set_round_settled(false);
        view_.drawkBETTING(bets_);
        view_.updatekBETTING();

        int player_spot = view_.get_selected_player_spot();
        int selected_chip = view_.get_selected_chip();
        if (view_.hasBetSelection() && esat::MouseButtonDown(0))
        {
            const int chip_value = view_.chipIndexToValue(selected_chip);
            // assert(chip_value == 0 && "chip value valor inesperado");
            const int next_bet = bets_[player_spot] + chip_value;

            if (next_bet <= model_.chips(player_spot) && next_bet <= model_.maxBet())
            {
                bets_[player_spot] = next_bet;
                GameEvent event{};
                event.type = EventType::Bet;
                event.seat = player_spot;
                event.amount = chip_value;

                view_.onEvent(event, model_);
            }
        }
        if ((view_.get_puede_repartir() && humanBetsRight()) || !thereAreHumans())
        {
            bool apuestas_pares = true;
            bool hay_apuesta_valida = false;

            if (model_.checkMarkCut() || model_.get_mark_cut())
            {
                GameEvent event{};
                event.type = EventType::Shuffle;
                notifyObservers(event);
            }

            for (int seat = 0; seat < kMaxSeats; ++seat)
            {
                if (seat_types_[seat] == SeatType::kEmpty)
                {
                    bets_[seat] = 0;
                    continue;
                }
                if (seat_types_[seat] == SeatType::kHuman)
                {
                    HumanPlayer *humano = static_cast<HumanPlayer *>(players_[seat]);
                    humano->setBet(bets_[seat]);
                }
                bets_[seat] = players_[seat]->bet(model_, seat);

                printf("Puesto %d | Nombre: %s | Fichas: %d | Apuesta: %d\n",
                       seat, players_[seat]->name(), model_.chips(seat), bets_[seat]);
            }

            for (int seat = 0; seat < kMaxSeats; ++seat)
            {
                if (bets_[seat] > 0 && bets_[seat] % 2 != 0)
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
                hand_started_ = false;
                model_.startRound(bets_);
                for (int seat = 0; seat < model_.seatCount(); ++seat)
                    view_.setInsuranceBet(seat, model_.get_insurance_bet(seat));

                GameEvent event{};
                event.type = EventType::RoundStart;
                view_.onEvent(event, model_);
                showing_phase_ = GamePhases::kDEALING;
            }
        }
        break;
    }
    case GamePhases::kDEALING:
        if (!model_.dealNext())
        {
            seat_insurance_ = 0;
            showing_phase_ = GamePhases::kINSURANCE;
        }
        view_.drawkDEALING(model_);
        view_.draw(model_);
        break;
    case GamePhases::kINSURANCE:
    {
        // saltar jugadores sin mano o sin posibilidad de seguro
        while (seat_insurance_ < model_.seatCount() &&
               (model_.handCount(seat_insurance_) == 0 || !model_.insuranceOffered(seat_insurance_)))
        {
            ++seat_insurance_;
        }

        // si ya hemos consultado a todos los jugadores
        if (seat_insurance_ >= model_.seatCount())
        {
            view_.setInInsuranceMenu(false);
            PeekResult result = model_.peek();

            if (result == PeekResult::Natural)
                showing_phase_ = GamePhases::kSETTLE_BETS;
            else
                showing_phase_ = GamePhases::kGAME;
            break;
        }

        // vista.setInInsuranceMenu(true);
        // vista.updateJUEGO();
        // Answer respuesta = vista.getInsuranceAnswer();
        // vista.printJUEGO(model);
        // vista.draw(model);
        // !logica Jugadores , setear insurance
        if (seat_types_[seat_insurance_] == SeatType::kHuman)
        {
            view_.setInInsuranceMenu(true);
            view_.updatekGAME();
            HumanPlayer *humano = static_cast<HumanPlayer *>(players_[seat_insurance_]);
            humano->setInsurance(view_.getInsuranceAnswer());
        }
        else
            view_.setInInsuranceMenu(false);

        Answer respuesta = players_[seat_insurance_]->insurance(model_, seat_insurance_);
        view_.drawkGAME(model_);
        view_.draw(model_);

        if (respuesta == Answer::Yes)
        {
            model_.takeInsurance(seat_insurance_);
            view_.setInsuranceBet(seat_insurance_, model_.get_insurance_bet(seat_insurance_));
            ++seat_insurance_;
        }
        else if (respuesta == Answer::No)
            ++seat_insurance_;
        break;
    }
    case GamePhases::kGAME:
    {
        view_.updatekGAME();
        view_.drawkGAME(model_);
        view_.draw(model_);
        int current_seat = model_.currentSeat();
        int current_hand = model_.currentHand();

        //! logica Jugadores, registrar y guardar movimiento
        // Move action_selected = vista.getActionSelected();
        Move movimiento_player = view_.getActionSelected();
        if (seat_types_[current_seat] == SeatType::kHuman)
        {
            HumanPlayer *humano = static_cast<HumanPlayer *>(players_[current_seat]);
            humano->setMove(movimiento_player);
        }

        // !iniciar la mano
        if (!hand_started_)
        {
            model_.startHand(current_seat, current_hand);
            hand_started_ = true;
        }
        const HandState prev_hand = model_.hand(current_seat, current_hand);
        if (!prev_hand.finished)
        {
            Move movimiento = players_[current_seat]->play(model_, current_seat, current_hand, prev_hand, model_.dealerUpCards());
            // !esperar una decisión
            if (movimiento.action != Action::None)
            {
                if (model_.apply(current_seat, current_hand, movimiento))
                {
                    const HandState post_hand = model_.hand(current_seat, current_hand);
                    if (post_hand.finished)
                    {
                        if (!model_.advanceHand(current_seat))
                        {
                            model_.resetHandCount();
                            model_.advanceTurn();
                        }
                        hand_started_ = false;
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
            if (!model_.advanceHand(current_seat))
                model_.advanceTurn();
            hand_started_ = false;
        }
        if (model_.get_turn() >= model_.get_n_active_players())
            showing_phase_ = GamePhases::kDEALER;
        break;
    }
    case GamePhases::kDEALER:
        view_.updatekGAME();
        view_.drawkGAME(model_);
        view_.draw(model_);

        if (!model_.playDealer())
        {
            GameEvent event;
            event.type = EventType::DealerReveal;
            view_.onEvent(event, model_);
            showing_phase_ = GamePhases::kSETTLE_BETS;
        }

        break;
    case GamePhases::kSETTLE_BETS:
    {

        view_.updatekGAME();
        view_.drawkGAME(model_);
        view_.draw(model_);

        if (!model_.get_round_settled())
        {
            current_rounds_++;
            model_.settle();

            //! notificar a mis bots para que cuenten
            GameEvent event{};
            event.type = EventType::RoundEnd;
            event.amount = current_rounds_;
            notifyObservers(event);

            for (int seat = 0; seat < kMaxSeats; ++seat)
            {
                if (seat_types_[seat] == SeatType::kEmpty)
                    continue;

                if (model_.chips(seat) < model_.minBet())
                {
                    elimination_round_[seat] = current_rounds_;
                    seat_types_[seat] = SeatType::kEmpty;
                    // jugadores[seat] = nullptr; // con esto romperia el programa en clasificacion
                    view_.set_seat_type(seat, SeatType::kEmpty);
                }
            }

            model_.set_round_settled(true);
            cleanInitialBets();
            beggin_waiting_ = esat::Time();
        }

        const double tiempo_espera = thereAreHumans() ? 4000.0 : 5.0;
        if (hasTimeElapsed(beggin_waiting_, tiempo_espera)) //! TIMER DE ESPERA PRINCIPAL ********
        {
            if (isGameOver())
            {
                prepareClassification();

                GameEvent event{};
                event.type = EventType::GameOver;
                event.amount = current_rounds_;
                notifyObservers(event);

                showing_phase_ = GamePhases::kFINAL_SCORE;
            }
            else
                showing_phase_ = GamePhases::kBETTING;
        }
        break;
    }
    case GamePhases::kFINAL_SCORE:

        view_.drawkFINAL_SCORE(classification_);
        if (hasTimeElapsed(beggin_waiting_, 7000.0))
        {
            restartGame(); //! reiniciar datos y valores importantes en la partida, todo lo que haga falta aqui
            showing_phase_ = GamePhases::kPREMENU;
        }
        break;
    default:
        break;
    }
    if (showing_phase_ != GamePhases::kMENU && showing_phase_ != GamePhases::kFINAL_SCORE && showing_phase_ != GamePhases::kPREMENU)
    {
        view_.drawEachPlayerChips(model_);
        const int ronda_visible = model_.get_round_settled() ? current_rounds_ : current_rounds_ + 1;
        view_.drawRounds(ronda_visible, total_rounds_);
    }
    processEvents();
}

void Controller::restartGame()
{
    classification_.clear();
    cleanInitialBets();

    current_rounds_ = 0;
    total_rounds_ = 0;
    seat_insurance_ = 0;
    hand_started_ = false;
    beggin_waiting_ = 0.0;

    for (int i = 0; i < kMaxSeats; ++i)
    {
        seat_types_[i] = SeatType::kEmpty;
        players_[i] = nullptr;
        elimination_round_[i] = 0;
    }
    humans_.clear();
    calita_bots_.clear();
    dumb_bots_.clear();
    smart_bots_.clear();

    model_.restartGame();
    view_.restartGame();
    showing_phase_ = GamePhases::kMENU;
}

void Controller::cleanInitialBets()
{
    for (int i = 0; i < kMaxSeats; i++)
        bets_[i] = 0;
}

bool Controller::hasBetAt(const int seat) const
{
    return seat >= 0 && seat < kMaxSeats && bets_[seat] >= model_.minBet() && bets_[seat] <= model_.maxBet() && bets_[seat] <= model_.chips(seat);
}
