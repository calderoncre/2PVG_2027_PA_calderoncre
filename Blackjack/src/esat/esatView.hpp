#pragma once
#ifndef ESAT_VIEW_HPP
#define ESAT_VIEW_HPP
#include <cassert>
#include <vector>
#include "esat/sprite.h"
#include "esat/window.h"
#include "blackjack/iview.hpp"
#include "blackjack/card.hpp"
#include "../game/tipo_puesto.hpp"
#include "../game/resultado_jugador.hpp"
#include <esat_extra/soloud/soloud.h>
#include <esat_extra/soloud/soloud_wav.h>
#include "sound_types.hpp"
// solucion fede al error de compilacion
#ifdef DrawText
#undef DrawText
#endif
using namespace blackjack;
namespace blackjack
{
    class EsatView : public blackjack::IView
    {
    public:
        EsatView() : selected_chip{-1}, selected_player_spot{-1}, puede_repartir{false}, turn{0},
                     action_Selected{Action::None}, backside_card_sprite{nullptr}, background_card_sprite{nullptr},
                     popup_panel{nullptr}, in_insurance_menu{false}, insurance_answer{Answer::None}, seted_players{0}, seted_bots{0}, seted_dumb_bots{0}, seted_smart_bots{0}, seted_rounds{20}, menu_setted_right{false}
        {
            setEsatText();
            LoadSprites();
            loadSounds();
            setSpotPositions();

            win_width = static_cast<float>(esat::WindowWidth());
            win_height = static_cast<float>(esat::WindowHeight());
            for (int i = 0; i < 4; ++i)
            {
                button_pos[i] = {
                    win_width - 650.0f + i * 150.0f,
                    win_height - 120.0f};
            }
            button_pos[5] = {win_width / 2 - 200, win_height / 2 + 40};
            button_pos[6] = {win_width / 2 + 60, win_height / 2 + 40};
            menu_elements_pos[0] = {win_width / 2 - 448, win_height / 2 - 400}; // logo
            menu_elements_pos[1] = {win_width / 2 - 600, win_height / 2 + 80};  // n_players
            menu_elements_pos[2] = {win_width / 2 - 600, win_height / 2 + 210}; // n_bots
            menu_elements_pos[3] = {win_width / 2 - 140, win_height / 2 + 280}; // boton play
            for (int i = 0; i < 7; i++)
            {
                explosion_start[i] = 0.0f;
                explosion_active[i] = false;
                fireworks_active[i] = false;
            }
        }
        ~EsatView()
        {
            canal.deinit();
            ReleaseSprites();
        };
        int getSelectedChip() const;
        int getSelectedPlayerSpot() const;
        bool get_puede_repartir() const;
        int chipIndex_toValue(int index) const;
        int isBetInSpot(const int *bets) const;
        bool hasBetSelection() const;
        int getPlayers_SettedOnMENU() const;
        int getBotsSettedOnMENU() const;
        int getRoundsSettedMENU() const;
        int getDumbBotsSettedonMENU() const;
        int getSmartBotsSettedonMENU() const;
        void printRounds(int ronda_actual, int rondas_totales) const;

        void printMENU() const;
        void printAPUESTAS(const int *bets) const;
        void printREPARTOS(const ITable &table) const;
        void printJUEGO(const ITable &table) const;
        void printPREMENU() const;
        void printFINAL_SCORE(std::vector<ResultadoJugador> clasificaciones) const;
        void updateMENU();
        void updateAPUESTAS();
        void updateJUEGO();
        Answer getInsuranceAnswer() const;
        void setInInsuranceMenu(bool state);
        void setInsuranceBet(int seat, int importe);
        void printEachPlayerChips(const ITable &table) const;
        bool get_MenuSettedRight() const;
        void setPuestoTipo(int seat, Puesto tipo);

