#ifndef STRONGHOLD_H
#define STRONGHOLD_H

#include <iostream>
#include <string>
#include <fstream>
#include <cstdlib>
#include <algorithm>

using namespace std;

// Lines printed with cout are shown in the game's chronicle. A line that starts
// with "* " is news for everyone. Other lines are only for the player who acted.

// ============================== Forward Declarations ==============================
class Society;
class Population;
class Army;
class Leadership;
class Bank;
class Resources;
class Economy;
class Castle;
class Event;
class Communication;
class Diplomacy;
class Market;
class Conflict;
class Map;
class Game;

// ============================== Save File Helpers ==============================
// Each saved line looks like "Label: value". These read the value part.
inline void readValue(const string& line, string& out) {
    size_t colon = line.find(": ");
    out = (colon == string::npos) ? "" : line.substr(colon + 2);
}
inline void readValue(const string& line, int& out) { string v; readValue(line, v); out = atoi(v.c_str()); }
inline void readValue(const string& line, float& out) { string v; readValue(line, v); out = (float)atof(v.c_str()); }
inline void readValue(const string& line, bool& out) { string v; readValue(line, v); out = atoi(v.c_str()) != 0; }

// Reads on until the line with this label and stores its value. If the label is
// missing the file ends, and the stream reports a failure.
template <typename T>
void readField(ifstream& in, const string& label, T& out) {
    string line;
    while (getline(in, line)) {
        if (line.find(label + ":") == 0) {
            readValue(line, out);
            return;
        }
    }
}

// ============================== Goods Struct ==============================
struct Goods {
    int food, wood, stone, iron, gold;
    Goods(int f = 0, int w = 0, int s = 0, int i = 0, int g = 0) : food(f), wood(w), stone(s), iron(i), gold(g) {}
};

// ============================== Player Struct ==============================
struct Player {
    int id;
    string name;
    bool computer;  // played by the computer
    bool alive;     // false once the kingdom has fallen
    // What has been done this turn
    bool moved;
    bool attacked;
    bool crowned;
    bool policyChanged;
    int gathered;
    bool atWar;     // fought since the end of the last turn
    bool defended;  // was attacked since the last turn, and can't be attacked again before the next
    int fellInRound; // 0 while the kingdom stands
    Society* society;
    Population* population;
    Army* army;
    Leadership* leadership;
    Bank* bank;
    Resources* resources;
    Economy* economy;
    Castle* castle;
    Player();
    void startTurn();
    ~Player();
};

// ============================== Message Struct ==============================
struct Message {
    int senderId;
    int recipientId;
    string content;
    bool active;
    Message();
};

// ============================== Treaty Struct ==============================
struct Treaty {
    int player1Id;  // the player who proposed it
    int player2Id;
    string type;    // "Alliance", "Non-Aggression", "Trade"
    int duration;   // Rounds remaining
    bool accepted;  // false while player 2 has not answered
    bool active;
    Treaty();
};

// ============================== TradeOffer Struct ==============================
struct TradeOffer {
    int senderId;
    int recipientId;
    int offerFood, offerWood, offerStone, offerIron;
    int requestFood, requestWood, requestStone, requestIron;
    bool smuggling; // True for black-market trade
    bool active;
    TradeOffer();
};

// ============================== Forecast Struct ==============================
// What the end of the turn will bring. Game::forecast() works it out, the screens
// show it, and Game::finishTurn() applies it, so the numbers always agree.
struct Forecast {
    Goods land;                 // from the player's tiles
    int peopleFood, shelterWood;
    int foodLevel, shelterLevel; // what the stores can really provide
    int taxes, tradeGold, policyGold, wages, interest;
    int births, deaths, newSick, newRebels;
    int armyFood, morale, approval;
    int foodChange() const { return land.food - peopleFood; }
    int woodChange() const { return land.wood - shelterWood; }
    int goldChange() const { return taxes + tradeGold + policyGold + land.gold - wages - interest; }
};

// ============================== Society Class ==============================
class Society {
private:
    int peasants;   // each can gather one unit of goods per turn
    int merchants;  // each earns one gold per turn from every trade treaty
    int nobles;
public:
    Society();
    void update(int population); // the classes follow the size of the population
    void saveToFile(ofstream& outFile);
    void loadFromFile(ifstream& inFile);
    int getPeasants() { return peasants; }
    int getMerchants() { return merchants; }
    int getNobles() { return nobles; }
    ~Society();
};

