#include "Gui.h"
#include <cstdio>

// ============================== Chronicle ==============================

Chronicle::Chronicle() : count(0), total(0), game(nullptr), muted(false) {}

// cout sends its text here one character at a time
int Chronicle::overflow(int ch) {
    if (ch == '\n') addLine();
    else if (ch != EOF) line += (char)ch;
    return ch == EOF ? 0 : ch;
}

void Chronicle::follow(Game* g) {
    count = 0;
    line = "";
    game = g;
}

void Chronicle::addLine() {
    string s = line;
    line = "";
    if (s.empty() || muted || game == nullptr) return;
    bool everyone = s.find("* ") == 0;
    if (everyone) s = s.substr(2);
    // "Player 1" becomes that player's name
    size_t at = 0;
    while ((at = s.find("Player ", at)) != string::npos) {
        int id = at + 7 < s.length() ? s[at + 7] - '0' : -1;
        if (id >= 0 && id < game->getNumPlayers()) {
            const string& name = game->getPlayer(id).name;
            s.replace(at, 8, name);
            at += name.length();
        }
        else at += 7;
    }
    if (count == MAX_ENTRIES) {
        for (int i = 1; i < MAX_ENTRIES; i++) entries[i - 1] = entries[i];
        count--;
    }
    entries[count].text = s;
    entries[count].round = game->getRound();
    entries[count].playerId = game->getCurrentPlayer();
    entries[count].everyone = everyone;
    count++;
    total++;
}

// ============================== Help ==============================

// The rules on one page. Returns true when the player closes it.
static bool drawHelp(Ui& ui) {
    Rectangle d = { 170, 40, 940, 640 };
    DrawRectangleRec(Rectangle{ -2000, -2000, 6000, 6000 }, Fade(INK, 0.72f));
    ui.box(d, PANEL, 10);
    ui.frame(d, EDGE, 10);
    ui.text("How to play", d.x + 36, d.y + 24, 42, TEXT, Ui::TITLE);
    const string win = to_string(Game::LAND_TO_WIN), war = to_string(Game::TRUCE_ROUNDS + 1), last = to_string(Conflict::LAST_STAND);
    const string topics[6][2] = {
        { "Winning", "Own " + win + " of the 25 tiles, be the last ruler standing, or have the best score when the rounds run out." },
        { "Each turn", "Move your castle one tile. You keep the land you leave and claim the land you enter. Every tile you own gives goods each turn. Then send your peasants to gather more." },
        { "Your people", "They eat food and burn wood. Keep both above 50%, or they fall sick. Hunger and high taxes lower approval. Low approval makes rebels, and a kingdom falls when half of its people rebel." },
        { "War", "Attacks begin in round " + war + ". Stand next to a rival, then click their red name. Soldiers, training and morale make you strong. Castle levels and nearby allies help the defender. Nobody can be attacked twice in one round. A beaten defender left with fewer than " + last + " soldiers is conquered." },
        { "Treaties", "The other ruler has to accept. Allies and non-aggression partners can't seize each other's land. Attacking them is betrayal: it costs 20 approval and 15 morale." },
        { "Trade", "Offer goods to other rulers. Customs keep 10%, unless you have a trade treaty or smuggle. Smugglers are caught 3 times in 10, and lose half of the goods." }
    };
    float column = (d.width - 72 - 40) / 2, y[2] = { d.y + 92, d.y + 92 };
    for (int i = 0; i < 6; i++) {
        int side = i / 3;
        float x = d.x + 36 + side * (column + 40);
        ui.text(topics[i][0], x, y[side], 21, OR_GOLD, Ui::BOLD);
        y[side] += 28;
        y[side] += ui.paragraph(topics[i][1], x, y[side], column, 20) + 20;
    }
    return ui.button(Rectangle{ d.x + d.width / 2 - 130, d.y + d.height - 70, 260, 46 }, "Got it", Ui::PRIMARY) || IsKeyPressed(KEY_ESCAPE);
}

// ============================== Title Screen ==============================

