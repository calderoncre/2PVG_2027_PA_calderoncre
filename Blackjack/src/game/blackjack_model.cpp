#include <vector>
#include "blackjack_model.hpp"
#include "cassert"
#include "hand_value.hpp"
namespace blackjack
{
    // pasamos la vista al controlador desde iOberver
    //  los eventos los emites desde la view
    //  el futuro player escuchará eventos

    int BlackjackModel::get_turn() const
    {
        return turn_;
    }
    int BlackjackModel::get_n_active_players() const
    {
        return n_active_players_;
    }
    int BlackjackModel::get_insurance_bet(int seat) const
    {
        return seats_[seat].insurance_bet;
    }
    bool BlackjackModel::substractChips(int quantity, int seat)
    {
        if (seats_[seat].chips >= quantity && seats_[seat].chips > 0)
        {
            seats_[seat].chips -= quantity;
            return true;
        }
        else
            return false;
    }

    void BlackjackModel::initDealerCards(int n_barajas)
    {
        for (int k = 0; k < n_barajas; k++)
        {
            for (int i = 0; i < kRankCount; i++)
            {
                for (int j = 0; j < kSuitCount; j++)
                {
                    Rank rank = static_cast<Rank>(i + 1);
                    Suit suit = static_cast<Suit>(j);
                    Card card(rank, suit);
                    pile_deck_.emplace_back(rank, suit);
                }
            }
        }

        printf("cartas añadidas: %d\n", static_cast<int>(pile_deck_.size()));
    }

    HandState BlackjackModel::initPlayerHand()
    {
        HandState hand;
        // hand.stake = se lo pasa esatView
        hand.bet = hand.stake;
        hand.result = 0;
        hand.from_split = false;
        hand.split_aces = false;
        hand.doubled = false;
        hand.twisted = false;
        hand.surrendered = false;
        hand.rescued = false;
        hand.finished = false;
        return hand;
    }

    void BlackjackModel::initTableSettings()
    {
        table_settings_.max_bet = maxBet();
        table_settings_.min_bet = minBet();
        // ojo con esto  antes estaba a 0 y 0
        table_settings_.seat_count = kMaxSeats;
        table_settings_.starting_chips = 1000;
        table_settings_.seed = 16; // posteriormente rand();
    }

    void BlackjackModel::configureSeat(int seat, bool ocupado)
    {
        if (ocupado)
            seats_[seat].chips = table_settings_.starting_chips;
        else
            seats_[seat].chips = 0;
    }

    void BlackjackModel::addCardtoPlayer(Card card, int seat, int hand)
    {
        seats_[seat].hand[hand].cards.push_back(card);
        HandState mano = this->hand(seat, hand);
        //! pushear evento
        if (handValue(mano.cards) > 21)
        {
            ModelEvent event{};
            event.type = ModelEventType::HandBust;
            event.seat = seat;
            event.hand = hand;

            pending_events_.push(event);
        }
        if (handValue(mano.cards) == 21)
        {
            ModelEvent event{};
            event.type = ModelEventType::OnBlackjack;
            event.seat = seat;
            event.hand = hand;

            pending_events_.push(event);
        }
    }

    void BlackjackModel::addCardtoDealer(Card card, int vuelta)
    {
        if (vuelta > 2)
            return;
        if (model_rules_.openingDealerCard(vuelta) == OpeningCard::None)
            return;
        if (model_rules_.openingDealerCard(vuelta) == OpeningCard::FaceDown)
            hidden_dcards_.push_back(card);
        else if (model_rules_.openingDealerCard(vuelta) == OpeningCard::FaceUp)
            up_dcards_.push_back(card);
    }

    bool BlackjackModel::get_mark_cut() const
    {
        return mark_cut_;
    }

    Card BlackjackModel::extractLastCard(std::vector<Card> &deck)
    {
        if (&deck == &pile_deck_)
            onEmptyPileDeck();

        assert(!deck.empty());
        Card card = deck.back();
        deck.pop_back();
        return card;
    }

