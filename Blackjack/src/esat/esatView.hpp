/**
 * @file esatView.hpp
 * @brief Implements the graphical user interface of the Blackjack game.
 *
 * Handles rendering, mouse input, sound effects and animations
 * using the ESAT and SoLoud libraries.
 *
 * @author Beltran Calderon Crespo
 * @date 2026-12-20
 */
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
#include "blackjack/Imodel.hpp"
#include "sound_types.hpp"
// Fede solution to compilation soloud error
#ifdef DrawText
#undef DrawText
#endif

namespace blackjack
{
    /**
     * @brief Implements the graphical view of the Blackjack game.
     *
     * Displays the table, cards, chips, menus and final ranking.
     * Processes user input and responds to game events through
     * visual animations and sound effects.
     */
    class EsatView : public blackjack::IView
    {
    public:
        /**
         * @brief Initializes the graphical and audio resources of the view.
         *
         * Loads sprites and sounds, configures the text style and
         * calculates the positions of the interface elements.
         * Initializes the menu settings and player selections.
         */
        EsatView() : selected_chip_{-1}, selected_player_spot_{-1}, can_deal_{false}, turn_{0},
                     action_Selected_{Action::None}, backside_card_sprite_{nullptr}, background_card_sprite_{nullptr},
                     popup_panel_{nullptr}, in_insurance_menu_{false}, insurance_answer_{Answer::None}, selected_players_{0},
                     selected_bots_{0}, selected_dumb_bots_{0}, selected_smart_bots_{0}, selected_rounds_{20}, menu_setted_right_{false}
        {
            setEsatText();
            loadSprites();
            loadSounds();
            setSpotPositions();

            win_width_ = static_cast<float>(esat::WindowWidth());
            win_height_ = static_cast<float>(esat::WindowHeight());

            for (int i = 0; i < 4; ++i)
                button_pos_[i] = {win_width_ - 650.0f + i * 150.0f, win_height_ - 120.0f};
            button_pos_[5] = {win_width_ / 2 - 200, win_height_ / 2 + 40};
            button_pos_[6] = {win_width_ / 2 + 60, win_height_ / 2 + 40};

            menu_elements_pos_[0] = {win_width_ / 2 - 448, win_height_ / 2 - 400}; // logo
            menu_elements_pos_[1] = {win_width_ / 2 - 600, win_height_ / 2 + 80};  // n_players
            menu_elements_pos_[2] = {win_width_ / 2 - 600, win_height_ / 2 + 210}; // n_bots
            menu_elements_pos_[3] = {win_width_ / 2 - 140, win_height_ / 2 + 280}; // boton play
            for (int i = 0; i < 7; i++)
            {
                explosion_start_[i] = 0.0f;
                explosion_active_[i] = false;
                fireworks_active_[i] = false;
            }
        }
        /**
         * @brief Releases the resources allocated by the view.
         *
         * Shuts down the audio engine and releases all loaded sprites
         * and animation frames.
         */
        ~EsatView();

        /**
         * @brief Implements the optional rule selection hook.
         * @param rules Available rule sets.
         * @param count Number of rule sets.
         * @return -1 because the game uses fixed rules.
         */
        virtual int chooseRules(const IRules *const *rules, int count) override;
        /**
         * @brief Implements the optional human player factory.
         * @return Null because the controller owns the players.
         */
        IPlayer *human() override;
        /**
         * @brief Provides the unused general update hook.
         * @param table Current table state.
         */
        void update(const ITable &table) override;
        /**
         * @brief Draws all visible hands and highlights the active seat.
         * @param table Current table state.
         */
        void draw(const ITable &table) override;
        /**
         * @brief Checks whether input must wait.
         * @return False because effects are asynchronous.
         */
        bool busy() const override;
        /**
         * @brief Checks for a view exit request.
         * @return False because the main loop handles exit.
         */
        bool quit() const override;
        /**
         * @brief Triggers sounds and animations for a game event.
         * @param event Event to display.
         * @param table Current table state.
         */
        void onEvent(const GameEvent &event, const ITable &table) override;

