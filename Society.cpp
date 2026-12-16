#include "Stronghold.h"

using namespace std;

Society::Society() {
    update(200);
}

// Half are peasants, a quarter merchants, and one in twenty is noble. The rest are children.
void Society::update(int population) {
    peasants = population / 2;
    merchants = population / 4;
    nobles = population / 20;
}

void Society::saveToFile(ofstream& out) {
    out << "# Society\n";
    out << "Peasants: " << peasants << "\n";
    out << "Merchants: " << merchants << "\n";
    out << "Nobles: " << nobles << "\n";
}

void Society::loadFromFile(ifstream& in) {
    readField(in, "Peasants", peasants);
    readField(in, "Merchants", merchants);
    readField(in, "Nobles", nobles);
}

Society::~Society() {
    cout << "Society destroyed.\n";
}