    Card BlackjackModel::extractCard(int index) // ! quitar no se usa de momento
    {
        assert(index >= 0 && index < static_cast<int>(pile_deck_.size()));
        Card card = pile_deck_[index];
        pile_deck_.erase(pile_deck_.begin() + index);
        return card;
    }

    //! ITable
    const char *BlackjackModel::rulesName() const
    {
        return model_rules_.name();
    }

    int BlackjackModel::minBet() const
    {
        return 10;
    }

    int BlackjackModel::maxBet() const
    {
        return 500;
    }

    int BlackjackModel::cardsLeftInShoe() const
    {
        return static_cast<int>(pile_deck_.size());
    }

    int BlackjackModel::seatCount() const
    {
        return kMaxSeats;
    }

    void BlackjackModel::set_active_players()
    {
        n_active_players_ = 0;
        int index = -1;
        for (int seat = 0; seat < seatCount(); ++seat)
        {
            if (!seats_[seat].hand.empty())
            {
                ++index;
                current_playing_[index] = seat;
                ++n_active_players_;
            }
        }
    }

    int BlackjackModel::chips(int seat) const
    {
        return seats_[seat].chips;
    }

    int BlackjackModel::handCount(int seat) const
    {
        return static_cast<int>(seats_[seat].hand.size());
    }

    HandState BlackjackModel::hand(int seat, int hand) const
    {
        const HandData &data = seats_[seat].hand[hand];
        HandState result = data.state;
        result.cards = std::span<const Card>(data.cards); // cargo mi data en su span para poder consultar
        return result;
    }

    int BlackjackModel::dealerHiddenCount() const
    {
        return static_cast<int>(hidden_dcards_.size());
    }

    int BlackjackModel::insuranceResult(int seat) const
    {
        return seats_[seat].insurance_result;
    }

    std::span<const Card> BlackjackModel::dealerUpCards() const
    {
        return std::span<const Card>(up_dcards_);
    }

    BuyRange BlackjackModel::buyRange(int, int) const
    {
        return {1, 0};
    }

    //! IModel
    void BlackjackModel::startRound(const int *bets)
    {
        discardRoundCards(); // antes del clear
        current_vuelta_ = 0;
        current_spot_ = 0;
        turn_ = 0;
        hand_count_ = 0;
        hidden_dcards_.clear();
        up_dcards_.clear();
        if (checkMarkCut())
            mark_cut_ = true;
        for (int i = 0; i < kMaxSeats; i++)
        {
            seats_[i].hand.clear();
            seats_[i].insurance_bet = 0;
            seats_[i].insurance_result = 0;

            if (bets[i] < minBet() || bets[i] > maxBet() || bets[i] % 2 != 0)
                continue;

            if (!substractChips(bets[i], i))
                continue;

            HandData tmp_hand{};
            tmp_hand.state.stake = bets[i];
            tmp_hand.state.bet = bets[i];
            seats_[i].hand.push_back(tmp_hand);
            printf("sitio: %d, chips: %d\n", i, seats_[i].chips);
        }
        if (need_to_shuffle_)
        {
            std::shuffle(pile_deck_.begin(), pile_deck_.end(), generator_);
            need_to_shuffle_ = false;
        }
        if (mark_cut_)
        {
            while (!discard_deck_.empty())
            {
                Card card_to_pile = extractLastCard(discard_deck_);
                pile_deck_.push_back(card_to_pile);
            }
            std::shuffle(pile_deck_.begin(), pile_deck_.end(), generator_);
            mark_cut_ = false;
        }
        set_active_players(); // setear jugadores activos en esta ronda
    }
    void BlackjackModel::onEmptyPileDeck()
    {
        if (!pile_deck_.empty())
            return;
        while (!discard_deck_.empty())
        {
            pile_deck_.push_back(discard_deck_.back());
            discard_deck_.pop_back();
        }
        std::shuffle(pile_deck_.begin(), pile_deck_.end(), generator_);
        mark_cut_ = true; // para recordar que al empezar la siguiente ronda toca reunir y barajar todo, aunque hayan mas de 52 cards
    }
    bool BlackjackModel::dealNext()
    {
        //! Falta Consultar openingDealerCard(current_vuelta) para saber si el dealer recibe carta y si va visible u oculta.
        //! Registrar los eventos de las cartas repartidas

        while (current_vuelta_ < 2)
        {
            if (current_spot_ < kMaxSeats)
            {
                const int seat = current_spot_;
                ++current_spot_; // para el siguiente ya lo preparo
                if (seats_[seat].hand.empty())
                    continue;

                // extraer carta
                Card card = extractLastCard(pile_deck_);
                addCardtoPlayer(card, seat, 0);
                // repartir si corresponde
                return true;
            }
            // repartir al dealer
            Card card = extractLastCard(pile_deck_);
            addCardtoDealer(card, current_vuelta_);
            // preparar la siguiente vuelta
            current_spot_ = 0;
            ++current_vuelta_;
            return true;
        }
        return false;
    }

