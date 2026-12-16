#ifndef GUI_H
#define GUI_H

#include "Stronghold.h"
#include "raylib.h"
#include <streambuf>

// ============================== Colours ==============================
const Color INK = { 18, 26, 44, 255 };        // window background
const Color PANEL = { 29, 41, 67, 255 };      // side panel
const Color RAISED = { 43, 59, 94, 255 };     // buttons and fields
const Color EDGE = { 70, 90, 134, 255 };      // thin lines
const Color TEXT = { 238, 234, 220, 255 };    // main text
const Color MUTED = { 172, 183, 208, 255 };   // labels
const Color OR_GOLD = { 232, 184, 76, 255 };  // main action
const Color GULES = { 205, 66, 50, 255 };     // danger
const Color GOOD = { 122, 208, 142, 255 };    // rising numbers
const Color BAD = { 244, 132, 112, 255 };     // falling numbers

Color playerColor(int playerId);

// ============================== Chronicle Class ==============================
// The game classes report what happened with cout. Chronicle is a stream buffer
// that collects those lines so the window can show them, with names for numbers.
class Chronicle : public streambuf {
public:
    struct Entry {
        string text;
        int round;
        int playerId;
        bool everyone; // the line started with "* ". Others are only for that player.
    };
private:
    static const int MAX_ENTRIES = 80;
    Entry entries[MAX_ENTRIES];
    int count;
    int total;      // lines ever added
    string line;
    Game* game;
    bool muted;
    void addLine();
protected:
    int overflow(int ch) override;
public:
    Chronicle();
    void follow(Game* g); // start a new chronicle for this game, or nullptr to stop
    void mute(bool on) { muted = on; }
    int getCount() const { return count; }
    int getTotal() const { return total; }
    const Entry& get(int i) const { return entries[i]; }
    int firstSince(int mark) const { return max(0, count - (total - mark)); } // index of the first line added after getTotal() was mark
};

// ============================== Ui Class ==============================
// Text, buttons, sliders and text fields. Everything is placed on a 1280 x 720
// page that is scaled to fit the window.
class Ui {
public:
    static const int W = 1280;
    static const int H = 720;
    enum Face { TITLE, BODY, BOLD };
    enum Style { PRIMARY, NORMAL, DANGER };
private:
    static const int MAX_FONTS = 40;
    struct SizedFont { Font font; int face; int pixels; };
    SizedFont fonts[MAX_FONTS];
    int fontCount;
    float scale, offsetX, offsetY;
    Vector2 mouse;
    bool active;          // false while a dialog covers the page
    bool clipping;
    Rectangle clip;
    const void* dragging; // slider being dragged
    const void* focus;    // text field being typed in
    bool focusSeen;
    const void* previousField;
    bool focusNext;
    bool tabUsed;
    bool wantHand, wantBeam;
    const Font& fontFor(Face face, float size);
    void freeFonts();
public:
    Ui();
    void beginFrame();
    void endFrame();
    void unload();
    void setActive(bool on) { active = on; }
    void clearFocus() { focus = nullptr; }
    Vector2 getMouse() const { return mouse; }
    bool hover(Rectangle r) const;
    bool clicked(Rectangle r);
    void beginClip(Rectangle r);
    void endClip();

    float textWidth(const string& s, float size, Face face = BODY);
    void text(const string& s, float x, float y, float size, Color c = TEXT, Face face = BODY);
    void textCenter(const string& s, float cx, float y, float size, Color c = TEXT, Face face = BODY);
    void textRight(const string& s, float right, float y, float size, Color c = TEXT, Face face = BODY);
    float paragraph(const string& s, float x, float y, float width, float size, Color c = TEXT, bool draw = true); // returns height

    void box(Rectangle r, Color c, float radius = 6);
    void frame(Rectangle r, Color c, float radius = 6, float thick = 1.5f);
    bool button(Rectangle r, const string& label, Style style = NORMAL, bool enabled = true);
    bool choice(Rectangle r, const string labels[], int n, int& selected); // row of options, one selected
    bool toggle(float x, float y, const string& label, bool& value);
    void slider(float x, float y, float w, const string& label, int& value, int lo, int hi, int step = 1, const string& unit = "");
    void field(Rectangle r, string& value, int maxLength, const string& hint, bool multiline = false);
    void meter(float x, float y, float w, const string& label, int value, int maximum, Color c);
    void playerPicker(float x, float y, Game& game, int self, int& selected);
    void scrollBar(Rectangle view, float contentHeight, float& scroll);
};

