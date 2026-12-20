# Blackjack

## Build and play

Run the following commands from the Blackjack directory.

- Visual Studio 2026: run **generate_vs.bat** and open **build/Blackjack.slnx**.
- Visual Studio 2022: run **generate_vs.bat vs2022** and open **build/Blackjack.sln**.

Choose Debug or Release (x64) and press F5 with **blackjack_esat** selected.
The **player** project builds **calita_bot.lib** from source for the selected configuration.
The external DumbBot and SmartBot libraries are selected by toolset.

## Controls

The game is controlled using the left mouse button. Here is the process once you pass through setting the number of bots and human players. To play: 
→ Select a chip and click on a human player's seat to place a bet. You will see a white rectangle blinking.
→ Once you place your bets, press the button below "Deal".
→ During your turn, choose between "Hit", "Stand", "Double" or "Split".
→ If insurance is offered, select Yes or No
→ Press Esc to exit the game.