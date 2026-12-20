#include <cstdio>
#include "../game/blackjack_model.hpp"
#include "../game/human_player.hpp"
#include "bots/calita_bot.hpp"

// Exercise the same model and players used by the graphical game.
int main()
{
    using namespace blackjack;
    GameRules rules;
    BlackjackModel model(rules);
    HumanPlayer human;
    BotPlayer bot;
    IPlayer *players[] = {&human, &bot};
    model.configureSeat(0, true);
    model.configureSeat(1, true);
    for (int round = 1; round <= 10; ++round)
    {
        int bets[kMaxSeats]{};
        human.setBet(model.minBet());
        for (int seat = 0; seat < 2; ++seat)
            bets[seat] = players[seat]->bet(model, seat);
        model.startRound(bets);
        if (model.get_n_active_players() != 2)
            return 1;
        int steps = 0;
        while (model.dealNext())
            if (++steps > 20)
                return 2;
        for (int seat = 0; seat < 2; ++seat)
        {
            if (!model.insuranceOffered(seat))
                continue;
            if (seat == 0)
                human.setInsurance(Answer::No);
            if (players[seat]->insurance(model, seat) == Answer::Yes)
                model.takeInsurance(seat);
        }
        while (model.get_turn() < model.get_n_active_players())
        {
            const int seat = model.currentSeat();
            const int hand = model.currentHand();
            if (seat < 0 || seat >= 2 || ++steps > 100)
                return 3;
            model.startHand(seat, hand);
            while (!model.hand(seat, hand).finished)
            {
                if (++steps > 100)
                    return 4;
                if (seat == 0)
                    human.setMove({Action::Stand, 0});
                const Move move = players[seat]->play(model, seat, hand,
                    model.hand(seat, hand), model.dealerUpCards());
                if (!model.apply(seat, hand, move))
                    return 5;
            }
            if (!model.advanceHand(seat))
                model.advanceTurn();
        }
        while (model.playDealer())
            if (++steps > 150)
                return 6;
        model.settle();
        GameEvent end{};
        end.type = EventType::RoundEnd;
        bot.onEvent(end, model);
        ModelEvent event{};
        while (model.popEvent(&event)) {}
        std::printf("Round %d: human %d, bot %d\n", round, model.chips(0), model.chips(1));
    }
    std::puts("PASS: 10 rounds completed.");
    return 0;
}
