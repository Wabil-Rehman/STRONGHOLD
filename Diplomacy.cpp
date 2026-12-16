#include "Stronghold.h"

using namespace std;

Treaty::Treaty() : player1Id(-1), player2Id(-1), type(""), duration(0), accepted(false), active(false) {}

static bool isBetween(const Treaty& t, int a, int b) {
    return t.active && ((t.player1Id == a && t.player2Id == b) || (t.player1Id == b && t.player2Id == a));
}

Diplomacy::Diplomacy() : treatyCount(0) {}

void Diplomacy::proposeTreaty(int player1Id, int player2Id, string type, int duration) {
    // Reuse the slot of a finished treaty before taking a new one
    int slot = 0;
    while (slot < treatyCount && treaties[slot].active) slot++;
    if (slot < MAX_TREATIES && player1Id != player2Id && duration > 0 && !exists(player1Id, player2Id, type) &&
        (type == "Alliance" || type == "Non-Aggression" || type == "Trade")) {
        treaties[slot].player1Id = player1Id;
        treaties[slot].player2Id = player2Id;
        treaties[slot].type = type;
        treaties[slot].duration = duration;
        treaties[slot].accepted = false;
        treaties[slot].active = true;
        if (slot == treatyCount) treatyCount++;
        cout << type << " treaty proposed to Player " << player2Id << ".\n";
    }
    else {
        cout << "Cannot propose treaty: invalid parameters or treaty limit reached.\n";
    }
}

void Diplomacy::answerTreaty(int index, bool accept) {
    if (index < 0 || index >= treatyCount || !treaties[index].active || treaties[index].accepted) return;
    Treaty& t = treaties[index];
    if (accept) {
        t.accepted = true;
        cout << "* Player " << t.player1Id << " and Player " << t.player2Id << " sign a treaty: " << t.type << ".\n";
    }
    else {
        t.active = false;
        cout << "Treaty with Player " << t.player1Id << " refused.\n";
    }
}

bool Diplomacy::breakTreaties(int player1Id, int player2Id) {
    bool found = false;
    for (int i = 0; i < treatyCount; i++) {
        if (isBetween(treaties[i], player1Id, player2Id)) {
            found = found || treaties[i].accepted;
            treaties[i].active = false;
        }
    }
    return found;
}

void Diplomacy::removePlayer(int playerId) {
    for (int i = 0; i < treatyCount; i++) {
        if (treaties[i].player1Id == playerId || treaties[i].player2Id == playerId) treaties[i].active = false;
    }
}

bool Diplomacy::exists(int player1Id, int player2Id, string type) {
    for (int i = 0; i < treatyCount; i++) {
        if (isBetween(treaties[i], player1Id, player2Id) && treaties[i].type == type) return true;
    }
    return false;
}

bool Diplomacy::hasTreaty(int player1Id, int player2Id, string type) {
    for (int i = 0; i < treatyCount; i++) {
        if (isBetween(treaties[i], player1Id, player2Id) && treaties[i].accepted && treaties[i].type == type) return true;
    }
    return false;
}

bool Diplomacy::atPeace(int player1Id, int player2Id) {
    return hasTreaty(player1Id, player2Id, "Alliance") || hasTreaty(player1Id, player2Id, "Non-Aggression");
}

int Diplomacy::countTreaties(int playerId, string type) {
    int count = 0;
    for (int i = 0; i < treatyCount; i++) {
        const Treaty& t = treaties[i];
        if (t.active && t.accepted && t.type == type && (t.player1Id == playerId || t.player2Id == playerId)) count++;
    }
    return count;
}

// Called once per round
void Diplomacy::updateTreaties() {
    for (int i = 0; i < treatyCount; i++) {
        if (treaties[i].active && treaties[i].accepted) {
            treaties[i].duration--;
            if (treaties[i].duration <= 0) {
                treaties[i].active = false;
                cout << "* The " << treaties[i].type << " treaty between Player " << treaties[i].player1Id << " and Player " << treaties[i].player2Id << " has ended.\n";
            }
        }
    }
}

void Diplomacy::saveToFile(ofstream& outFile) {
    outFile << "# Diplomacy\n";
    int activeCount = 0;
    for (int i = 0; i < treatyCount; i++) {
        if (treaties[i].active) activeCount++;
    }
    outFile << "TreatyCount: " << activeCount << "\n";
    int n = 0; // saved entries are numbered 0, 1, 2... with no gaps
    for (int i = 0; i < treatyCount; i++) {
        if (treaties[i].active) {
            outFile << "Treaty" << n << "_Player1: " << treaties[i].player1Id << "\n";
            outFile << "Treaty" << n << "_Player2: " << treaties[i].player2Id << "\n";
            outFile << "Treaty" << n << "_Type: " << treaties[i].type << "\n";
            outFile << "Treaty" << n << "_Duration: " << treaties[i].duration << "\n";
            outFile << "Treaty" << n << "_Accepted: " << treaties[i].accepted << "\n";
            n++;
        }
    }
    outFile << "\n";
}

void Diplomacy::loadFromFile(ifstream& inFile) {
    readField(inFile, "TreatyCount", treatyCount);
    treatyCount = max(0, min(+MAX_TREATIES, treatyCount));
    for (int i = 0; i < treatyCount; i++) {
        string label = "Treaty" + to_string(i);
        readField(inFile, label + "_Player1", treaties[i].player1Id);
        readField(inFile, label + "_Player2", treaties[i].player2Id);
        readField(inFile, label + "_Type", treaties[i].type);
        readField(inFile, label + "_Duration", treaties[i].duration);
        readField(inFile, label + "_Accepted", treaties[i].accepted);
        treaties[i].active = true;
    }
}

Diplomacy::~Diplomacy() {
    cout << "Diplomacy system destroyed.\n";
}