TitleScreen::TitleScreen() : view(820, 200, 168), canContinue(Game::hasSave()), showHelp(false) {
    demoMap.initialize(4);
}

void TitleScreen::draw(App& app, Ui& ui) {
    int row, col;
    bool helpWasOpen = showHelp;
    ui.setActive(!showHelp);
    view.draw(ui, Rectangle{ 0, 0, (float)Ui::W, (float)Ui::H }, demoMap, demoPlayers, 4, nullptr, -1, row, col);
    DrawRectangleGradientH(0, 0, 620, Ui::H, INK, Fade(INK, 0));
    ui.text("Stronghold", 72, 80, 104, TEXT, Ui::TITLE);
    ui.paragraph("Rule a medieval kingdom. Trade, bargain and betray your way across the island.", 76, 206, 380, 22, TEXT);
    float y = 304;
    if (canContinue) {
        if (ui.button(Rectangle{ 76, y, 300, 54 }, "Continue game", Ui::PRIMARY)) {
            Game* game = new Game();
            if (game->loadGame()) app.show(new GameScreen(game, app.getChronicle()));
            else {
                delete game;
                canContinue = false;
                problem = "The saved game is damaged and can't be opened. Start a new one.";
            }
        }
        y += 66;
    }
    if (ui.button(Rectangle{ 76, y, 300, 54 }, "New game", canContinue ? Ui::NORMAL : Ui::PRIMARY)) app.show(new SetupScreen());
    if (ui.button(Rectangle{ 76, y + 66, 300, 54 }, "How to play")) showHelp = true;
    if (ui.button(Rectangle{ 76, y + 132, 300, 54 }, "Quit")) app.quit();
    if (!problem.empty()) ui.paragraph(problem, 76, y + 204, 300, 18, OR_GOLD);
    if (helpWasOpen) {
        ui.setActive(true);
        if (drawHelp(ui)) showHelp = false;
    }
}

// ============================== Setup Screen ==============================

static const char* DEFAULT_NAMES[4] = { "Wabil", "Ahmad", "Bilal", "Usman" };

SetupScreen::SetupScreen() : countChoice(1), roundsChoice(1), difficulty(0), replacesSave(Game::hasSave()) {
    for (int i = 0; i < Game::MAX_PLAYERS; i++) kinds[i] = i == 0 ? 0 : 1;
}

void SetupScreen::draw(App& app, Ui& ui) {
    const string counts[3] = { "2 rulers", "3 rulers", "4 rulers" }, kindNames[2] = { "Person", "Computer" };
    const string lengths[3] = { "10 rounds", "20 rounds", "30 rounds" }, levels[3] = { "Easy", "Normal", "Hard" };
    const float x = 350, w = 580;
    ui.text("Who will rule?", x, 34, 56, TEXT, Ui::TITLE);
    ui.choice(Rectangle{ x, 112, w, 46 }, counts, 3, countChoice);
    int n = countChoice + 2, people = 0;
    for (int i = 0; i < n; i++) {
        float y = 178 + i * 60.0f;
        drawShield(x + 24, y + 25, 42, i);
        ui.field(Rectangle{ x + 62, y, 290, 48 }, names[i], 14, DEFAULT_NAMES[i]);
        ui.choice(Rectangle{ x + 364, y, w - 364, 48 }, kindNames, 2, kinds[i]);
        if (kinds[i] == 0) people++;
    }
    float half = (w - 20) / 2;
    ui.text("Length", x, 432, 18, TEXT, Ui::BOLD);
    ui.choice(Rectangle{ x, 458, half, 44 }, lengths, 3, roundsChoice);
    ui.text("Computer players", x + half + 20, 432, 18, TEXT, Ui::BOLD);
    ui.choice(Rectangle{ x + half + 20, 458, half, 44 }, levels, 3, difficulty);
    if (ui.button(Rectangle{ x, 536, 130, 54 }, "Back") || IsKeyPressed(KEY_ESCAPE)) {
        app.show(new TitleScreen());
        return;
    }
    if (ui.button(Rectangle{ x + 142, 536, w - 142, 54 }, "Begin the game", Ui::PRIMARY, people > 0) || (people > 0 && IsKeyPressed(KEY_ENTER))) {
        string finalNames[Game::MAX_PLAYERS];
        bool computer[Game::MAX_PLAYERS];
        for (int i = 0; i < n; i++) {
            bool blank = names[i].find_first_not_of(' ') == string::npos;
            finalNames[i] = blank ? DEFAULT_NAMES[i] : names[i];
            computer[i] = kinds[i] == 1;
        }
        Game* game = new Game();
        game->newGame(finalNames, computer, n, (roundsChoice + 1) * 10, difficulty);
        app.show(new GameScreen(game, app.getChronicle()));
    }
    string note = people == 0 ? "At least one ruler has to be a person."
        : people > 1 ? "Everyone plays on this computer and takes turns." : "You play alone against the computer.";
    if (replacesSave) note += " Saving will replace your last saved game.";
    ui.text(note, x, 606, 18, MUTED);
}

