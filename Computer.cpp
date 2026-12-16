#include "Stronghold.h"

using namespace std;

static bool chance(int percent) { return rand() % 100 < percent; }

ComputerPlayer::ComputerPlayer(Game& g, int id) : game(g), self(id) {}

void ComputerPlayer::takeTurn() {
    answerLetters();
    runKingdom();
    runArmy();
    fight();
    if (game.getWinner() < 0) move();
    if (game.getWinner() < 0) fight(); // the move may have brought an enemy within reach
    if (game.getWinner() < 0) negotiate();
}

// Computer players get bolder as the game goes on. Easy ones only attack when they are sure to win.
int ComputerPlayer::boldness() {
    static const int lead[3] = { 160, 125, 114 };
    return lead[game.getDifficulty()] - 12 * game.getRound() / game.getMaxRounds();
}

// The living rival with the weakest defence, or -1
int ComputerPlayer::weakestRival() {
    int best = -1, bestDefence = 0;
    for (int i = 0; i < game.getNumPlayers(); i++) {
        if (i == self || !game.getPlayer(i).alive || game.getDiplomacy()->atPeace(self, i)) continue;
        int defence = game.getConflict()->defenceStrength(i, self, game.getPlayers(), game.getNumPlayers(), game.getDiplomacy(), game.getMap());
        if (best < 0 || defence < bestDefence) {
            best = i;
            bestDefence = defence;
        }
    }
    return best;
}

// ------------------------------ Treaties and trade ------------------------------

static int worth(int food, int wood, int stone, int iron) { return food + wood + stone * 2 + iron * 3; }

void ComputerPlayer::answerLetters() {
    Diplomacy* d = game.getDiplomacy();
    int strength = game.getPlayer(self).army->strength();
    for (int i = 0; i < d->getCount(); i++) {
        Treaty t = d->getTreaty(i);
        if (!t.active || t.accepted || t.player2Id != self) continue;
        bool theyAreStrong = game.getPlayer(t.player1Id).army->strength() * 10 > strength * 8;
        bool leading = game.getMap()->countLand(t.player1Id) > Game::LAND_TO_WIN * 2 / 3; // don't help someone who is about to win
        bool accept = !leading && (t.type == "Trade" || (theyAreStrong && chance(60)));
        d->answerTreaty(i, accept);
        if (!accept) {
            game.getCommunication()->sendMessage(self, t.player1Id, leading ? "You own too much of this island already. No treaty." : "Why would I sign this? Your army doesn't worry me.");
        }
    }
    Market* m = game.getMarket();
    Resources* mine = game.getPlayer(self).resources;
    for (int i = 0; i < m->getCount(); i++) {
        TradeOffer o = m->getOffer(i);
        if (!o.active || o.recipientId != self) continue;
        int get = worth(o.offerFood, o.offerWood, o.offerStone, o.offerIron);
        int give = worth(o.requestFood, o.requestWood, o.requestStone, o.requestIron);
        bool good = o.smuggling ? get * 2 >= give * 3 : get >= give;
        bool canPay = mine->hasResources(o.requestFood, o.requestWood, o.requestStone, o.requestIron) && mine->getFood() - o.requestFood >= 100 &&
            game.getPlayer(o.senderId).resources->hasResources(o.offerFood, o.offerWood, o.offerStone, o.offerIron);
        if (good && canPay) m->acceptTrade(i, game.getPlayers(), d);
        else m->declineTrade(i);
    }
}

void ComputerPlayer::negotiate() {
    int other = rand() % game.getNumPlayers();
    if (other == self || !game.getPlayer(other).alive) return;
    Diplomacy* d = game.getDiplomacy();
    if (chance(35)) {
        // Only ask for peace when the other side is stronger
        bool afraid = game.getPlayer(other).army->strength() > game.getPlayer(self).army->strength();
        string type = !afraid || chance(50) ? "Trade" : chance(50) ? "Alliance" : "Non-Aggression";
        if (!d->exists(self, other, type)) {
            d->proposeTreaty(self, other, type, 3 + rand() % 4);
            game.getCommunication()->sendMessage(self, other, type == "Trade" ? "Our merchants would both profit from a treaty." : "Let there be peace between us. I have sent you a treaty.");
        }
    }
    else if (chance(25)) { // offer what we have most of for what we have least of
        Resources* r = game.getPlayer(self).resources;
        int have[4] = { r->getFood(), r->getWood(), r->getStone() * 2, r->getIron() * 3 };
        int most = 0, least = 0;
        for (int i = 1; i < 4; i++) {
            if (have[i] > have[most]) most = i;
            if (have[i] < have[least]) least = i;
        }
        static const int amounts[4] = { 60, 60, 30, 20 }; // worth the same
        if (most != least && have[most] > 150) {
            int give[4] = { 0, 0, 0, 0 }, want[4] = { 0, 0, 0, 0 };
            give[most] = amounts[most];
            want[least] = amounts[least];
            game.getMarket()->proposeTrade(self, other, give[0], give[1], give[2], give[3], want[0], want[1], want[2], want[3], false);
        }
    }
}

// ------------------------------ Running the kingdom ------------------------------

