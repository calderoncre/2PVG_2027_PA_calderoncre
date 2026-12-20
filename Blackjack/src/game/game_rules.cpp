#include "game_rules.hpp"
#include "hand_value.hpp"
/** @return Short name shown in the menus. */
const char *GameRules::name() const { return "s"; }

int GameRules::deckCount() const { return 0; }

bool GameRules::spanishDecks() const { return "s"; }

OpeningCard GameRules::openingDealerCard(int index) const
{
    if (index == 0)
        return OpeningCard::FaceDown;
    if (index == 1)
        return OpeningCard::FaceUp;
    else
        return OpeningCard::None;
}

bool GameRules::offersInsurance(std::span<const Card> dealer_up) const
{
    return (dealer_up[0].rank == Rank::Ace);
}

bool GameRules::dealerPeeks(std::span<const Card> dealer_up) const { return false; }

bool canSplit(const HandState &hand, int chips)
{
    if (hand.cards.size() != 2)
        return false;
    return hand.cards[0].rank == hand.cards[1].rank && chips >= hand.stake;
}

bool GameRules::isAllowed(const HandState &hand, int chips, int hand_count, Action action) const
{
    switch (action)
    {
    case Action::None:
        printf("trying to apply() invalid action\n");
        return false;
    case Action::Hit:
        return true;
    case Action::Stand:
        return true;
    case Action::Double:
        return chips >= hand.bet;
    case Action::Split:
        return (canSplit(hand, chips));
    default:
        break;
    }
    return false;
}

BuyRange GameRules::buyRange(const HandState &hand, int chips,
                             int min_bet) const { return {}; }

bool GameRules::endsTurn(const HandState &hand) const
{
    return handValue(hand.cards) >= 21 || hand.doubled;
}

int GameRules::surrenderRefund(const HandState &hand) const
{
    return 0;
}

bool GameRules::decidedBeforeDealer(const HandState &hand) const
{
    return handValue(hand.cards) > 21;
}

bool GameRules::dealerDraws(std::span<const Card> dealer, bool players_waiting) const
{
    return players_waiting && handValue(dealer) < 17;
}

int GameRules::payout(const HandState &hand, std::span<const Card> dealer) const
{
    const int valor_jugador = handValue(hand.cards);
    const int valor_dealer = handValue(dealer);
    const bool blackjack_jugador = hand.cards.size() == 2 && valor_jugador == 21 && !hand.from_split;
    const bool blackjack_dealer = dealer.size() == 2 && valor_dealer == 21;

    // primero resolver los bj naturales
    if (valor_jugador > 21)
        return 0;
    if (blackjack_jugador && blackjack_dealer)
        return hand.bet;
    if (blackjack_jugador)
        return hand.bet * 5 / 2;
    if (blackjack_dealer)
        return 0;

    if (valor_dealer > 21 || valor_jugador > valor_dealer)
        return hand.bet * 2;

    if (valor_jugador == valor_dealer)
        return hand.bet;

    return 0;
}