// ============================== Game Screen ==============================

static const Rectangle MAP_AREA = { 0, 64, 800, 496 };
static const Rectangle SIDE = { 800, 64, 480, 656 };

GameScreen::GameScreen(Game* g, Chronicle& c) : game(g), chronicle(c), view(400, 136, 146), open(0), waiting(true), alone(false),
dialog(NONE), enemy(-1), newsScroll(0), noticeTime(0), lastTotal(0) {
    army = new ArmyPanel();
    panels[0] = new CrownPanel();
    panels[1] = new PeoplePanel();
    panels[2] = army;
    panels[3] = new StoresPanel();
    panels[4] = new BankPanel();
    panels[5] = new LettersPanel();
    panels[6] = new PactsPanel();
    panels[7] = new TradePanel();
    int people = 0;
    for (int i = 0; i < game->getNumPlayers(); i++) {
        if (!game->getPlayer(i).computer) people++;
    }
    alone = people == 1;
    chronicle.follow(game);
    for (int i = 0; i < Game::MAX_PLAYERS; i++) newsMark[i] = chronicle.getTotal();
    cout << (game->getTurn() == 1 ? "* The rulers take their places on the island.\n" : "* The game goes on.\n");
    playComputers();
    resetPanels();
}

GameScreen::~GameScreen() {
    if (game != nullptr) chronicle.follow(nullptr); // it must not look at the game after this
    for (int i = 0; i < NUM_PANELS; i++) delete panels[i];
    delete game;
}

void GameScreen::onClose() { game->saveGame(); }

void GameScreen::say(const string& text) {
    notice = text;
    noticeTime = 5;
}

void GameScreen::resetPanels() {
    for (int i = 0; i < NUM_PANELS; i++) panels[i]->startTurn(*game, game->getCurrentPlayer());
}

void GameScreen::startTurn() {
    waiting = false;
    if (!alone) open = 0;
    noticeTime = 0;
    lastTotal = chronicle.getTotal();
    resetPanels();
}

// Lets the computers play until it is a person's turn or the game is won
void GameScreen::playComputers() {
    while (game->getWinner() < 0 && game->getPlayer(game->getCurrentPlayer()).computer) {
        ComputerPlayer(*game, game->getCurrentPlayer()).takeTurn();
        if (game->getWinner() < 0) game->endTurn();
    }
}

void GameScreen::endTurn() {
    newsMark[game->getCurrentPlayer()] = chronicle.getTotal();
    game->endTurn();
    playComputers();
    resetPanels();
    newsScroll = 0;
    waiting = true;
}

void GameScreen::tryAttack(int defender) {
    int self = game->getCurrentPlayer();
    string name = game->getPlayer(defender).name;
    enemy = defender;
    if (game->isTruce()) say("There is a truce until round " + to_string(Game::TRUCE_ROUNDS + 1) + ".");
    else if (game->getPlayer(self).attacked) say("You have already attacked this turn.");
    else if (!game->getMap()->areAdjacent(self, defender)) say(name + " is too far away. Move next to them first.");
    else if (game->getPlayer(defender).defended) say(name + " was attacked already. Wait until next round.");
    else if (game->getDiplomacy()->atPeace(self, defender)) dialog = CONFIRM_BETRAYAL;
    else attack(defender);
}