        //! overrides
        virtual int chooseRules(const IRules *const *rules, int count) override;
        IPlayer *human() override;
        void update(const ITable &table) override;
        void draw(const ITable &table) override;
        bool busy() const override;
        bool quit() const override;
        void onEvent(const GameEvent &event, const ITable &table) override;
        Move getActionSelected() const;
        void reiniciarPartida();

    private:
        static const int n_chips_types = 5;
        esat::SpriteHandle card_sprites[kRankCount][kSuitCount]{};
        esat::SpriteHandle card_animations[4][4]{};
        esat::SpriteHandle card_animation_frames[4][4][8]{};
        esat::SpriteHandle button_sprites[8]{};
        esat::SpriteHandle chips_sprites[n_chips_types]{};
        esat::SpriteHandle fichas_referencia_PB[4]{};
        esat::SpriteHandle sprites_fireworks[3][9]{};
        esat::SpriteHandle sprite_sheet[4]{};
        esat::SpriteHandle sprite_explosion[9]{};

        esat::SpriteHandle backside_card_sprite = nullptr;
        esat::SpriteHandle background_card_sprite = nullptr;
        esat::SpriteHandle popup_panel = nullptr;
        esat::SpriteHandle logo_sprite = nullptr;
        esat::SpriteHandle final_score_sprite = nullptr;
        esat::SpriteHandle arrows_menu_sprite[2]{}; // 0 left 1 right

        int seted_players;
        int seted_bots;
        int seted_dumb_bots;
        int seted_smart_bots;
        int seted_rounds;
        esat::SpriteHandle chip_stack_sprite = nullptr;
        esat::Vec2 spot_pos[7]{};
        esat::Vec2 button_pos[7]{};
        esat::Vec2 menu_elements_pos[4]{};
        int selected_chip;        // -1 ninguna
        int selected_player_spot; // -1 ninguno
        bool puede_repartir;
        bool menu_setted_right;
        float win_width;
        float win_height;
        int turn;

        Move action_Selected;
        Answer insurance_answer;
        bool in_insurance_menu;
        int apuestas_insurance[7] = {};

        Puesto tipo_puestos[7] = {};

        double explosion_start[7] = {};
        bool explosion_active[7] = {};
        bool fireworks_active[7] = {};
        double fireworks_start[7] = {};

        //! Soloud audio
        SoLoud::Soloud canal;
        SoLoud::Wav sounds[static_cast<int>(SoundType::COUNT)];
        bool audio_ready = false;

        void drawChipStacks(const int *bets) const;
        void drawChipStacks(const ITable &table) const;
        void drawInsuranceChipStacks(int seat, int importe) const;
        void printSelectableRectangles(esat::Vec2 pos, float ancho, float height) const;
        void printColoredSquare(esat::Vec2 pos, int r, int g, int b) const;
        bool isMouseInsideRect(esat::Vec2 pos, float width, float height) const;
        void printAlphaLerpRect(esat::Vec2 pos, float width, float height) const;
        void DrawMyText(esat::Vec2 pos, float size, const char *text, int r, int g, int b) const;
        void drawFloatingCard(esat::SpriteHandle sprite, float x, float y, float phase) const;
        void printHandSumatory(const ITable &table) const;
        void printTotalChipsAmount(const ITable &table) const;
        const char *value_to_char(blackjack::Rank valor) const;
        const char *suit_to_char(blackjack::Suit suit) const;
        void drawTipoPuestos() const;
        // sonido
        void loadSounds();
        void playSound(SoundType type, float volume = 1.0f);
        SoLoud::Wav &getSound(SoundType type);

        void LoadSprites();
        void ReleaseSprites();
        void setEsatText();
        Move getInputReturnMove();
        Answer getInputReturnAnswer();
        esat::SpriteHandle getSpriteFromCard(Card card);
        void setSpotPositions();
        void drawAnimationOnce(const esat::SpriteHandle *frames, float x, float y, double start_time);
        void drawFireworks(int seat);
        void drawInsurancePanel() const;
        void onReadyPressed();
    };
}

#endif