    bool BlackjackModel::dealerHasBlackjack() const
    {
        // blackjack natural son dos cartas, ninguna más
        if (up_dcards_.size() + hidden_dcards_.size() != 2)
            return false;
        bool has_ace = false;
        bool has_ten = false;

        // comprobar cartas visibles
        for (const Card &card : up_dcards_)
        {
            if (card.rank == Rank::Ace)
                has_ace = true;

            if (card.rank == Rank::Ten ||
                card.rank == Rank::Jack ||
                card.rank == Rank::Queen ||
                card.rank == Rank::King)
            {
                has_ten = true;
            }
        }

        // cartas ocultas
        for (const Card &card : hidden_dcards_)
        {
            if (card.rank == Rank::Ace)
                has_ace = true;

            if (card.rank == Rank::Ten ||
                card.rank == Rank::Jack ||
                card.rank == Rank::Queen ||
                card.rank == Rank::King)
            {
                has_ten = true;
            }
        }

        return has_ace && has_ten;
    }

    void BlackjackModel::advanceTurn()
    {
        assert(turn_ >= 0 && turn_ <= 7 && "turno fuera de rango");
        hand_count_ = 0;
        ++turn_;
    }

    bool BlackjackModel::advanceHand(int seat)
    {
        // si existe mano posible para avanzar
        if (hand_count_ + 1 < static_cast<int>(seats_[seat].hand.size()))
        {
            ++hand_count_;
            return true;
        }
        return false;
    }

    bool BlackjackModel::insuranceOffered(int seat) const
    {
        if (seat < 0 || seat >= seatCount())
            return false;
        // consulta las reglas y comprueba que ese puesto participa y tiene fichas suficientes
        if (!model_rules_.offersInsurance(up_dcards_))
            return false;
        // no participa
        if (handCount(seat) == 0)
            return false;
        HandState mano = this->hand(seat, 0);
        int coste_seguro = mano.stake / 2; // conservar al menos la mirad de lo apostado

        return seats_[seat].chips >= coste_seguro;
    }

    void BlackjackModel::takeInsurance(int seat)
    {
        //  * @brief Places the insurance side bet: half the stake (R14).
        //  * @param seat A seat for which insuranceOffered() is true.
        if (seats_[seat].insurance_bet > 0)
            return;
        // calcular el importe del seguro
        int cantidad_seguro = seats_[seat].hand[0].state.stake / 2;

        // descontar las fichas del playeer
        if (!substractChips(cantidad_seguro, seat))
            return;
        // registrar la apuesta del seguro
        seats_[seat].insurance_bet = cantidad_seguro;
    }

    PeekResult BlackjackModel::peek()
    {
        return PeekResult::NoPeek;
    }

    void BlackjackModel::startHand(int seat, int hand)
    {
        // 1 acceder al jugador y a su mano
        const HandState &mano = this->hand(seat, hand);

        // 2 comprobar si la mano procede de un split
        //     y necesita su segunda carta
        if (mano.from_split && static_cast<int>(mano.cards.size()) < 2)
        {
            // 3 si la necesita
            //    extraer carta de pile_deck
            //    añadir carta a la mano del jugador
            Card card = extractLastCard(pile_deck_);
            addCardtoPlayer(card, seat, hand);
        }
        // 4 comprobar si la mano debe finalizar
        HandState actualizada = this->hand(seat, hand);
        seats_[seat].hand[hand].state.finished =
            model_rules_.endsTurn(actualizada);
    }