void GameScreen::attack(int defender) {
    game->attack(game->getCurrentPlayer(), defender);
    lastTotal = chronicle.getTotal();
    dialog = BATTLE_REPORT;
}

void GameScreen::drawTopBar(Ui& ui) {
    int self = game->getCurrentPlayer();
    Player& p = game->getPlayer(self);
    DrawRectangleRec(Rectangle{ 0, 0, (float)Ui::W, 64 }, INK);
    DrawRectangleRec(Rectangle{ 0, 60, (float)Ui::W, 4 }, playerColor(self));
    drawShield(36, 30, 38, self);
    ui.text(p.name, 66, 7, 30, TEXT, Ui::TITLE);
    ui.text("Round " + to_string(min(game->getRound(), game->getMaxRounds())) + " of " + to_string(game->getMaxRounds()), 68, 38, 16, MUTED);
    if (!waiting) {
        Resources* r = p.resources;
        Forecast f = game->forecast(self);
        const int n[5] = { r->getFood(), r->getWood(), r->getStone(), r->getIron(), (int)p.bank->getTreasury() };
        const int change[5] = { f.foodChange(), f.woodChange(), f.land.stone, f.land.iron, f.goldChange() };
        const char* names[5] = { "Food", "Wood", "Stone", "Iron", "Gold" };
        for (int i = 0; i < 5; i++) {
            float x = 400 + i * 146.0f;
            if (i < 4) drawIcon((Icon)(ICON_FOOD + i), x, 30, 32, TEXT);
            else drawIcon(ICON_COIN, x, 30, 30, OR_GOLD);
            ui.text(to_string(n[i]), x + 24, 7, 24, TEXT, Ui::BOLD);
            ui.text(names[i], x + 24, 33, 16, MUTED);
            if (change[i] != 0) { // what the end of the turn will bring
                ui.text((change[i] > 0 ? "+" : "") + to_string(change[i]), x + 30 + ui.textWidth(names[i], 16), 33, 16, change[i] > 0 ? GOOD : BAD, Ui::BOLD);
            }
        }
    }
    if (ui.button(Rectangle{ 1172, 12, 88, 38 }, "Menu")) dialog = MENU;
}

// Text on top of the map: what to do, who owns how much, and the tile under the mouse
void GameScreen::drawLand(Ui& ui, int row, int col) {
    int self = game->getCurrentPlayer();
    Map* map = game->getMap();
    if (!waiting) {
        ui.text(game->getPlayer(self).moved ? "You have moved this turn." : "Click a bright tile to move there and claim it.", 20, 76, 17);
        bool target = false;
        for (int i = 0; i < game->getNumPlayers(); i++) target = target || game->canAttack(self, i);
        if (game->isTruce()) ui.text("Truce: no attacks until round " + to_string(Game::TRUCE_ROUNDS + 1) + ".", 20, 98, 17);
        else if (target) ui.text("Click a red name to attack.", 20, 98, 17);
    }

    float y = 78;
    ui.textRight("Land (" + to_string(Game::LAND_TO_WIN) + " wins)", 780, y, 17, TEXT, Ui::BOLD);
    for (int i = 0; i < game->getNumPlayers(); i++) {
        y += 25;
        bool alive = game->getPlayer(i).alive;
        drawShield(766, y + 9, 18, i);
        ui.textRight(alive ? to_string(map->countLand(i)) : "fallen", 750, y, 18, alive ? TEXT : Fade(TEXT, 0.6f), Ui::BOLD);
    }

    if (row < 0) return;
    Terrain t = Map::getTerrain(row, col);
    Goods g = Map::yieldOf(t);
    string gives;
    const int n[5] = { g.food, g.wood, g.stone, g.iron, g.gold };
    const char* names[5] = { " food", " wood", " stone", " iron", " gold" };
    for (int i = 0; i < 5; i++) {
        if (n[i] > 0) gives += (gives.empty() ? "" : " and ") + to_string(n[i]) + names[i];
    }
    int owner = map->getOwner(row, col);
    string belongs = owner < 0 ? "Nobody owns it yet" : owner == self && !waiting ? "Your land" : "Owned by " + game->getPlayer(owner).name;
    Rectangle tip = { 16, 474, 236, 74 };
    ui.box(tip, Fade(INK, 0.88f));
    ui.text(Map::nameOf(t), tip.x + 12, tip.y + 6, 18, TEXT, Ui::BOLD);
    ui.text(gives + " a turn", tip.x + 12, tip.y + 28, 17, OR_GOLD);
    ui.text(belongs, tip.x + 12, tip.y + 49, 16, MUTED);
}