// ============================== Population Class ==============================
class Population {
private:
    int total;
    int sick;
    int rebels;
    int foodLevel;    // 0-100, chosen by the player
    int shelterLevel; // 0-100, chosen by the player
public:
    Population();
    int sicknessChange(int food, int shelter);
    int birthsWith(int food, int shelter);
    int deathsWith(int food, int shelter, bool war);
    int rebelChange(int approval);
    void updatePopulation(int food, int shelter, bool war, int approval);
    void saveToFile(ofstream& outFile);
    void loadFromFile(ifstream& inFile);
    int getTotal() { return total; }
    void setTotal(int newTotal) { total = max(0, newTotal); }
    int getSick() { return sick; }
    int getRebels() { return rebels; }
    void addRebels(int amount) { rebels = max(0, min(total, rebels + amount)); }
    int getFoodLevel() { return foodLevel; }
    int getShelterLevel() { return shelterLevel; }
    void setLevels(int food, int shelter);
    bool isRevolting() { return total <= 0 || rebels * 2 >= total; }
    ~Population();
};

// ============================== Army Class ==============================
class Army {
private:
    int soldiers;
    int trained;
    int morale;
    int food;
public:
    static const int TRAIN_FOOD = 50;
    static const int TRAIN_IRON = 20;
    Army();
    void recruit(int people, Population* pop);
    void train();
    void feed(int rations);           // food from the stores: fills the army's supplies and lifts morale
    int mealsNeeded() { return soldiers / 5; }
    int moraleChange() { return food >= mealsNeeded() ? 2 : -10; }
    void eat();                       // once per turn
    int strength() { return (soldiers + trained * 2) * morale / 100; }
    void saveToFile(ofstream& outFile);
    void loadFromFile(ifstream& inFile);
    int getSoldiers() { return soldiers; }
    int getTrained() { return trained; }
    int getMorale() { return morale; }
    int getFood() { return food; }
    void addSoldiers(int amount) { soldiers += amount; }
    void reduceSoldiers(int amount);
    void changeMorale(int amount) { morale = max(0, min(100, morale + amount)); }
    ~Army();
};

// ============================== Leadership Class ==============================
class Leadership {
private:
    string currentLeader;
    string policy; // "Peace", "War" or "Trade"
    int approval;
public:
    static const int CROWN_COST = 300;
    Leadership();
    void electNewLeader(string name);
    void changePolicy(string newPolicy);
    void saveToFile(ofstream& outFile);
    void loadFromFile(ifstream& inFile);
    string getLeader() { return currentLeader; }
    string getPolicy() { return policy; }
    int getApproval() { return approval; }
    void changeApproval(int amount) { approval = max(0, min(100, approval + amount)); }
    ~Leadership();
};

// ============================== Bank Class ==============================
class Bank {
private:
    float treasury;
    float loanDebt;
    float interestRate;
public:
    static const int MAX_DEBT = 5000;
    Bank();
    void takeLoan(float amount);
    void repayLoan(float amount);
    int interestDue() { return (int)(loanDebt * interestRate + 0.5f); }
    void saveToFile(ofstream& outFile);
    void loadFromFile(ifstream& inFile);
    float getTreasury() { return treasury; }
    float getLoanDebt() { return loanDebt; }
    float getInterestRate() { return interestRate; }
    void addTreasury(float amount) { treasury += amount; }
    void reduceTreasury(float amount) { treasury = max(0.0f, treasury - amount); }
    ~Bank();
};

// ============================== Resources Class ==============================
class Resources {
private:
    int food;
    int wood;
    int stone;
    int iron;
public:
    Resources();
    void gatherResources(int f, int w, int s, int i);
    void addResources(int f, int w, int s, int i);
    void consumeResources(int f, int w, int s, int i); // takes what there is, never below zero
    void saveToFile(ofstream& outFile);
    void loadFromFile(ifstream& inFile);
    int getFood() { return food; }
    int getWood() { return wood; }
    int getStone() { return stone; }
    int getIron() { return iron; }
    bool hasResources(int f, int w, int s, int i) { return food >= f && wood >= w && stone >= s && iron >= i; }
    ~Resources();
};

// ============================== Economy Class ==============================
class Economy {
private:
    float income;      // gold earned since the start
    float expenditure; // gold spent since the start
    float taxRate;
public:
    Economy();
    int taxesFrom(int population) { return (int)(population * 10 * taxRate + 0.5f); } // a person earns 10 gold per turn
    void addIncome(float amount) { income += amount; }
    void updateExpenditure(float amount) { expenditure += amount; }
    void setTaxRate(float rate) { taxRate = max(0.0f, min(0.4f, rate)); }
    void saveToFile(ofstream& outFile);
    void loadFromFile(ifstream& inFile);
    float getIncome() { return income; }
    float getExpenditure() { return expenditure; }
    float getTaxRate() { return taxRate; }
    ~Economy();
};

