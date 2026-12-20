#include <cstdio>
#include <time.h>
#include "esat/window.h"
#include "esat/draw.h"
#include "esat/input.h"
#include "esat/sprite.h"

#include "esatView.hpp"
#include "../game/blackjack_model.hpp"

#include "../game/default_controller.hpp"
using namespace blackjack;
namespace
{
    class GameWindow
    {
    public:
        GameWindow()
        {
            esat::WindowInit(1672, 941);
            esat::WindowSetMouseVisibility(true);
        }
        ~GameWindow() { esat::WindowDestroy(); }
        GameWindow(const GameWindow &) = delete;
        GameWindow &operator=(const GameWindow &) = delete;
    };
}

namespace esat
{
    int main(int, char **)
    {
        // Destroy the controller and its sprites before the window.
        GameWindow window;
        Controller controller;
        while (esat::WindowIsOpened() && !esat::IsSpecialKeyDown(esat::kSpecialKey_Escape))
        {
            esat::DrawBegin();
            esat::DrawClear(0, 0, 0);
            controller.update();
            esat::DrawEnd();
            esat::WindowFrame();
        }
        return 0;
    }
}