void GameScreen::drawChronicle(Ui& ui) {
    int self = game->getCurrentPlayer();
    Rectangle a = { 0, 560, 800, 160 };
    DrawRectangleRec(a, INK);
    ui.text("Chronicle", 24, 568, 24, TEXT, Ui::TITLE);
    float y = 692;
    for (int i = chronicle.getCount() - 1; i >= 0 && y > 594; i--) { // newest at the bottom
        const Chronicle::Entry& e = chronicle.get(i);
        if (!e.everyone && (waiting || e.playerId != self)) continue;
        ui.text("Round " + to_string(e.round), 24, y, 16, MUTED);
        DrawCircleV(Vector2{ 104, y + 10 }, 4.5f, playerColor(e.playerId));
        string s = e.text;
        while (ui.textWidth(s, 17) > 660) s.pop_back();
        ui.text(s, 120, y - 1, 17);
        y -= 23;
    }
}

void GameScreen::drawSide(Ui& ui) {
    int self = game->getCurrentPlayer();
    DrawRectangleRec(SIDE, PANEL);
    float w = SIDE.width / NUM_PANELS;
    for (int i = 0; i < NUM_PANELS; i++) {
        Rectangle tab = { SIDE.x + i * w, SIDE.y, w, 62 };
        bool current = i == open;
        if (ui.clicked(tab)) { open = i; ui.clearFocus(); }
        if (!current) DrawRectangleRec(tab, ui.hover(tab) ? RAISED : INK);
        Color c = current ? OR_GOLD : MUTED;
        drawIcon(panels[i]->getIcon(), tab.x + w / 2, tab.y + 23, 25, c);
        ui.textCenter(panels[i]->getLabel(), tab.x + w / 2, tab.y + 39, 15, current ? TEXT : MUTED, Ui::BOLD);
        int badge = panels[i]->getBadge(*game, self);
        if (badge > 0) {
            DrawCircleV(Vector2{ tab.x + w / 2 + 16, tab.y + 13 }, 9, GULES);
            ui.textCenter(to_string(badge), tab.x + w / 2 + 16, tab.y + 5, 15, TEXT, Ui::BOLD);
        }
    }
    panels[open]->draw(ui, *game, self, Rectangle{ SIDE.x + 20, SIDE.y + 76, 440, 470 }); // which draw() runs depends on the open tab
    int target = army->takeTarget();
    if (target >= 0) tryAttack(target);

    // Under the panel: the result of the last action, or what is left to do
    if (chronicle.getTotal() != lastTotal) {
        say(chronicle.get(chronicle.getCount() - 1).text);
        lastTotal = chronicle.getTotal();
    }
    noticeTime -= GetFrameTime();
    string s = notice;
    Color c = Fade(OR_GOLD, min(1.0f, max(0.0f, noticeTime)));
    if (noticeTime <= 0) {
        bool canMove = false;
        for (int r = 0; r < Map::MAP_SIZE; r++) {
            for (int k = 0; k < Map::MAP_SIZE; k++) canMove = canMove || game->canMove(self, r, k);
        }
        int idle = game->workersLeft(self);
        s = canMove ? "You can still move." : "";
        if (idle >= 10) s += (s.empty() ? "" : " ") + to_string(idle) + " peasants are idle.";
        c = MUTED;
    }
    while (ui.textWidth(s, 17, Ui::BOLD) > 436) s.pop_back();
    ui.text(s, SIDE.x + 20, 628, 17, c, Ui::BOLD);
    if (ui.button(Rectangle{ SIDE.x + 20, 656, 440, 48 }, "End turn", Ui::PRIMARY)) endTurn();
}

