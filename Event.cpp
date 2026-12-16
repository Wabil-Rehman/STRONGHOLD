#include "Stronghold.h"

using namespace std;

Event::Event() {}

// Something happens after about two turns in three. Good and bad news are equally likely.
void Event::randomEvent(Player* players, int numPlayers, Diplomacy* diplomacy, Market* market) {
    int playerId = rand() % numPlayers;
    Player& p = players[playerId];
    if (!p.alive) return;
    switch (rand() % 12) {
    case 0:
        cout << "* Famine! Player " << playerId << " loses 100 food.\n";
        p.resources->consumeResources(100, 0, 0, 0);
        break;
    case 1:
        cout << "* A rebellion is brewing in Player " << playerId << "'s kingdom.\n";
        p.population->addRebels(10);
        p.leadership->changeApproval(-8);
        break;
    case 2:
        cout << "* A fire burns down Player " << playerId << "'s timber yard. 60 wood is lost.\n";
        p.resources->consumeResources(0, 60, 0, 0);
        break;
    case 3:
        if (market->cancelOffers(playerId)) {
            cout << "* Trade dispute! All of Player " << playerId << "'s open offers are cancelled.\n";
        }
        break;
    case 4: {
        int otherPlayerId = (playerId + 1) % numPlayers;
        if (diplomacy->breakTreaties(playerId, otherPlayerId)) {
            cout << "* Diplomatic crisis! The treaties between Player " << playerId << " and Player " << otherPlayerId << " are void.\n";
        }
        break;
    }
    case 5:
        cout << "* A rich harvest! Player " << playerId << " gains 100 food.\n";
        p.resources->addResources(100, 0, 0, 0);
        break;
    case 6:
        cout << "* Miners strike a vein in Player " << playerId << "'s hills. They find 40 iron.\n";
        p.resources->addResources(0, 0, 0, 40);
        break;
    case 7:
        cout << "* A royal wedding delights Player " << playerId << "'s people.\n";
        p.leadership->changeApproval(8);
        break;
    default:
        break; // a quiet time
    }
}

Event::~Event() {
    cout << "Event system destroyed.\n";
}