// ============================== Castle Class ==============================
class Castle {
private:
    int level;
public:
    static const int MAX_LEVEL = 4;
    Castle();
    int getLevel() { return level; }
    int defenceBonus() { return (level - 1) * 15; } // percent
    Goods upgradeCost() { return Goods(0, 150 * level, 100 * level, 0, 300 * level); }
    void upgrade();
    void saveToFile(ofstream& outFile);
    void loadFromFile(ifstream& inFile);
    ~Castle();
};

// ============================== Event Class ==============================
class Event {
public:
    Event();
    void randomEvent(Player* players, int numPlayers, Diplomacy* diplomacy, Market* market);
    ~Event();
};

// ============================== Communication Class ==============================
class Communication {
private:
    static const int MAX_MESSAGES = 10;
    Message messages[MAX_MESSAGES];
    int messageCount;
public:
    Communication();
    void sendMessage(int senderId, int recipientId, string content);
    void saveToFile(ofstream& outFile);
    void loadFromFile(ifstream& inFile);
    int getCount() { return messageCount; }
    const Message& getMessage(int i) { return messages[i]; }
    ~Communication();
};

// ============================== Diplomacy Class ==============================
class Diplomacy {
private:
    static const int MAX_TREATIES = 20;
    Treaty treaties[MAX_TREATIES];
    int treatyCount;
public:
    Diplomacy();
    void proposeTreaty(int player1Id, int player2Id, string type, int duration);
    void answerTreaty(int index, bool accept);
    bool breakTreaties(int player1Id, int player2Id); // false if there were none
    void removePlayer(int playerId);
    bool exists(int player1Id, int player2Id, string type);    // proposed or in force
    bool hasTreaty(int player1Id, int player2Id, string type); // in force
    bool atPeace(int player1Id, int player2Id);                // an alliance or a non-aggression pact
    int countTreaties(int playerId, string type);
    void updateTreaties();
    void saveToFile(ofstream& outFile);
    void loadFromFile(ifstream& inFile);
    int getCount() { return treatyCount; }
    const Treaty& getTreaty(int i) { return treaties[i]; }
    ~Diplomacy();
};

// ============================== Market Class ==============================
class Market {
private:
    static const int MAX_OFFERS = 10;
    TradeOffer offers[MAX_OFFERS];
    int offerCount;
public:
    Market();
    void proposeTrade(int senderId, int recipientId, int offerF, int offerW, int offerS, int offerI,
        int requestF, int requestW, int requestS, int requestI, bool smuggling);
    void acceptTrade(int offerIndex, Player* players, Diplomacy* diplomacy);
    void declineTrade(int offerIndex);
    bool cancelOffers(int playerId); // false if there were none
    void saveToFile(ofstream& outFile);
    void loadFromFile(ifstream& inFile);
    int getCount() { return offerCount; }
    const TradeOffer& getOffer(int i) { return offers[i]; }
    ~Market();
};

// ============================== Map Class ==============================
enum Terrain { FIELDS, PINES, OAKS, MOUNTAINS, LAKE, VILLAGE, MEADOW };

class Map {
public:
    static const int MAP_SIZE = 5; // 5x5 grid
private:
    int grid[MAP_SIZE][MAP_SIZE]; // Owner's player ID or -1 for neutral
    struct Position {
        int x, y;
    };
    Position playerPositions[4]; // Max 4 players, -1 when fallen
public:
    Map();
    void initialize(int numPlayers);
    bool canMove(int playerId, int newX, int newY);
    void movePlayer(int playerId, int newX, int newY);
    bool captureLand(int winnerId, int loserId);   // one tile of the loser's land
    void removePlayer(int playerId, int newOwner);
    bool areAdjacent(int player1Id, int player2Id);
    int playerAt(int x, int y);                    // -1 for none
    int countLand(int playerId);
    Goods landYield(int playerId);
    static Terrain getTerrain(int x, int y);
    static Goods yieldOf(Terrain t);
    static string nameOf(Terrain t);
    void saveToFile(ofstream& outFile);
    void loadFromFile(ifstream& inFile);
    int getOwner(int x, int y) { return grid[x][y]; }
    int getPlayerX(int playerId) { return playerPositions[playerId].x; }
    int getPlayerY(int playerId) { return playerPositions[playerId].y; }
    ~Map();
};