// Shown between turns, so nobody sees another player's kingdom
void GameScreen::drawHandover(Ui& ui) {
    int self = game->getCurrentPlayer();
    float cx = SIDE.x + SIDE.width / 2;
    DrawRectangleRec(SIDE, PANEL);
    drawShield(cx, 140, 92, self);
    ui.textCenter(game->getPlayer(self).name, cx, 196, 44, TEXT, Ui::TITLE);
    ui.textCenter(alone ? "Round " + to_string(game->getRound()) + " begins" : "It's your turn. Everyone else, look away.", cx, 250, 19, MUTED);

    const string words[3] = { "letter", "treaty to answer", "trade offer" }, many[3] = { "letters", "treaties to answer", "trade offers" };
    const int tab[3] = { 5, 6, 7 };
    float y = 284;
    for (int i = 0; i < 3; i++) {
        int n = panels[tab[i]]->getBadge(*game, self);
        if (n == 0) continue;
        drawIcon(panels[tab[i]]->getIcon(), SIDE.x + 52, y + 12, 22, OR_GOLD);
        ui.text(to_string(n) + " " + (n == 1 ? words[i] : many[i]), SIDE.x + 74, y, 18);
        y += 28;
    }

    y += 8;
    ui.text("News from the island", SIDE.x + 40, y, 18, TEXT, Ui::BOLD);
    Rectangle news = { SIDE.x + 40, y + 28, 400, 640 - y - 28 };
    float line = news.y - newsScroll, top = line;
    const string& name = game->getPlayer(self).name;
    ui.beginClip(news);
    for (int i = chronicle.firstSince(newsMark[self]); i < chronicle.getCount(); i++) {
        const Chronicle::Entry& e = chronicle.get(i);
        if (!e.everyone) continue;
        bool aboutMe = e.text.find(name) != string::npos;
        line += ui.paragraph(e.text, news.x, line, news.width, 17, aboutMe ? OR_GOLD : TEXT) + 4;
    }
    ui.endClip();
    if (line == top) ui.text("All is quiet.", news.x, news.y, 17, MUTED);
    ui.scrollBar(news, line - top, newsScroll);
    if (ui.button(Rectangle{ SIDE.x + 20, 656, 440, 48 }, "Begin turn", Ui::PRIMARY)) startTurn();
}

void GameScreen::drawBattle(Ui& ui, Rectangle d) {
    const Battle& b = game->getConflict()->getLast();
    float cx = d.x + d.width / 2, x = d.x + 30, w = d.width - 60;
    string title = b.conquered ? "Conquest!" : b.result == Battle::ATTACKER_WON ? "Victory!" : b.result == Battle::DEFENDER_WON ? "Defeat" : "Nobody wins";
    ui.textCenter(title, cx, d.y + 18, 42, b.result == Battle::DEFENDER_WON ? BAD : b.result == Battle::DRAW ? TEXT : OR_GOLD, Ui::TITLE);
    const int ids[2] = { b.attackerId, b.defenderId }, before[2] = { b.attackerBefore, b.defenderBefore }, after[2] = { b.attackerAfter, b.defenderAfter };
    for (int i = 0; i < 2; i++) {
        float px = cx + (i == 0 ? -115.0f : 115.0f);
        drawShield(px, d.y + 114, 62, ids[i]);
        ui.textCenter(game->getPlayer(ids[i]).name, px, d.y + 152, 18, TEXT, Ui::BOLD);
        ui.textCenter("Lost " + to_string(before[i] - after[i]) + " of " + to_string(before[i]) + " soldiers", px, d.y + 176, 17, MUTED);
    }
    drawIcon(ICON_SWORD, cx, d.y + 112, 46, TEXT);
    string result;
    if (b.conquered) result = "Their army is broken. All of their land is yours.";
    else if (b.result == Battle::ATTACKER_WON) result = b.tookLand ? "You take a tile of their land and part of their stores." : "You take part of their stores.";
    else if (b.result == Battle::DEFENDER_WON) result = "Your soldiers lost heart. Send food to lift their morale.";
    else result = "Both sides pull back. Train more soldiers before you try again.";
    if (b.betrayal) result += " Your people are shocked that you broke a treaty.";
    ui.paragraph(result, x, d.y + 212, w, 18);
    if (ui.button(Rectangle{ x, d.y + d.height - 66, w, 46 }, "Continue", Ui::PRIMARY) || IsKeyPressed(KEY_ESCAPE)) dialog = NONE;
}

