# 🏰 Stronghold: Multiplayer Medieval Kingdom Simulator

Rule a medieval kingdom on a small island. Claim land, feed your people, train an army, trade, sign treaties and break them. Play against friends on one computer, or alone against the computer.

Written in C++ with object-oriented design. The graphics are drawn with [raylib](https://www.raylib.com).

![One turn of the game](docs/images/gameplay.gif)

| | |
|---|---|
| **[How to play](docs/HOW_TO_PLAY.md)** | Rules, every tab explained, and tips |
| **[How it works](docs/HOW_IT_WORKS.md)** | Classes, diagrams and OOP concepts in the code |

## Features

- **2 to 4 rulers**, each a person or the computer (Easy, Normal or Hard)
- **Three ways to win**: most of the land, last ruler standing, or best score
- **An island of 25 tiles** that give food, wood, stone, iron or gold
- **A kingdom to run**: people, taxes, loans, policy, approval and rebels
- **War**: soldiers, training, morale and castles with four levels
- **Diplomacy**: letters, alliances, non-aggression pacts, trade treaties and betrayal
- **A market**, with customs to pay or smuggling to risk
- **Random events**, saving and loading, and a rules page inside the game

## Screenshots

| Title | New game |
|---|---|
| ![Title screen](docs/images/title.png) | ![Choosing the rulers](docs/images/setup.png) |
| **The island** | **News between turns** |
| ![The map and the Crown tab](docs/images/map.png) | ![News between turns](docs/images/news.png) |
| **After a battle** | **Victory** |
| ![Battle report](docs/images/battle.png) | ![Victory screen](docs/images/victory.png) |

## How to run

You need Windows and Visual Studio 2022 with the **Desktop development with C++** workload. raylib is included, so there is nothing else to install.

1. Clone this repository, or choose **Code > Download ZIP** and extract it.
2. Open `Stronghold.sln`.
3. Choose **Debug** and **x64** in the toolbar.
4. Press **F5**.

If Visual Studio says that build tools v143 are missing, right-click the project, choose **Retarget Projects** and try again.

To share the game, send the whole output folder (for example `x64/Release`). The `.exe` needs `raylib.dll` and the `assets` folder next to it.

## Project structure

| Files | What they do |
|---|---|
| `Stronghold.h` | All game classes |
| `Army.cpp`, `Bank.cpp`, `Castle.cpp`, `Map.cpp` ... | One file per class |
| `Game.cpp` | The rules of a turn, winning, saving and loading |
| `Computer.cpp` | The computer players |
| `Gui.h` | All interface classes |
| `Ui.cpp`, `Art.cpp`, `MapView.cpp` | Controls, artwork and the island |
| `Panels.cpp`, `Screens.cpp` | The eight tabs and the four screens |
| `lib/raylib`, `assets` | Graphics library and fonts |

## About

Stronghold began as a console game: the final project of the Object Oriented Programming Lab (Spring 2025) at FAST NUCES Faisalabad. The graphical interface, the computer players and the current rules were added later. The console version is in [its own repository](https://github.com/Wabil-Rehman/24F-3117_23L-6763_OOP-PROJECT).

## Third-party parts

- [raylib 5.5](https://github.com/raysan5/raylib), zlib licence
- [Grenze Gotisch](https://fonts.google.com/specimen/Grenze+Gotisch) and [Alegreya Sans](https://fonts.google.com/specimen/Alegreya+Sans) fonts, SIL Open Font License. The digits in Alegreya Sans were switched to its lining style.
