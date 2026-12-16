#include "Stronghold.h"

using namespace std;

Castle::Castle() : level(1) {}

void Castle::upgrade() {
    if (level < MAX_LEVEL) {
        level++;
        cout << "The castle is now level " << level << ".\n";
    }
}

void Castle::saveToFile(ofstream& out) {
    out << "# Castle\n";
    out << "Level: " << level << "\n";
}

void Castle::loadFromFile(ifstream& in) {
    readField(in, "Level", level);
    level = max(1, min(+MAX_LEVEL, level));
}

Castle::~Castle() {
    cout << "Castle destroyed.\n";
}