        /**
         * @brief Reads the selected action.
         * @return Move chosen in the game panel.
         */
        Move getActionSelected() const;
        /**
         * @brief Reads the betting panel selection.
         * @return Selected chip index.
         */
        int get_selected_chip() const;
        /**
         * @brief Reads the betting target.
         * @return Selected seat index.
         */
        int get_selected_player_spot() const;
        /**
         * @brief Checks the deal button.
         * @return True when dealing was requested.
         */
        bool get_puede_repartir() const;
        /**
         * @brief Checks the game setup.
         * @return True when the selected settings are ready.
         */
        bool get_menu_seted_right() const;
        /**
         * @brief Converts a button index into a wager.
         * @param index Chip button index.
         * @return Value of the chip.
         */
        int chipIndexToValue(int index) const;
        /**
         * @brief Checks the current betting input.
         * @return True when a chip and seat are selected.
         */
        bool hasBetSelection() const;
        /**
         * @brief Reads the human player setting.
         * @return Number of human players.
         */
        int get_selected_players() const;
        /**
         * @brief Reads the Calita setting.
         * @return Number of Calita bots.
         */
        int get_selected_calita_bots() const;
        /**
         * @brief Reads the game length setting.
         * @return Requested round count.
         */
        int get_selected_rounds() const;
        /**
         * @brief Reads the DumbBot setting.
         * @return Number of DumbBot players.
         */
        int get_selected_dumb_bots() const;
        /**
         * @brief Reads the SmartBot setting.
         * @return Number of SmartBot players.
         */
        int get_selected_smart_bots() const;
        /**
         * @brief Displays round progress.
         * @param ronda_actual Round shown on the table.
         * @param rondas_totales Number of rounds selected.
         */
        void drawRounds(int ronda_actual, int rondas_totales) const;
        /**
         * @brief Draws the player configuration menu.
         */
        void drawkMENU() const;
        /**
         * @brief Draws the betting controls and wagers.
         * @param bets Initial wagers indexed by seat.
         */
        void drawkBETTING(const int *bets) const;
        /**
         * @brief Displays the opening deal.
         * @param table Current table state.
         */
        void drawkDEALING(const ITable &table) const;
        /**
         * @brief Displays the table and player controls.
         * @param table Current table state.
         */
        void drawkGAME(const ITable &table) const;
        /**
         * @brief Draws the title screen.
         */
        void drawkPREMENU() const;
        /**
         * @brief Displays the final standings.
         * @param clasificaciones Players ordered by final position.
         */
        void drawkFINAL_SCORE(std::vector<PlayerResult> clasificaciones) const;
        /**
         * @brief Reads the insurance prompt.
         * @return Selected answer or None while waiting.
         */
        Answer getInsuranceAnswer() const;
        /**
         * @brief Displays the chip balance of each player.
         * @param table Current table state.
         */
        void drawEachPlayerChips(const ITable &table) const;

        /**
         * @brief Stores the player type for rendering.
         * @param seat Seat index.
         * @param tipo Player type assigned to this seat.
         */
        void set_seat_type(int seat, SeatType tipo);
        /**
         * @brief Switches between the insurance and action controls.
         * @param state True while the insurance prompt is open.
         */
        void setInInsuranceMenu(bool state);
        /**
         * @brief Updates the displayed insurance wager.
         * @param seat Seat index.
         * @param amount Chips placed on insurance.
         */
        void setInsuranceBet(int seat, int amount);
        /**
         * @brief Resets the view for another game.
         */
        void restartGame();
        /**
         * @brief Processes changes to the game setup.
         */
        void updatekMENU();
        /**
         * @brief Processes chip and seat selections.
         */
        void updatekBETTING();
        /**
         * @brief Processes the insurance or action buttons.
         */
        void updatekGAME();

    private:
        /**
         * @brief Draws the initial chip stacks during the betting phase.
         * @param bets Array containing the amount wagered at each seat.
         */
        void drawChipStacks(const int *bets) const;

        /**
         * @brief Draws the chip stacks associated with each active hand.
         * @param table Current table state containing the hand bets.
         */
        void drawChipStacks(const ITable &table) const;

        /**
         * @brief Draws the insurance chip stack of a player.
         * @param seat Index of the player's seat.
         * @param importe Amount of chips wagered on insurance.
         */
        void drawInsuranceChipStacks(int seat, int importe) const;

        /**
         * @brief Highlights a selectable area when the mouse is over it.
         * @param pos Top-left position of the rectangle.
         * @param width Width of the rectangle.
         * @param height Height of the rectangle.
         */
        void drawSelectableRectangles(esat::Vec2 pos, float width, float height) const;

        /**
         * @brief Draws a filled rectangle using the specified RGB color.
         * @param pos Top-left position of the rectangle.
         * @param r Red color component.
         * @param g Green color component.
         * @param b Blue color component.
         */
        void drawColoredSquare(esat::Vec2 pos, int r, int g, int b) const;

