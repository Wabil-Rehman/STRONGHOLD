#include "Stronghold.h"

using namespace std;

Battle::Battle() : attackerId(-1), defenderId(-1), result(DRAW), attackerBefore(0), attackerAfter(0),
defenderBefore(0), defenderAfter(0), betrayal(false), tookLand(false), conquered(false) {
}

Conflict::Conflict() {}

int Conflict::attackStrength(Player& attacker) {
    int strength = attacker.army->strength();
    if (attacker.leadership->getPolicy() == "War") strength += strength * 15 / 100;
    return strength;
}

// Castle walls help the defender, and so do allies who stand next to them
int Conflict::defenceStrength(int defenderId, int attackerId, Player* players, int numPlayers, Diplomacy* diplomacy, Map* map) {
    int strength = players[defenderId].army->strength();
    strength += strength * players[defenderId].castle->defenceBonus() / 100;
    for (int i = 0; i < numPlayers; i++) {
        if (i != attackerId && i != defenderId && players[i].alive &&
            diplomacy->hasTreaty(i, defenderId, "Alliance") && map->areAdjacent(i, defenderId)) {
            strength += players[i].army->strength() / 4;
        }
    }
    return strength;
}

void Conflict::declareWar(int attackerId, int defenderId, Player* players, int numPlayers, Diplomacy* diplomacy, Map* map) {
    last = Battle();
    last.attackerId = attackerId;
    last.defenderId = defenderId;
    if (attackerId == defenderId) {
        cout << "Cannot declare war on self.\n";
        return;
    }
    if (!map->areAdjacent(attackerId, defenderId)) {
        cout << "Cannot attack: Players are not adjacent on the map.\n";
        return;
    }
    if (diplomacy->atPeace(attackerId, defenderId)) {
        cout << "* Betrayal! Player " << attackerId << " breaks a treaty with Player " << defenderId << ".\n";
        last.betrayal = true;
        players[attackerId].leadership->changeApproval(-20);
        players[attackerId].army->changeMorale(-15);
    }
    diplomacy->breakTreaties(attackerId, defenderId);
    resolveBattle(attackerId, defenderId, players, numPlayers, diplomacy, map);
}

void Conflict::resolveBattle(int attackerId, int defenderId, Player* players, int numPlayers, Diplomacy* diplomacy, Map* map) {
    Army* attackerArmy = players[attackerId].army;
    Army* defenderArmy = players[defenderId].army;
    last.attackerBefore = attackerArmy->getSoldiers();
    last.defenderBefore = defenderArmy->getSoldiers();

    // Luck changes each side's strength by up to a fifth
    int attack = attackStrength(players[attackerId]) * (80 + rand() % 41) / 100;
    int defence = defenceStrength(defenderId, attackerId, players, numPlayers, diplomacy, map) * (80 + rand() % 41) / 100;

    if (attack * 10 > defence * 11) {
        last.result = Battle::ATTACKER_WON;
        cout << "* Player " << attackerId << " defeats Player " << defenderId << " in battle!\n";
        defenderArmy->reduceSoldiers(defenderArmy->getSoldiers() * 2 / 5);
        attackerArmy->reduceSoldiers(attackerArmy->getSoldiers() / 5);
        defenderArmy->changeMorale(-10);
        attackerArmy->changeMorale(5);
        // The winner carries off part of the loser's stores
        Resources* stores = players[defenderId].resources;
        int f = min(100, stores->getFood()), w = min(50, stores->getWood()), s = min(50, stores->getStone()), i = min(20, stores->getIron());
        stores->consumeResources(f, w, s, i);
        players[attackerId].resources->addResources(f, w, s, i);
        last.tookLand = map->captureLand(attackerId, defenderId);
        last.conquered = defenderArmy->getSoldiers() < LAST_STAND;
    }
    else if (defence * 10 > attack * 11) {
        last.result = Battle::DEFENDER_WON;
        cout << "* Player " << defenderId << " beats back an attack by Player " << attackerId << "!\n";
        attackerArmy->reduceSoldiers(attackerArmy->getSoldiers() * 2 / 5);
        defenderArmy->reduceSoldiers(defenderArmy->getSoldiers() / 5);
        attackerArmy->changeMorale(-10);
        defenderArmy->changeMorale(5);
    }
    else {
        last.result = Battle::DRAW;
        cout << "* Player " << attackerId << " attacks Player " << defenderId << ". Nobody wins.\n";
        attackerArmy->reduceSoldiers(attackerArmy->getSoldiers() / 4);
        defenderArmy->reduceSoldiers(defenderArmy->getSoldiers() / 4);
    }
    last.attackerAfter = attackerArmy->getSoldiers();
    last.defenderAfter = defenderArmy->getSoldiers();
}

Conflict::~Conflict() {
    cout << "Conflict system destroyed.\n";
}