void GameScreen::drawDialog(App& app, Ui& ui) {
    ui.setActive(true);
    if (dialog == HELP) {
        if (drawHelp(ui)) dialog = NONE;
        return;
    }
    DrawRectangleRec(Rectangle{ -2000, -2000, 6000, 6000 }, Fade(INK, 0.72f));
    float height = dialog == MENU ? 400.0f : dialog == BATTLE_REPORT ? 346.0f : 290.0f;
    Rectangle d = { 400, 360 - height / 2, 480, height };
    ui.box(d, PANEL, 10);
    ui.frame(d, EDGE, 10);
    float x = d.x + 30, w = d.width - 60, bottom = d.y + d.height;

    if (dialog == MENU) {
        ui.text("Menu", x, d.y + 22, 38, TEXT, Ui::TITLE);
        if (ui.button(Rectangle{ x, d.y + 82, w, 48 }, "Back to the game", Ui::PRIMARY) || IsKeyPressed(KEY_ESCAPE)) dialog = NONE;
        if (ui.button(Rectangle{ x, d.y + 142, w, 48 }, "How to play")) dialog = HELP;
        if (ui.button(Rectangle{ x, d.y + 202, w, 48 }, "Save game")) {
            game->saveGame();
            dialog = NONE;
        }
        if (ui.button(Rectangle{ x, d.y + 262, w, 48 }, "Save and go to title")) {
            game->saveGame();
            app.show(new TitleScreen());
        }
        if (ui.button(Rectangle{ x, d.y + 322, w, 48 }, "Save and quit")) app.quit(); // closing saves the game
    }
    else if (dialog == CONFIRM_BETRAYAL) {
        ui.text("Break your word?", x, d.y + 22, 38, TEXT, Ui::TITLE);
        ui.paragraph("You have a treaty with " + game->getPlayer(enemy).name + ". Attacking them ends it, and costs you 20 approval and 15 morale.", x, d.y + 84, w, 20);
        if (ui.button(Rectangle{ x, bottom - 74, w / 2 - 6, 48 }, "Keep the peace") || IsKeyPressed(KEY_ESCAPE)) dialog = NONE;
        else if (ui.button(Rectangle{ x + w / 2 + 6, bottom - 74, w / 2 - 6, 48 }, "Betray them", Ui::DANGER)) attack(enemy);
    }
    else if (dialog == BATTLE_REPORT) drawBattle(ui, d);
}

void GameScreen::draw(App& app, Ui& ui) {
    int self = game->getCurrentPlayer(), row, col;
    Dialog before = dialog; // a dialog opened in this frame starts to work in the next one
    ui.setActive(dialog == NONE);
    if (view.draw(ui, MAP_AREA, *game->getMap(), game->getPlayers(), game->getNumPlayers(), game, waiting ? -1 : self, row, col)) {
        int there = game->getMap()->playerAt(row, col);
        if (there >= 0) tryAttack(there);
        else game->move(self, row, col);
    }
    drawLand(ui, row, col);
    drawChronicle(ui);
    if (waiting) drawHandover(ui);
    else drawSide(ui);
    drawTopBar(ui);
    if (before != NONE) drawDialog(app, ui);
    else if (dialog == NONE && IsKeyPressed(KEY_ESCAPE)) dialog = MENU;

    if (game->getWinner() >= 0 && dialog == NONE) {
        chronicle.follow(nullptr);
        app.show(new VictoryScreen(game));
        game = nullptr; // it belongs to the next screen now
    }
}