        /**
         * @brief Checks whether the mouse cursor is inside a rectangle.
         * @param pos Top-left position of the rectangle.
         * @param width Width of the rectangle.
         * @param height Height of the rectangle.
         * @return True if the cursor is inside the rectangle.
         */
        bool isMouseInsideRect(esat::Vec2 pos, float width, float height) const;

        /**
         * @brief Draws a rectangle with a periodically changing opacity.
         * @param pos Top-left position of the rectangle.
         * @param width Width of the rectangle.
         * @param height Height of the rectangle.
         */
        void drawAlphaLerpRect(esat::Vec2 pos, float width, float height) const;

        /**
         * @brief Draws colored text with a dark shadow.
         * @param pos Position of the text.
         * @param size Font size.
         * @param text Text to display.
         * @param r Red color component.
         * @param g Green color component.
         * @param b Blue color component.
         */
        void drawTextWithShadow(esat::Vec2 pos, float size, const char *text,
                                int r, int g, int b) const;

        /**
         * @brief Draws a sprite with a smooth floating animation.
         * @param sprite Sprite to display.
         * @param x Initial horizontal position.
         * @param y Initial vertical position.
         * @param phase Phase offset used to vary the floating movement.
         */
        void drawFloatingSprite(esat::SpriteHandle sprite, float x, float y,
                                float phase) const;

        /**
         * @brief Displays the total value of each player's hand.
         *
         * Uses different colors depending on whether the hand value
         * is below, equal to or above 21.
         *
         * @param table Current table state containing the player hands.
         */
        void drawHandSumatory(const ITable &table) const;

        /**
         * @brief Displays the remaining chips of each occupied seat.
         * @param table Current table state containing player balances.
         */
        void drawPlayerBalances(const ITable &table) const;

        /**
         * @brief Converts a card rank into its corresponding sprite name.
         * @param rank Rank of the card.
         * @return String representing the card rank.
         */
        const char *rankToString(blackjack::Rank rank) const;

        /**
         * @brief Converts a card suit into its corresponding sprite name.
         * @param suit Suit of the card.
         * @return String representing the card suit.
         */
        const char *suitToString(blackjack::Suit suit) const;

        /**
         * @brief Draws the identification chip of each occupied seat
         * according to its player type.
         */
        void drawSeatTypes() const;

        /**
         * @brief Loads the game sound effects and background music.
         *
         * Starts looping the background music when audio is available.
         */
        void loadSounds();

        /**
         * @brief Plays a previously loaded sound.
         * @param type Sound to play.
         * @param volume Playback volume, set to 1.0 by default.
         */
        void playSound(SoundType type, float volume = 1.0f);

        /**
         * @brief Retrieves a sound from the sound collection.
         * @param type Sound to retrieve.
         * @return Reference to the corresponding audio resource.
         */
        SoLoud::Wav &getSound(SoundType type);

        /**
         * @brief Loads all graphical resources required by the view.
         *
         * Loads cards, chips, buttons, backgrounds and sprite sheets,
         * extracting the individual frames used by animations.
         */
        void loadSprites();



        /**
         * @brief Configures the default font and text size used by ESAT.
         */
        void setEsatText();

        /**
         * @brief Processes mouse input from the player action buttons.
         * @return The selected move, or a move with Action::None
         * if no action has been selected.
         */
        Move readPlayerMove();

        /**
         * @brief Processes mouse input from the insurance buttons.
         * @return The selected answer, or Answer::None if neither
         * button has been pressed.
         */
        Answer readInsuranceAnswer();

        /**
         * @brief Retrieves the sprite associated with a card.
         *
         * Returns the current animation frame for aces and face cards,
         * or a static sprite for numerical cards.
         *
         * @param card Card to display.
         * @return Sprite handle corresponding to the card.
         */
        esat::SpriteHandle getSpriteFromCard(Card card);

        /**
         * @brief Calculates the position of each seat according to
         * the current window dimensions
         */
        void setSpotPositions();

        /**
         * @brief Draws the current frame of a non-looping animation
         *
         * Displays nine frames at intervals of 100 milliseconds
         *
         * @param frames Array containing the animation frames
         * @param x Horizontal position of the animation
         * @param y Vertical position of the animation
         * @param start_time Animation starting time in milliseconds
         */
        void drawAnimationOnce(const esat::SpriteHandle *frames,
                               float x, float y, double start_time);

        /**
         * @brief Draws three consecutive firework animations above
         * the specified seat
         * @param seat Index of the player's seat
         */
        void drawFireworks(int seat);

