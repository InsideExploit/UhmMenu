# UhmMenu

Experimental menu for the GTA VI Xbox build (1.0.2.1) on PC

Works with any compatibility layer that runs the Xbox build, larp included. The menu looks for the mapped game image itself, so it does not depend on one specific port

## How to use

1. Download UhmMenu from [GitHub Releases](https://github.com/InsideExploit/UhmMenu/releases)
2. Download an injector, such as [System Informer](https://systeminformer.sourceforge.io/) or [Extreme Injector](https://www.unknowncheats.me/forum/general-programming-and-reversing/213037-extreme-injector-v3-7-a.html)
3. Start the game through your compatibility layer and wait until you are in game
4. Use your injector to inject uhm-menu.dll into the process running the game (larp.exe for larp)

## How to open the menu?

Press `F4` on the keyboard, or hold `RB` and press `A` on the controller

| Action | Keyboard | Controller |
|---|---|---|
| Navigate | Arrow keys or numpad 8 / 2 / 4 / 6 | D-pad |
| Select | Enter or numpad 5 | A |
| Back | Backspace or numpad 0 | B |
| Unload | End | |

## Building

Open `uhm-menu.sln` in Visual Studio 2026 and build the Production or Development configuration for x64. The DLL ends up in `bin/`

## Common issues

### The console says the title image was not found

The menu only works with the Xbox 1.0.2.1 build. Make sure the game is fully loaded before injecting, and that the layer has mapped the game image into the process you injected into

### The menu draws but shows no text

The engine's texture budget was full when the glyph atlas was uploaded. The menu raises the budget and retries on its own, so wait a couple of seconds and reopen it