#include "Stronghold.h"

using namespace std;

Player::Player() : id(-1), name(""), computer(false), alive(true), moved(false), attacked(false), crowned(false),
policyChanged(false), gathered(0), atWar(false), defended(false), fellInRound(0), society(nullptr), population(nullptr), army(nullptr),
leadership(nullptr), bank(nullptr), resources(nullptr), economy(nullptr), castle(nullptr) {
}

Player::~Player() {}

void Player::startTurn() {
    moved = attacked = crowned = policyChanged = defended = false;
    gathered = 0;
}

// ============================== Starting a game ==============================

Game::Game() {
    numPlayers = 0;
    communication = new Communication();
    diplomacy = new Diplomacy();
    market = new Market();
    conflict = new Conflict();
    map = new Map();
    event = new Event();
    currentTurn = 1;
    maxRounds = 20;
    difficulty = 1;
    winner = -1;
}

void Game::createPlayer(int id, const string& name, bool computer) {
    players[id].id = id;
    players[id].name = name;
    players[id].computer = computer;
    players[id].society = new Society();
    players[id].population = new Population();
    players[id].army = new Army();
    players[id].leadership = new Leadership();
    players[id].bank = new Bank();
    players[id].resources = new Resources();
    players[id].economy = new Economy();
    players[id].castle = new Castle();
}

void Game::newGame(const string names[], const bool computer[], int count, int rounds, int level) {
    numPlayers = count;
    difficulty = level;
    maxRounds = rounds;
    for (int i = 0; i < numPlayers; i++) {
        createPlayer(i, names[i], computer[i]);
        players[i].army->addSoldiers(i * 5); // moving later is a disadvantage, so make up for it
        if (computer[i]) players[i].army->addSoldiers((difficulty - 1) * 20);
    }
    map->initialize(numPlayers);
}

// ============================== What a player can do ==============================

// One step per turn. Land of a player you have a peace treaty with is closed to you.
bool Game::canMove(int id, int x, int y) {
    if (players[id].moved || !map->canMove(id, x, y)) return false;
    int owner = map->getOwner(x, y);
    return owner == -1 || owner == id || !diplomacy->atPeace(id, owner);
}

void Game::move(int id, int x, int y) {
    if (!canMove(id, x, y)) {
        cout << "You can't move there.\n";
        return;
    }
    map->movePlayer(id, x, y);
    players[id].moved = true;
    checkWinner();
}

bool Game::canAttack(int id, int defender) {
    return id != defender && !isTruce() && !players[id].attacked && players[defender].alive && !players[defender].defended && map->areAdjacent(id, defender);
}

void Game::attack(int id, int defender) {
    if (!canAttack(id, defender)) {
        cout << "You can't attack them now.\n";
        return;
    }
    players[id].attacked = true;
    players[id].atWar = players[defender].atWar = true;
    players[defender].defended = true;
    conflict->declareWar(id, defender, players, numPlayers, diplomacy, map);
    if (conflict->getLast().conquered) eliminate(defender, id);
    checkWinner();
}

int Game::workersLeft(int id) {
    return max(0, players[id].society->getPeasants() - players[id].gathered);
}

void Game::gather(int id, int f, int w, int s, int i) {
    int sum = f + w + s + i;
    if (f < 0 || w < 0 || s < 0 || i < 0 || sum > workersLeft(id)) {
        cout << "You don't have enough workers.\n";
        return;
    }
    players[id].gathered += sum;
    players[id].resources->gatherResources(f, w, s, i);
}

int Game::maxRecruits(int id) {
    int canPay = (int)players[id].bank->getTreasury() / RECRUIT_COST;
    return max(0, min(100, min(players[id].population->getTotal() / 2, canPay)));
}

void Game::recruit(int id, int people) {
    if (people <= 0 || people > maxRecruits(id)) {
        cout << "You can't recruit that many.\n";
        return;
    }
    players[id].bank->reduceTreasury((float)people * RECRUIT_COST);
    players[id].economy->updateExpenditure((float)people * RECRUIT_COST);
    players[id].army->recruit(people, players[id].population);
    players[id].society->update(players[id].population->getTotal());
}

bool Game::canTrain(int id) {
    Army* a = players[id].army;
    return a->getTrained() < a->getSoldiers() && a->getFood() >= Army::TRAIN_FOOD && players[id].resources->getIron() >= Army::TRAIN_IRON;
}