// ============================== Drawing Helpers (Art.cpp) ==============================
enum Icon { ICON_CROWN, ICON_PEOPLE, ICON_SWORD, ICON_STORES, ICON_COIN, ICON_LETTER, ICON_PACT, ICON_TRADE,
    ICON_FOOD, ICON_WOOD, ICON_STONE, ICON_IRON };

void drawTriangle(Vector2 a, Vector2 b, Vector2 c, Color color);
void drawQuad(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color color);
void drawIcon(Icon icon, float cx, float cy, float size, Color c);
void drawShield(float cx, float cy, float size, int playerId);
void drawCastle(float x, float y, float s, Color roof, float time, int level);

// ============================== MapView Class ==============================
class MapView {
private:
    float centerX, topY, tileW, tileH;
    Vector2 tileCenter(int row, int col) const;
    bool tileAt(Vector2 p, int& row, int& col) const;
    int castleAt(Vector2 p, Map& map, int numPlayers) const;
    void drawSea(Rectangle area, float time) const;
    void drawTile(int row, int col, int owner, float time) const;
    void drawScenery(int row, int col, float time) const;
public:
    MapView(float centerX, float topY, float tileW);
    // Returns true when a useful tile was clicked. Without a game (nullptr) it only shows the map.
    // row and col are the tile under the mouse, or -1.
    bool draw(Ui& ui, Rectangle area, Map& map, Player* players, int numPlayers, Game* game, int self, int& row, int& col);
};

// ============================== Panel Class (abstract) ==============================
// One page of the side panel. Each tab is a class derived from Panel.
class Panel {
public:
    virtual string getLabel() = 0;
    virtual Icon getIcon() = 0;
    virtual int getBadge(Game&, int) { return 0; }  // small number on the tab
    virtual void startTurn(Game&, int) {}           // called when a new player sits down
    virtual void draw(Ui& ui, Game& game, int self, Rectangle area) = 0;
    virtual ~Panel() {}
};

class CrownPanel : public Panel {
    string leader; int policy;
public:
    CrownPanel() : policy(0) {}
    string getLabel() override { return "Crown"; }
    Icon getIcon() override { return ICON_CROWN; }
    void startTurn(Game& game, int self) override;
    void draw(Ui& ui, Game& game, int self, Rectangle area) override;
};

class PeoplePanel : public Panel {
public:
    string getLabel() override { return "People"; }
    Icon getIcon() override { return ICON_PEOPLE; }
    void draw(Ui& ui, Game& game, int self, Rectangle area) override;
};

class ArmyPanel : public Panel {
    int recruits, rations, target; // target: player to attack, -1 for none
public:
    ArmyPanel() : recruits(10), rations(50), target(-1) {}
    string getLabel() override { return "Army"; }
    Icon getIcon() override { return ICON_SWORD; }
    void startTurn(Game& game, int self) override;
    void draw(Ui& ui, Game& game, int self, Rectangle area) override;
    int takeTarget() { int t = target; target = -1; return t; }
};

class StoresPanel : public Panel {
    int amount[4];
public:
    StoresPanel();
    string getLabel() override { return "Stores"; }
    Icon getIcon() override { return ICON_STORES; }
    void startTurn(Game& game, int self) override;
    void draw(Ui& ui, Game& game, int self, Rectangle area) override;
};

class BankPanel : public Panel {
    int loan, feast;
public:
    BankPanel() : loan(500), feast(200) {}
    string getLabel() override { return "Bank"; }
    Icon getIcon() override { return ICON_COIN; }
    void startTurn(Game& game, int self) override;
    void draw(Ui& ui, Game& game, int self, Rectangle area) override;
};

class LettersPanel : public Panel {
    string message; int recipient; float scroll; bool opened;
public:
    LettersPanel() : recipient(-1), scroll(0), opened(false) {}
    string getLabel() override { return "Letters"; }
    Icon getIcon() override { return ICON_LETTER; }
    int getBadge(Game& game, int self) override;
    void startTurn(Game& game, int self) override;
    void draw(Ui& ui, Game& game, int self, Rectangle area) override;
};

