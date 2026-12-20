#include "bots/calita_bot.hpp"
#include <cstdio>
using namespace blackjack;
//! BOT
const char *BotPlayer::name() const
{
    return "calita bot";
}
int BotPlayer::bet(const ITable &table, int seat)
{
    const float true_count = getTrueCount(table);
    int multiplier = 1;

    if (true_count >= 5.0f)
        multiplier = 6;
    else if (true_count >= 4.0f)
        multiplier = 4;
    else if (true_count >= 3.0f)
        multiplier = 3;
    else if (true_count >= 2.0f)
        multiplier = 2;

    int amount = table.minBet() * multiplier;
    if (amount > table.maxBet())
        amount = table.maxBet();
    if (amount > table.chips(seat))
        amount = table.chips(seat);

    if (amount % 2 != 0)
        --amount;
    if (amount < table.minBet())
        return kSitOut;

    printf("BOT %d | RC: %d | TC: %.2f | Cards: %d | Bet: %d\n", seat, running_count_, true_count, table.cardsLeftInShoe(), amount);
    return amount;
}

Answer BotPlayer::insurance(const ITable &, int)
{
    return Answer::No;
}
bool BotPlayer::isSoftHand(std::span<const Card> cards) const
{
    int total = 0;
    bool existe_as = false;

    for (const Card &card : cards)
    {
        int valor = static_cast<int>(card.rank);

        if (card.rank == Rank::Ace)
            existe_as = true;

        if (valor > 10)
            valor = 10;

        total += valor;
    }

    return existe_as && total + 10 <= 21;
}
Move BotPlayer::play(const ITable &table, int seat, int hand, const HandState &state, std::span<const Card> dealer_up)
{
    Move move{};
    move.action = Action::Hit;
    int valor = 0;
    for (const Card &card : state.cards)
    {
        const int rank = static_cast<int>(card.rank);
        valor += rank > 10 ? 10 : rank;
    }
    const bool soft = isSoftHand(state.cards);
    if (soft)
        valor += 10;
    if (dealer_up.empty())
        return {Action::Stand, 0};

    int dealer = static_cast<int>(dealer_up[0].rank);
    if (dealer == 1)
        dealer = 11;
    else if (dealer > 10)
        dealer = 10;

    // SPLIT
    if (table.isAllowed(seat, hand, Action::Split))
    {
        if (state.cards[0].rank == Rank::Ace ||
            state.cards[0].rank == Rank::Eight)
        {
            move.action = Action::Split;
            return move;
        }
    }

    // SOFT HAND
    if (soft)
    {
        if (valor >= 19 || (valor == 18 && dealer <= 8))
            move.action = Action::Stand;

        return move;
    }

    // HARD HAND
    if (valor >= 17)
        move.action = Action::Stand;

    else if (valor >= 13 && dealer <= 6)
        move.action = Action::Stand;

    else if (valor == 12 && dealer >= 4 && dealer <= 6)
        move.action = Action::Stand;

    // DOUBLE
    else if (table.isAllowed(seat, hand, Action::Double))
    {
        if (valor == 11)
            move.action = Action::Double;

        else if (valor == 10 && dealer <= 9)
            move.action = Action::Double;

        else if (valor == 9 && dealer >= 3 && dealer <= 6)
            move.action = Action::Double;
    }

    return move;
}

int BotPlayer::countCard(const Card &card) const
{
    const int rank = static_cast<int>(card.rank);

    if (rank >= 2 && rank <= 6)
        return 1;

    if (rank >= 10 || card.rank == Rank::Ace)
        return -1;

    return 0;
}

float BotPlayer::getTrueCount(const ITable &table) const
{
    const float remaining_decks = table.cardsLeftInShoe() / 52.0f;
    if (remaining_decks <= 0.0f)
        return 0.0f;
    return running_count_ / remaining_decks;
}

void BotPlayer::onEvent(const GameEvent &event, const ITable &table)
{
    switch (event.type)
    {
    case EventType::RoundEnd:
    {
        // contar cartas de todos los jugadores cuando cabe la ronda
        for (int seat = 0; seat < table.seatCount(); ++seat)
        {
            for (int h = 0; h < table.handCount(seat); ++h)
            {
                HandState hand = table.hand(seat, h);

                for (const Card &card : hand.cards)
                    running_count_ += countCard(card);
            }
        }
        // contar cartas del dealer
        for (const Card &card : table.dealerUpCards())
            running_count_ += countCard(card);
        break;
    }

    // reiniciar en shuffle
    case EventType::Shuffle:
    {
        running_count_ = 0;
        break;
    }

    default:
        break;
    }
}