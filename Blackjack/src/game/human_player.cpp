#include "human_player.hpp"

using namespace blackjack;
//! HUMAN
void HumanPlayer::setInsurance(Answer respuesta)
{
    wanted_insurance = respuesta;
}
void HumanPlayer::setMove(Move movimiento)
{
    wanted_move = movimiento;
}
void HumanPlayer::setBet(int cantidad)
{
    wanted_bet = cantidad;
}

const char *HumanPlayer::name() const
{
    return "Chiquitin valentin";
}
int HumanPlayer::bet(const ITable &, int)
{
    int cantidad = wanted_bet;
    wanted_bet = kBetPending;
    return cantidad;
}

Answer HumanPlayer::insurance(const ITable &, int)
{
    Answer respuesta = wanted_insurance;
    wanted_insurance = Answer::None;
    return respuesta;
}

Move HumanPlayer::play(const ITable &, int, int, const HandState &, std::span<const Card>)
{
    Move movimiento = wanted_move;
    wanted_move.action = Action::None;
    return movimiento;
}