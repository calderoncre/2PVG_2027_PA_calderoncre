#include "../src/game/human_player.hpp"
#include "../src/game/bot_player.hpp"
#include "../src/game/hand_value.hpp"
using namespace blackjack;

//! HUMAN
void Human_Player::setInsurance(Answer respuesta)
{
    wanted_insurance = respuesta;
}
void Human_Player::setMove(Move movimiento)
{
    wanted_move = movimiento;
}
void Human_Player::setBet(int cantidad)
{
    wanted_bet = cantidad;
}

const char *Human_Player::name() const
{
    return "Chiquitin valentin";
}
int Human_Player::bet(const ITable &table, int seat)
{
    int cantidad = wanted_bet;
    wanted_bet = kBetPending;
    return cantidad;
}

Answer Human_Player::insurance(const ITable &table, int seat)
{
    Answer respuesta = wanted_insurance;
    wanted_insurance = Answer::None;
    return respuesta;
}

Move Human_Player::play(const ITable &table, int seat, int hand, const HandState &state, std::span<const Card> dealer_up)
{
    Move movimiento = wanted_move;
    wanted_move.action = Action::None;
    return movimiento;
}

//! BOT
const char *Bot_Player::name() const
{
    return "Bot name";
}
int Bot_Player::bet(const ITable &table, int seat)
{
    return table.minBet();
}

Answer Bot_Player::insurance(const ITable &table, int seat)
{
    return Answer::No;
}

Move Bot_Player::play(const ITable &table, int seat, int hand, const HandState &state, std::span<const Card> dealer_up)
{
    Move move{};
    move.amount = 1;
    const int valor = handValue(state.cards);
    if (valor == 11 && table.chips(seat) >= state.bet && table.isAllowed(seat, hand, Action::Double))
    {
        move.action = Action::Double;
    }
    else if (valor < 13)
    {
        move.action = Action::Hit;
    }
    else
    {
        move.action = Action::Stand;
    }

    return move;
}