void Game::train(int id) {
    if (!canTrain(id)) {
        cout << "Training needs food, iron and untrained soldiers.\n";
        return;
    }
    players[id].resources->consumeResources(0, 0, 0, Army::TRAIN_IRON);
    players[id].army->train();
}

void Game::feedArmy(int id, int rations) {
    if (rations <= 0 || rations > players[id].resources->getFood()) {
        cout << "Your stores don't hold that much food.\n";
        return;
    }
    players[id].resources->consumeResources(rations, 0, 0, 0);
    players[id].army->feed(rations);
}

bool Game::canUpgrade(int id) {
    Goods cost = players[id].castle->upgradeCost();
    return players[id].castle->getLevel() < Castle::MAX_LEVEL && players[id].bank->getTreasury() >= cost.gold &&
        players[id].resources->hasResources(cost.food, cost.wood, cost.stone, cost.iron);
}

void Game::upgradeCastle(int id) {
    if (!canUpgrade(id)) {
        cout << "You can't afford the next castle level.\n";
        return;
    }
    Goods cost = players[id].castle->upgradeCost();
    players[id].resources->consumeResources(cost.food, cost.wood, cost.stone, cost.iron);
    players[id].bank->reduceTreasury((float)cost.gold);
    players[id].economy->updateExpenditure((float)cost.gold);
    players[id].castle->upgrade();
}

bool Game::canCrown(int id) {
    return !players[id].crowned && players[id].bank->getTreasury() >= Leadership::CROWN_COST;
}

void Game::crown(int id, const string& name) {
    if (!canCrown(id) || name.empty()) {
        cout << "You can't crown a new leader now.\n";
        return;
    }
    players[id].crowned = true;
    players[id].bank->reduceTreasury((float)Leadership::CROWN_COST);
    players[id].economy->updateExpenditure((float)Leadership::CROWN_COST);
    players[id].leadership->electNewLeader(name);
    players[id].leadership->changeApproval(15);
}

void Game::changePolicy(int id, const string& policy) {
    if (players[id].policyChanged) {
        cout << "You have already changed your policy this turn.\n";
        return;
    }
    players[id].policyChanged = true;
    players[id].leadership->changePolicy(policy);
}

int Game::maxLoan(int id) {
    return max(0, Bank::MAX_DEBT - (int)players[id].bank->getLoanDebt());
}

void Game::feast(int id, int gold) {
    if (gold <= 0 || gold > players[id].bank->getTreasury()) {
        cout << "You can't afford that feast.\n";
        return;
    }
    players[id].bank->reduceTreasury((float)gold);
    players[id].economy->updateExpenditure((float)gold);
    players[id].leadership->changeApproval(gold / 50);
    cout << "The people enjoy a feast. Approval is now " << players[id].leadership->getApproval() << ".\n";
}

// ============================== End of a turn ==============================

Forecast Game::forecast(int id) {
    Player& p = players[id];
    Population* people = p.population;
    Forecast f;
    f.land = map->landYield(id);

    // Food and shelter come out of the stores. If they run short, the levels drop.
    f.foodLevel = people->getFoodLevel();
    f.shelterLevel = people->getShelterLevel();
    f.peopleFood = people->getTotal() * f.foodLevel / 200;
    f.shelterWood = f.shelterLevel / 5;
    int food = p.resources->getFood() + f.land.food, wood = p.resources->getWood() + f.land.wood;
    if (f.peopleFood > food) {
        f.foodLevel = f.foodLevel * food / f.peopleFood;
        f.peopleFood = food;
    }
    if (f.shelterWood > wood) {
        f.shelterLevel = f.shelterLevel * wood / f.shelterWood;
        f.shelterWood = wood;
    }

    f.births = people->birthsWith(f.foodLevel, f.shelterLevel);
    f.deaths = people->deathsWith(f.foodLevel, f.shelterLevel, p.atWar);
    f.newSick = people->sicknessChange(f.foodLevel, f.shelterLevel);

    string policy = p.leadership->getPolicy();
    f.taxes = p.economy->taxesFrom(people->getTotal() - people->getRebels()); // rebels don't pay
    f.tradeGold = diplomacy->countTreaties(id, "Trade") * p.society->getMerchants();
    f.policyGold = policy == "Trade" ? 60 : 0;
    f.wages = p.army->getSoldiers();
    f.interest = p.bank->interestDue();

    int tax = (int)(p.economy->getTaxRate() * 100 + 0.5f);
    f.approval = f.foodLevel >= 50 ? 2 : -8;
    f.approval += tax <= 10 ? 1 : -(tax - 10) / 3;
    f.approval += policy == "Peace" ? 3 : policy == "War" ? -2 : 0;
    if (p.atWar && policy != "War") f.approval -= 3;
    f.newRebels = people->rebelChange(max(0, min(100, p.leadership->getApproval() + f.approval)));

    f.armyFood = min(p.army->getFood(), p.army->mealsNeeded());
    f.morale = p.army->moraleChange();
    if (p.bank->getTreasury() + f.goldChange() < 0) f.morale -= 15; // unpaid soldiers
    return f;
}