void ComputerPlayer::runKingdom() {
    Player& me = game.getPlayer(self);
    Resources* r = me.resources;
    int approval = me.leadership->getApproval(), gold = (int)me.bank->getTreasury();

    me.population->setLevels(r->getFood() > 400 ? 90 : r->getFood() > 150 ? 70 : 50, r->getWood() > 150 ? 80 : 50);
    bool easy = game.getDifficulty() == 0; // easy computers run their kingdom less well
    me.economy->setTaxRate(easy ? 0.05f : approval > 75 ? 0.25f : approval > 55 ? 0.15f : 0.1f);
    string policy = approval < 50 ? "Peace" : gold < 300 ? "Trade" : approval > 80 ? "War" : me.leadership->getPolicy();
    if (policy != me.leadership->getPolicy()) game.changePolicy(self, policy);
    if (approval < 35 && gold > 600) game.feast(self, 500);
    if (gold < 100 && game.maxLoan(self) >= 500) me.bank->takeLoan(500);
    else if (gold > 1800 && me.bank->getLoanDebt() >= 500) me.bank->repayLoan(500);

    // Food first, then iron for training, then what the next castle level needs
    int workers = game.workersLeft(self) / (easy ? 2 : 1), get[4] = { 0, 0, 0, 0 };
    Goods cost = me.castle->getLevel() < Castle::MAX_LEVEL ? me.castle->upgradeCost() : Goods();
    int missing[4] = { 250 - r->getFood(), cost.wood - r->getWood(), cost.stone - r->getStone(), 60 - r->getIron() };

    static const int order[4] = { 0, 3, 1, 2 };
    for (int k = 0; k < 4; k++) {
        int i = order[k];
        get[i] = max(0, min(workers, missing[i]));
        workers -= get[i];
    }
    get[0] += workers / 2;
    get[3] += workers - workers / 2;
    game.gather(self, get[0], get[1], get[2], get[3]);
    if (game.canUpgrade(self) && gold - cost.gold > 200 && (!easy || chance(30))) game.upgradeCastle(self);
}

void ComputerPlayer::runArmy() {
    Player& me = game.getPlayer(self);
    int spareFood = me.resources->getFood() - 150;
    if (spareFood > 20 && (me.army->getFood() < 100 || me.army->getMorale() < 80)) game.feedArmy(self, min(120, spareFood));
    if (me.bank->getTreasury() > 700 && me.army->getSoldiers() < me.population->getTotal() * 3 / 4) {
        int people = min(8 + 6 * game.getDifficulty(), game.maxRecruits(self));
        if (people > 0) game.recruit(self, people);
    }
    // Easy computers train every other round, hard ones twice per turn
    int sessions = game.getDifficulty() == 0 ? game.getRound() % 2 : game.getDifficulty();
    for (int i = 0; i < sessions && game.canTrain(self); i++) game.train(self);
}

void ComputerPlayer::fight() {
    Conflict* c = game.getConflict();
    int target = -1, bestLead = 0;
    for (int i = 0; i < game.getNumPlayers(); i++) {
        if (!game.canAttack(self, i) || game.getDiplomacy()->atPeace(self, i)) continue;
        int lead = c->attackStrength(game.getPlayer(self)) * 100
            - c->defenceStrength(i, self, game.getPlayers(), game.getNumPlayers(), game.getDiplomacy(), game.getMap()) * boldness();
        if (lead > bestLead) {
            target = i;
            bestLead = lead;
        }
    }
    if (target >= 0) game.attack(self, target);
}

// ------------------------------ Moving ------------------------------

void ComputerPlayer::move() {
    Map* map = game.getMap();
    int x = map->getPlayerX(self), y = map->getPlayerY(self);
    int prey = weakestRival();
    bool hunting = prey >= 0 && game.getConflict()->attackStrength(game.getPlayer(self)) * 100 >
        game.getConflict()->defenceStrength(prey, self, game.getPlayers(), game.getNumPlayers(), game.getDiplomacy(), map) * boldness();
    static const int stepX[4] = { 1, -1, 0, 0 }, stepY[4] = { 0, 0, 1, -1 };
    int bestX = -1, bestY = -1, best = 0;
    for (int i = 0; i < 4; i++) {
        int nx = x + stepX[i], ny = y + stepY[i];
        if (!game.canMove(self, nx, ny)) continue;
        Goods g = Map::yieldOf(Map::getTerrain(nx, ny));
        int owner = map->getOwner(nx, ny), value = 1 + rand() % 10;
        if (owner != self) value += 40 + (worth(g.food, g.wood, g.stone, g.iron) + g.gold) / 4;
        else { // walking through our own land: look for new land next to it
            for (int j = 0; j < 4; j++) {
                int fx = nx + stepX[j], fy = ny + stepY[j];
                if (fx >= 0 && fy >= 0 && fx < Map::MAP_SIZE && fy < Map::MAP_SIZE && map->getOwner(fx, fy) != self) value += 8;
            }
        }
        if (hunting) {
            int distance = abs(nx - map->getPlayerX(prey)) + abs(ny - map->getPlayerY(prey));
            value += 60 - distance * 20;
        }
        if (value > best) {
            best = value;
            bestX = nx;
            bestY = ny;
        }
    }
    if (game.getDifficulty() == 0 && chance(35)) return; // easy computers sometimes stay at home
    if (bestX >= 0) game.move(self, bestX, bestY);
}
