# How it works

[Back to the README](../README.md)

The code has two halves. The **game** (`Stronghold.h`) knows the rules and nothing about windows. The **interface** (`Gui.h`) draws the game and turns clicks into calls to it.

```mermaid
flowchart LR
    Person([Person]) -->|clicks| Screens[Screens and panels]
    Screens -->|move, attack, gather| Game
    Computer[ComputerPlayer] -->|move, attack, gather| Game
    Game -->|changes| Classes[Army, Bank, Map, Market and others]
    Game -->|cout| Chronicle
    Chronicle -->|news and messages| Screens
```

The buttons and the computer players call the same public functions of `Game` and its parts, so everyone plays by the same rules.

## The game classes

```mermaid
classDiagram
    Game *-- "2 to 4" Player
    Game *-- Map
    Game *-- Diplomacy
    Game *-- Market
    Game *-- Communication
    Game *-- Conflict
    Game *-- Event
    Player *-- Society
    Player *-- Population
    Player *-- Army
    Player *-- Leadership
    Player *-- Bank
    Player *-- Resources
    Player *-- Economy
    Player *-- Castle
    Diplomacy *-- Treaty
    Market *-- TradeOffer
    Communication *-- Message
    ComputerPlayer --> Game
```

| Class | Job |
|---|---|
| `Game` | Holds everything. Decides what a player may do, ends turns, finds the winner, saves and loads |
| `Map` | Who owns each tile, where the castles are, what each tile gives |
| `Population`, `Society` | Births, sickness, rebels, and how many peasants, merchants and nobles there are |
| `Army`, `Castle`, `Conflict` | Soldiers, training and morale, defence, and battles |
| `Leadership`, `Economy`, `Bank` | Approval and policy, taxes, treasury and loans |
| `Resources`, `Market` | Goods in the stores, and trade offers |
| `Diplomacy`, `Communication` | Treaties and letters |
| `Event` | Random good and bad luck |
| `ComputerPlayer` | Decides what a computer ruler does in its turn |

## What happens when a turn ends

```mermaid
flowchart TD
    A[End turn] --> B[Work out the forecast]
    B --> C[Add goods from land, take food and wood]
    C --> D[Taxes in, wages and interest out]
    D --> E[The army eats, approval and population change]
    E --> F{Half of the people are rebels?}
    F -->|yes| G[The kingdom falls]
    F -->|no| H{Has someone won?}
    G --> H
    H -->|yes| I[Victory screen]
    H -->|no| J[Next ruler, maybe a random event]
    J --> K{Computer?}
    K -->|yes| L[ComputerPlayer plays its turn]
    L --> A
    K -->|no| M[Show the news and wait]
```

`Game::forecast()` works out what the end of the turn will bring. The screens show that forecast, and `Game::finishTurn()` applies the same one. That is why the numbers in the top bar are always right.

## The interface

```mermaid
classDiagram
    class Screen {
        <<abstract>>
        +draw(app, ui)*
        +onClose()
    }
    class Panel {
        <<abstract>>
        +getLabel()*
        +getIcon()*
        +getBadge(game, self)
        +startTurn(game, self)
        +draw(ui, game, self, area)*
    }
    Screen <|-- TitleScreen
    Screen <|-- SetupScreen
    Screen <|-- GameScreen
    Screen <|-- VictoryScreen
    Panel <|-- CrownPanel
    Panel <|-- PeoplePanel
    Panel <|-- ArmyPanel
    Panel <|-- StoresPanel
    Panel <|-- BankPanel
    Panel <|-- LettersPanel
    Panel <|-- PactsPanel
    Panel <|-- TradePanel
    App *-- Screen
    GameScreen *-- "8" Panel
    GameScreen *-- MapView
```

- `App` runs the main loop. It keeps one `Screen*` and calls its `draw()` about 60 times per second.
- `Ui` has the controls: buttons, sliders, text fields and text. Everything is placed on a 1280 x 720 page that is scaled to fit the window.
- `MapView` draws the island and finds the tile under the mouse.
- `Art.cpp` draws the castles, shields and icons from simple shapes. There are no image files in the game.
- `Chronicle` replaces the buffer behind `cout`. The game classes still print what happened, and the window shows it. A line that starts with `* ` is news for everyone. Other lines are only for the player who acted.

## OOP concepts in the code

| Concept | Where to look |
|---|---|
| Encapsulation | `Army`, `Bank` and the others keep their data private. `Army::reduceSoldiers()` never lets trained soldiers outnumber the army. |
| Abstraction | `Panel` and `Screen` have pure virtual functions. `GameScreen` uses a panel without knowing which one it is. |
| Inheritance | Eight panels derive from `Panel`, four screens from `Screen`, and `Chronicle` from `streambuf` |
| Polymorphism | `panels[open]->draw(...)` in `GameScreen::drawSide()` runs a different function for each tab |
| Composition | `Game` creates and deletes the map, the market and the players' parts |
| Association | `ComputerPlayer` holds a reference to a `Game` that it doesn't own |
| Overloading | `readValue()` reads a string, int, float or bool |
| Templates | `readField<T>()` uses the right `readValue()` for each type |
| Dynamic memory | `new` and `delete` in `Game` and `GameScreen`. No STL containers are used. |
| Virtual destructors | `Panel` and `Screen`, so deleting through a base pointer is safe |
| File handling | Each class with data to keep has `saveToFile()` and `loadFromFile()` |

## The computer players

In its turn a `ComputerPlayer` answers treaties and trade offers, sets food, shelter and taxes, gathers goods, feeds and trains its army, looks for a weaker neighbour to attack, moves, and sometimes proposes a treaty or a trade.

| | Easy | Normal | Hard |
|---|---|---|---|
| Starting soldiers, compared with a person | 20 fewer | the same | 20 more |
| Recruits per turn, at most | 8 | 14 | 20 |
| Training | every other round | once per turn | twice per turn |
| Attacks when its lead is at least (early in the game) | 60% | 25% | 14% |

Easy computers also gather only half as much and sometimes stay where they are. All of them get bolder towards the end of the game.

## The save file

`save_game.txt` is plain text, with one `Label: value` per line:

```
# Stronghold Save
Version: 2
NumPlayers: 4
CurrentTurn: 33
MaxRounds: 20
```

Each class writes and reads its own section, in the same order. If a label is missing, the game says that the save is damaged instead of loading half of it.