    bool BlackjackModel::apply(int seat, int hand, const Move &move)
    {
        if (!isAllowed(seat, hand, move.action))
            return false;
        switch (move.action)
        {
        case Action::None:
            printf("trying to apply() invalid action\n");
            return false;

        case Action::Hit:
        {
            Card card_to_deal = extractLastCard(pile_deck_);
            addCardtoPlayer(card_to_deal, seat, hand);
            HandState tmp_hand = this->hand(seat, hand);
            if (model_rules_.endsTurn(tmp_hand))
                seats_[seat].hand[hand].state.finished = true;
            return true;
        }

        case Action::Stand:
            seats_[seat].hand[hand].state.finished = true;
            return true;

        case Action::Double:
        {
            const int apuesta = seats_[seat].hand[hand].state.bet;
            if (!substractChips(apuesta, seat))
                return false;

            seats_[seat].hand[hand].state.bet *= 2;
            seats_[seat].hand[hand].state.doubled = true;

            Card card = extractLastCard(pile_deck_);
            addCardtoPlayer(card, seat, hand);
            HandState tmp_hand = this->hand(seat, hand);
            if (model_rules_.endsTurn(tmp_hand))
                seats_[seat].hand[hand].state.finished = true;
            return true;
        }

        case Action::Split:
        {
            // cobrar apuesta
            const int apuesta = seats_[seat].hand[hand].state.bet;
            if (!substractChips(apuesta, seat))
                return false;
            const bool son_ases = seats_[seat].hand[hand].cards[0].rank == Rank::Ace;

            // la magia
            HandData new_hand = seats_[seat].hand[hand];
            new_hand.cards.erase(new_hand.cards.begin());
            seats_[seat].hand[hand].cards.pop_back();
            // marcar como divididas
            // from split , from aces activar
            seats_[seat].hand[hand].state.from_split = true;
            seats_[seat].hand[hand].state.split_aces = son_ases;
            seats_[seat].hand[hand].state.finished = false;

            new_hand.state.from_split = true;
            new_hand.state.split_aces = son_ases;
            new_hand.state.finished = false;
            new_hand.state.stake = apuesta;
            new_hand.state.bet = apuesta;

            seats_[seat].hand.push_back(new_hand);
            Card card = extractLastCard(pile_deck_);
            addCardtoPlayer(card, seat, hand);

            // sin esta comprobacion en 10 + 10 por ejemplo, separaría y en la primera mano recibo As (21) y todavia podria pulsar hit. error, debe acabar
            HandState actualizada = this->hand(seat, hand);
            seats_[seat].hand[hand].state.finished = model_rules_.endsTurn(actualizada);
            return true;
        }

        default:
            break;
        }
        return false;
    }

    bool BlackjackModel::isAllowed(int seat, int hand, Action action) const
    {
        const HandState &hand_ = this->hand(seat, hand);
        if (hand_.finished || action == Action::None)
            return false;
        return (model_rules_.isAllowed(hand_, chips(seat), handCount(seat), action));
    }
    void BlackjackModel::resetHandCount()
    {
        hand_count_ = 0;
    }

    SeatState BlackjackModel::get_seat(int seat) const
    {
        return seats_[seat];
    }

    bool BlackjackModel::playDealer()
    {
        // turn up card/s
        if (!hidden_dcards_.empty())
        {
            // paso al carta de hidden cards a up cards
            Card card = hidden_dcards_.back();
            hidden_dcards_.pop_back();
            up_dcards_.push_back(card);
            return true;
        }
        // draw card mientras pueda
        if (model_rules_.dealerDraws(up_dcards_, hasHandsDependingOnDealer()))
        {
            up_dcards_.push_back(extractLastCard(pile_deck_));
            return true;
        }
        return false;
    }