void Game::finishTurn(int id) {
    Player& p = players[id];
    Forecast f = forecast(id);
    int goldChange = f.goldChange();

    p.resources->addResources(f.land.food, f.land.wood, f.land.stone, f.land.iron);
    p.resources->consumeResources(f.peopleFood, f.shelterWood, 0, 0);

    if (p.bank->getTreasury() + goldChange < 0) {
        cout << "The treasury is empty and the army wasn't paid in full.\n";
        p.army->changeMorale(-15);
    }
    if (goldChange >= 0) p.bank->addTreasury((float)goldChange);
    else p.bank->reduceTreasury((float)-goldChange);
    p.economy->addIncome((float)(f.taxes + f.tradeGold + f.policyGold + f.land.gold));
    p.economy->updateExpenditure((float)(f.wages + f.interest));

    p.army->eat();
    p.leadership->changeApproval(f.approval);
    p.population->updatePopulation(f.foodLevel, f.shelterLevel, p.atWar, p.leadership->getApproval());
    p.society->update(p.population->getTotal());
    p.atWar = false;
    cout << "End of turn: " << f.births << " born, " << f.deaths << " died, treasury " << (goldChange >= 0 ? "+" : "") << goldChange
        << ", food " << (f.foodChange() >= 0 ? "+" : "") << f.foodChange() << ".\n";

    if (p.population->isRevolting()) {
        cout << "* Rebels overthrow Player " << id << "!\n";
        eliminate(id, -1);
    }
}

// conqueror = -1 leaves the land without an owner
void Game::eliminate(int id, int conqueror) {
    players[id].alive = false;
    players[id].fellInRound = getRound();
    map->removePlayer(id, conqueror);
    market->cancelOffers(id);
    diplomacy->removePlayer(id);
    cout << "* The kingdom of Player " << id << " has fallen.\n";
}

int Game::score(int id) {
    Player& p = players[id];
    if (!p.alive) return 0;
    return map->countLand(id) * 50 + p.population->getTotal() + p.army->getSoldiers() + p.army->getTrained() +
        (p.castle->getLevel() - 1) * 100 + p.leadership->getApproval() + (int)(p.bank->getTreasury() - p.bank->getLoanDebt()) / 20;
}

void Game::checkWinner() {
    if (winner >= 0) return;
    int living = 0, last = 0;
    for (int i = 0; i < numPlayers; i++) {
        if (!players[i].alive) continue;
        living++;
        last = i;
        if (map->countLand(i) >= LAND_TO_WIN) {
            winner = i;
            winReason = "rules most of the island";
        }
    }
    if (living == 1) {
        winner = last;
        winReason = "is the last ruler standing";
    }
    if (winner < 0 && getRound() > maxRounds) {
        winner = last;
        for (int i = 0; i < numPlayers; i++) {
            if (score(i) > score(winner)) winner = i;
        }
        winReason = "has the strongest kingdom after " + to_string(maxRounds) + " rounds";
    }
}

void Game::endTurn() {
    finishTurn(getCurrentPlayer());
    checkWinner();
    if (winner >= 0) return;

    int round = getRound();
    do {
        currentTurn++;
    } while (!players[getCurrentPlayer()].alive);
    if (getRound() != round) {
        if (getRound() == TRUCE_ROUNDS + 1) cout << "* The truce is over. Attacks are now allowed.\n";
        diplomacy->updateTreaties();
    }
    checkWinner(); // the last round may be over
    if (winner >= 0) return;

    players[getCurrentPlayer()].startTurn();
    event->randomEvent(players, numPlayers, diplomacy, market);
}

// ============================== Saving and loading ==============================

static const char* SAVE_FILE = "save_game.txt";