// ============================== Conflict Class ==============================
struct Battle {
    enum Result { ATTACKER_WON, DEFENDER_WON, DRAW };
    int attackerId, defenderId;
    Result result;
    int attackerBefore, attackerAfter; // soldiers
    int defenderBefore, defenderAfter;
    bool betrayal;
    bool tookLand;
    bool conquered; // the defender's kingdom has fallen
    Battle();
};

class Conflict {
private:
    Battle last;
    void resolveBattle(int attackerId, int defenderId, Player* players, int numPlayers, Diplomacy* diplomacy, Map* map);
public:
    static const int LAST_STAND = 40; // a defender who loses with fewer soldiers than this is conquered
    Conflict();
    int attackStrength(Player& attacker);
    int defenceStrength(int defenderId, int attackerId, Player* players, int numPlayers, Diplomacy* diplomacy, Map* map);
    void declareWar(int attackerId, int defenderId, Player* players, int numPlayers, Diplomacy* diplomacy, Map* map);
    const Battle& getLast() { return last; }
    ~Conflict();
};

// ============================== Game Class ==============================
// Holds the whole game state and its rules. The panels and the computer players
// both act through this class, so everyone plays by the same rules.
class Game {
public:
    static const int MAX_PLAYERS = 4;
    static const int LAND_TO_WIN = 15;
    static const int RECRUIT_COST = 5;
    static const int TRUCE_ROUNDS = 3; // no attacks before the round after this
private:
    Player players[MAX_PLAYERS];
    int numPlayers;
    Communication* communication;
    Diplomacy* diplomacy;
    Market* market;
    Conflict* conflict;
    Map* map;
    Event* event;
    int currentTurn;
    int maxRounds;
    int difficulty;   // of the computer players: 0 easy, 1 normal, 2 hard
    int winner;       // -1 while the game goes on
    string winReason;
    void createPlayer(int id, const string& name, bool computer);
    void finishTurn(int id);
    void eliminate(int id, int conqueror);
    void checkWinner();
public:
    Game();
    void newGame(const string names[], const bool computer[], int count, int rounds, int level);
    void endTurn();
    void saveGame();
    bool loadGame();
    static bool hasSave();
    static void clearSave();

    // What a player can do in a turn
    bool canMove(int id, int x, int y);
    void move(int id, int x, int y);
    bool canAttack(int id, int defender);
    void attack(int id, int defender);
    int workersLeft(int id);
    void gather(int id, int f, int w, int s, int i);
    int maxRecruits(int id);
    void recruit(int id, int people);
    bool canTrain(int id);
    void train(int id);
    void feedArmy(int id, int rations);
    bool canUpgrade(int id);
    void upgradeCastle(int id);
    bool canCrown(int id);
    void crown(int id, const string& name);
    void changePolicy(int id, const string& policy);
    int maxLoan(int id);
    void feast(int id, int gold); // spends gold on the people's approval
    Forecast forecast(int id);
    int score(int id);

    Player* getPlayers() { return players; }
    Player& getPlayer(int id) { return players[id]; }
    int getNumPlayers() { return numPlayers; }
    int getTurn() { return currentTurn; }
    int getRound() { return (currentTurn - 1) / numPlayers + 1; }
    int getMaxRounds() { return maxRounds; }
    int getDifficulty() { return difficulty; }
    bool isTruce() { return getRound() <= TRUCE_ROUNDS; }
    int getCurrentPlayer() { return (currentTurn - 1) % numPlayers; }
    int getWinner() { return winner; }
    string getWinReason() { return winReason; }
    Communication* getCommunication() { return communication; }
    Diplomacy* getDiplomacy() { return diplomacy; }
    Market* getMarket() { return market; }
    Conflict* getConflict() { return conflict; }
    Map* getMap() { return map; }
    ~Game();
};

// ============================== ComputerPlayer Class ==============================
// Plays one turn for a kingdom. It only uses the public functions of Game,
// the same ones the buttons use.
class ComputerPlayer {
private:
    Game& game;
    int self;
    int boldness(); // how big a lead it wants before it attacks, in percent
    void answerLetters();
    void runKingdom();
    void runArmy();
    void fight();
    void move();
    void negotiate();
    int weakestRival();
public:
    ComputerPlayer(Game& g, int id);
    void takeTurn();
};
#endif