    bool BlackjackModel::hasHandsDependingOnDealer()
    {
        // por cada asiento
        for (int i = 0; i < seatCount(); i++)
        {
            // por cada mano de cada asiento
            for (int j = 0; j < handCount(i); j++)
            {
                HandState mano = this->hand(i, j);
                if (!model_rules_.decidedBeforeDealer(mano)) // de momento si no es > 21
                    return true;
            }
        }
        return false;
    }

    void BlackjackModel::settle() // decidir que jugdores han ganado, perdido o empatado con el crupier
    {
        const bool dealer_blackjack = dealerHasBlackjack();
        for (int seat = 0; seat < seatCount(); seat++)
        {
            for (int i = 0; i < handCount(seat); i++)
            {
                // obtener la mano del jugador
                HandState mano = this->hand(seat, i);

                // consultar las reglas para determinar
                //    el resultado de la mano
                // calcular ganancias y pérdidas
                int pago = model_rules_.payout(mano, up_dcards_);

                // guardar el resultado
                //    seats[seat].hand[i].state.result
                seats_[seat].hand[i].state.result = pago - mano.bet;
                // actualizar las fichas del jugador
                seats_[seat].chips += pago;
            }
            // ! liquidar el seguro de este jugador (de momento no hay seguro)
            if (seats_[seat].insurance_bet > 0)
            {
                int cant_seguro = seats_[seat].insurance_bet;
                if (dealer_blackjack)
                {
                    seats_[seat].insurance_result = cant_seguro * 2;
                    seats_[seat].chips += cant_seguro * 3;
                }
                else
                {
                    seats_[seat].insurance_result = -cant_seguro;
                }
            }
        }
    }

    void BlackjackModel::restartGame()
    {
        for (int i = 0; i < kMaxSeats; ++i)
        {
            seats_[i].hand.clear();
            seats_[i].chips = 0;
            seats_[i].insurance_bet = 0;
            seats_[i].insurance_result = 0;
            current_playing_[i] = 0;
        }

        pile_deck_.clear();
        discard_deck_.clear();
        up_dcards_.clear();
        hidden_dcards_.clear();

        while (!pending_events_.empty())
            pending_events_.pop();

        turn_ = 0;
        hand_count_ = 0;
        n_active_players_ = 0;
        current_vuelta_ = 0;
        current_spot_ = 0;

        players_waiting_ = true;
        round_settled_ = false;
        need_to_shuffle_ = true;
        mark_cut_ = false;

        initDealerCards(4); // Las mismas cuatro barajas del constructor.
    }

    void BlackjackModel::discardRoundCards()
    {
        // cartas de lo jugadores
        for (int seat = 0; seat < seatCount(); seat++)
        {
            for (int hand = 0; hand < handCount(seat); hand++)
            {
                HandState mano = this->hand(seat, hand);
                for (const Card &card : mano.cards)
                {
                    if (!mano.cards.empty())
                        discard_deck_.push_back(card);
                }
            }
        }
        // cartas del dealer
        for (const Card &card : dealerUpCards())
        {
            if (!dealerUpCards().empty())
                discard_deck_.push_back(card);
        }
        for (const Card &card : dealerHiddenCards())
        {
            if (!dealerHiddenCards().empty())
                discard_deck_.push_back(card);
        }
    }
    bool BlackjackModel::checkMarkCut() const
    {
        return static_cast<int>(pile_deck_.size()) <= 52;
    }

    std::span<const Card> BlackjackModel::dealerHiddenCards() const
    {
        return hidden_dcards_;
    }

    void BlackjackModel::set_round_settled(bool estado)
    {
        round_settled_ = estado;
    }

    bool BlackjackModel::get_round_settled() const
    {
        return round_settled_;
    }

    bool BlackjackModel::popEvent(ModelEvent *event)
    {
        if (pending_events_.empty())
            return false;

        *event = pending_events_.front(); // consultar el primer evento pendinete
        pending_events_.pop();

        return true;
    }

    int BlackjackModel::currentSeat() const
    {
        if (turn_ < 0 || turn_ >= n_active_players_)
            return -1;
        return current_playing_[turn_];
    }

    int BlackjackModel::currentHand() const
    {
        return hand_count_;
    }

}