// ============================== Victory Screen ==============================

VictoryScreen::VictoryScreen(Game* g) : game(g), view(360, 190, 130) {
    Game::clearSave(); // a finished game can't be continued
    int n = game->getNumPlayers();
    for (int i = 0; i < n; i++) order[i] = i;
    for (int i = 0; i < n; i++) { // winner first, then by score
        for (int j = i + 1; j < n; j++) {
            bool better = order[j] == game->getWinner() || (order[i] != game->getWinner() && game->score(order[j]) > game->score(order[i]));
            if (better) swap(order[i], order[j]);
        }
    }
}

VictoryScreen::~VictoryScreen() { delete game; }

void VictoryScreen::draw(App& app, Ui& ui) {
    int row, col, winner = game->getWinner();
    view.draw(ui, Rectangle{ 0, 0, 720, (float)Ui::H }, *game->getMap(), game->getPlayers(), game->getNumPlayers(), nullptr, -1, row, col);
    DrawRectangleRec(Rectangle{ 720, 0, 560, (float)Ui::H }, PANEL);
    DrawRectangleRec(Rectangle{ 720, 0, 6, (float)Ui::H }, playerColor(winner));
    const float x = 768, right = 1236, cx = (x + right) / 2;
    drawShield(cx, 112, 130, winner);
    drawIcon(ICON_CROWN, cx, 32, 44, OR_GOLD);
    ui.textCenter(game->getPlayer(winner).name + " wins", cx, 196, 52, TEXT, Ui::TITLE);
    ui.textCenter(game->getPlayer(winner).name + " " + game->getWinReason() + ".", cx, 260, 19, MUTED);

    const char* heads[4] = { "Land", "People", "Soldiers", "Score" };
    const float columns[4] = { 1010, 1084, 1166, right };
    for (int i = 0; i < 4; i++) ui.textRight(heads[i], columns[i], 310, 16, MUTED);
    for (int i = 0; i < game->getNumPlayers(); i++) {
        Player& p = game->getPlayer(order[i]);
        float y = 338 + i * 52.0f;
        ui.box(Rectangle{ x - 12, y, right - x + 24, 44 }, i == 0 ? RAISED : INK);
        drawShield(x + 12, y + 22, 26, p.id);
        ui.text(p.name, x + 36, y + 12, 18, TEXT, Ui::BOLD);
        if (!p.alive) {
            ui.textRight("Fell in round " + to_string(p.fellInRound), right, y + 12, 18, MUTED);
            continue;
        }
        const int values[4] = { game->getMap()->countLand(p.id), p.population->getTotal(), p.army->getSoldiers(), game->score(p.id) };
        for (int k = 0; k < 4; k++) ui.textRight(to_string(values[k]), columns[k], y + 12, 18, k == 3 ? OR_GOLD : TEXT, Ui::BOLD);
    }
    if (ui.button(Rectangle{ x - 12, 580, right - x + 24, 52 }, "Play again", Ui::PRIMARY)) app.show(new SetupScreen());
    else if (ui.button(Rectangle{ x - 12, 642, right - x + 24, 48 }, "Back to title")) app.show(new TitleScreen());
}

// ============================== App ==============================

App::App() : screen(nullptr), next(nullptr), running(true) {}

App::~App() { delete screen; }

void App::run() {
    streambuf* console = cout.rdbuf(&chronicle); // from here on, cout writes to the chronicle
    screen = new TitleScreen();
    while (running) {
        if (WindowShouldClose()) running = false;
        ui.beginFrame();
        screen->draw(*this, ui);
        ui.endFrame();
        if (next != nullptr) {
            chronicle.mute(true); // the destructors print messages that players don't need
            delete screen;
            chronicle.mute(false);
            screen = next;
            next = nullptr;
        }
    }
    screen->onClose();
    delete screen;
    screen = nullptr;
    ui.unload();
    cout.rdbuf(console);
}