void Game::saveGame() {
    ofstream outFile(SAVE_FILE);
    if (outFile.is_open()) {
        outFile << "# Stronghold Save\n";
        outFile << "Version: 2\n";
        outFile << "NumPlayers: " << numPlayers << "\n";
        outFile << "CurrentTurn: " << currentTurn << "\n";
        outFile << "MaxRounds: " << maxRounds << "\n";
        outFile << "Difficulty: " << difficulty << "\n\n";
        for (int i = 0; i < numPlayers; i++) {
            Player& p = players[i];
            outFile << "# Player " << i << "\n";
            outFile << "Name: " << p.name << "\n";
            outFile << "Computer: " << p.computer << "\n";
            outFile << "Alive: " << p.alive << "\n";
            outFile << "Moved: " << p.moved << "\n";
            outFile << "Attacked: " << p.attacked << "\n";
            outFile << "Crowned: " << p.crowned << "\n";
            outFile << "PolicyChanged: " << p.policyChanged << "\n";
            outFile << "Gathered: " << p.gathered << "\n";
            outFile << "AtWar: " << p.atWar << "\n";
            outFile << "Defended: " << p.defended << "\n";
            outFile << "FellInRound: " << p.fellInRound << "\n";
            p.society->saveToFile(outFile);
            p.population->saveToFile(outFile);
            p.army->saveToFile(outFile);
            p.leadership->saveToFile(outFile);
            p.bank->saveToFile(outFile);
            p.resources->saveToFile(outFile);
            p.economy->saveToFile(outFile);
            p.castle->saveToFile(outFile);
            outFile << "\n";
        }
        communication->saveToFile(outFile);
        diplomacy->saveToFile(outFile);
        market->saveToFile(outFile);
        map->saveToFile(outFile);
        cout << "Game saved.\n";
    }
    else {
        cout << "Error saving game.\n";
    }
}

// True when save_game.txt holds a game from this version that can be continued
bool Game::hasSave() {
    ifstream inFile(SAVE_FILE);
    int version = 0;
    readField(inFile, "Version", version);
    return version == 2;
}

void Game::clearSave() {
    ofstream outFile(SAVE_FILE); // opening it for writing empties it
}

// Returns false when there is no usable save. Call it on a new Game object.
bool Game::loadGame() {
    if (!hasSave()) return false;
    ifstream inFile(SAVE_FILE);
    int count = 0;
    readField(inFile, "NumPlayers", count);
    readField(inFile, "CurrentTurn", currentTurn);
    readField(inFile, "MaxRounds", maxRounds);
    readField(inFile, "Difficulty", difficulty);
    if (count < 2 || count > MAX_PLAYERS || currentTurn < 1) return false;
    numPlayers = count;

    for (int i = 0; i < numPlayers; i++) {
        createPlayer(i, "", false);
        Player& p = players[i];
        readField(inFile, "Name", p.name);
        readField(inFile, "Computer", p.computer);
        readField(inFile, "Alive", p.alive);
        readField(inFile, "Moved", p.moved);
        readField(inFile, "Attacked", p.attacked);
        readField(inFile, "Crowned", p.crowned);
        readField(inFile, "PolicyChanged", p.policyChanged);
        readField(inFile, "Gathered", p.gathered);
        readField(inFile, "AtWar", p.atWar);
        readField(inFile, "Defended", p.defended);
        readField(inFile, "FellInRound", p.fellInRound);
        p.society->loadFromFile(inFile);
        p.population->loadFromFile(inFile);
        p.army->loadFromFile(inFile);
        p.leadership->loadFromFile(inFile);
        p.bank->loadFromFile(inFile);
        p.resources->loadFromFile(inFile);
        p.economy->loadFromFile(inFile);
        p.castle->loadFromFile(inFile);
    }
    communication->loadFromFile(inFile);
    diplomacy->loadFromFile(inFile);
    market->loadFromFile(inFile);
    map->loadFromFile(inFile);
    if (!inFile) return false; // the file ended too early
    cout << "Game loaded.\n";
    return true;
}

Game::~Game() {
    for (int i = 0; i < numPlayers; i++) {
        delete players[i].society;
        delete players[i].population;
        delete players[i].army;
        delete players[i].leadership;
        delete players[i].bank;
        delete players[i].resources;
        delete players[i].economy;
        delete players[i].castle;
    }
    delete communication;
    delete diplomacy;
    delete market;
    delete conflict;
    delete map;
    delete event;
    cout << "Game destroyed.\n";
}