        /**
         * @brief Draws the insurance confirmation panel and its
         * acceptance and rejection buttons
         */
        void drawInsurancePanel() const;

        /**
         * @brief Validates the player configuration when Ready is pressed
         *
         * Checks that the total number of players is between one and
         * seven, resetting the selection if the seat limit is exceeded
         */
        void onReadyPressed();

        //! Attributes
        // Audio resources
        SoLoud::Soloud audio_engine_; ///< Audio engine used for sound playback
        /// Collection of sound effects and background music
        SoLoud::Wav sounds_[static_cast<int>(SoundType::kCOUNT)];
        bool audio_ready_ = false; ///< Whether the audio engine is available

        // !Sprite resources
        static const int n_chips_types_ = 5; ///< Number of chip denominations.
        /// Card sprites organized by rank and suit
        esat::SpriteHandle card_sprites_[kRankCount][kSuitCount]{};
        /// Original sprite sheets for animated cards
        esat::SpriteHandle card_animations_[4][4]{};
        /// Individual animation frames for aces and face cards.
        esat::SpriteHandle card_animation_frames_[4][4][8]{};
        /// Sprites used by the interactive buttons
        esat::SpriteHandle button_sprites_[8]{};
        /// Chip sprites representing different betting values.
        esat::SpriteHandle chips_sprites_[n_chips_types_]{};
        /// Identification chips for each player type
        esat::SpriteHandle chips_player_reference_[4]{};
        /// Animation frames for the three firework effects.
        esat::SpriteHandle sprites_fireworks_[3][9]{};
        /// Original sprite sheets for fireworks and explosions.
        esat::SpriteHandle sprite_sheet_[4]{};
        /// Individual frames of the explosion animation
        esat::SpriteHandle sprite_explosion_[9]{};
        /// Sprite used to display face-down cards
        esat::SpriteHandle backside_card_sprite_ = nullptr;
        /// Background sprite of the Blackjack table.
        esat::SpriteHandle background_card_sprite_ = nullptr;
        /// Background panel used for insurance decisions.
        esat::SpriteHandle popup_panel_ = nullptr;
        /// Blackjack title displayed in the main menu
        esat::SpriteHandle logo_sprite_ = nullptr;
        /// Sprite displayed on the final score screen
        esat::SpriteHandle final_score_sprite_ = nullptr;
        /// Menu navigation arrows. Index 0 is left and 1 is right.
        esat::SpriteHandle arrows_menu_sprite_[2]{};
        /// Sprite representing a stack of wagered chips.
        esat::SpriteHandle chip_stack_sprite_ = nullptr;

        // ! menu configuration
        int selected_players_;    ///< Number of human players selected.
        int selected_bots_;       ///< Number of Calita bots selected
        int selected_dumb_bots_;  ///< Number of Dumb bots selected
        int selected_smart_bots_; ///< Number of Smart bots selected
        int selected_rounds_;     ///< Number of rounds selected

        // Interface positions
        esat::Vec2 spot_pos_[kMaxSeats]{};   ///< Position of each table seat
        esat::Vec2 button_pos_[kMaxSeats]{}; ///< Interactive button positions
        esat::Vec2 menu_elements_pos_[4]{};  ///< Main menu element positions

        // Player selection and game state
        int selected_chip_;        ///< Selected chip index, or -1 if none
        int selected_player_spot_; ///< Selected seat index, or -1 if none
        bool can_deal_;            ///< Whether dealing can begin
        bool menu_setted_right_;   ///< Whether the menu configuration is valid.
        float win_width_;          ///< Width of the game window.
        float win_height_;         ///< Height of the game window
        int turn_;                 ///< Current turn index.

        // Player input
        Move action_Selected_;            ///< Current move selected by the player
        Answer insurance_answer_;         ///< Player's response to the insurance offer.
        bool in_insurance_menu_;          ///< Whether the insurance panel is active.
        int insurance_bets_[kMaxSeats]{}; ///< Insurance amount wagered at each seat

        // Seat information
        SeatType seat_type_[kMaxSeats]{}; ///< Player type assigned to each seat

        // Animation control
        double explosion_start_[kMaxSeats]{}; ///< Explosion start times in milliseconds
        bool explosion_active_[kMaxSeats]{};  ///< Active explosion effects per seat
        bool fireworks_active_[kMaxSeats]{};  ///< Active firework effects per seat
        double fireworks_start_[kMaxSeats]{}; ///< Firework start times in milliseconds
    };
}

#endif