class PactsPanel : public Panel {
    int other, type, duration; float scroll;
public:
    PactsPanel() : other(-1), type(0), duration(5), scroll(0) {}
    string getLabel() override { return "Pacts"; }
    Icon getIcon() override { return ICON_PACT; }
    int getBadge(Game& game, int self) override;
    void startTurn(Game& game, int self) override;
    void draw(Ui& ui, Game& game, int self, Rectangle area) override;
};

class TradePanel : public Panel {
    int page, recipient, give[4], want[4]; bool smuggling; float scroll;
    void drawOffers(Ui& ui, Game& game, int self, Rectangle area);
    void drawNewOffer(Ui& ui, Game& game, int self, Rectangle area);
public:
    TradePanel();
    string getLabel() override { return "Trade"; }
    Icon getIcon() override { return ICON_TRADE; }
    int getBadge(Game& game, int self) override;
    void startTurn(Game& game, int self) override;
    void draw(Ui& ui, Game& game, int self, Rectangle area) override;
};

// ============================== Screen Class (abstract) ==============================
class App;

class Screen {
public:
    virtual void draw(App& app, Ui& ui) = 0;
    virtual void onClose() {} // the window is closing
    virtual ~Screen() {}
};

class TitleScreen : public Screen {
    MapView view;
    Map demoMap;
    Player demoPlayers[4];
    bool canContinue, showHelp;
    string problem;
public:
    TitleScreen();
    void draw(App& app, Ui& ui) override;
};

class SetupScreen : public Screen {
    string names[Game::MAX_PLAYERS];
    int kinds[Game::MAX_PLAYERS]; // 0 a person, 1 the computer
    int countChoice;  // 0, 1, 2 for 2, 3, 4 players
    int roundsChoice; // 0, 1, 2 for 10, 20, 30 rounds
    int difficulty;
    bool replacesSave;
public:
    SetupScreen();
    void draw(App& app, Ui& ui) override;
};

class GameScreen : public Screen {
    static const int NUM_PANELS = 8;
    enum Dialog { NONE, MENU, HELP, CONFIRM_BETRAYAL, BATTLE_REPORT };
    Game* game;
    Chronicle& chronicle;
    MapView view;
    ArmyPanel* army;
    Panel* panels[NUM_PANELS]; // each points to a different kind of Panel
    int open;
    bool waiting;              // the next player has not sat down yet
    bool alone;                // only one person plays, so nothing has to be hidden between turns
    Dialog dialog;
    int enemy;
    int newsMark[Game::MAX_PLAYERS]; // where each player's news begins in the chronicle
    float newsScroll;
    string notice;
    float noticeTime;
    int lastTotal;
    void say(const string& text);
    void resetPanels();
    void startTurn();
    void playComputers();
    void endTurn();
    void tryAttack(int defender);
    void attack(int defender);
    void drawTopBar(Ui& ui);
    void drawLand(Ui& ui, int row, int col);
    void drawChronicle(Ui& ui);
    void drawSide(Ui& ui);
    void drawHandover(Ui& ui);
    void drawBattle(Ui& ui, Rectangle d);
    void drawDialog(App& app, Ui& ui);
public:
    GameScreen(Game* game, Chronicle& chronicle); // takes ownership of game
    void draw(App& app, Ui& ui) override;
    void onClose() override;
    ~GameScreen();
};

// Shown when the game has been won
class VictoryScreen : public Screen {
    Game* game;
    MapView view;
    int order[Game::MAX_PLAYERS]; // player IDs, best score first
public:
    VictoryScreen(Game* game); // takes ownership of game
    void draw(App& app, Ui& ui) override;
    ~VictoryScreen();
};

// ============================== App Class ==============================
class App {
private:
    Ui ui;
    Chronicle chronicle;
    Screen* screen;
    Screen* next;
    bool running;
public:
    App();
    void run();
    void show(Screen* s) { next = s; } // switch screens after this frame
    void quit() { running = false; }
    Chronicle& getChronicle() { return chronicle; }
    ~App();
};
#endif
