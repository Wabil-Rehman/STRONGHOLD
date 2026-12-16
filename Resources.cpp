#include "Stronghold.h"

using namespace std;

Resources::Resources() {
    food = 500;
    wood = 200;
    stone = 100;
    iron = 60;
}

void Resources::gatherResources(int f, int w, int s, int i) {
    if (f >= 0 && w >= 0 && s >= 0 && i >= 0) {
        addResources(f, w, s, i);
        cout << "Resources gathered: Food: " << f << ", Wood: " << w << ", Stone: " << s << ", Iron: " << i << "\n";
    }
    else {
        cout << "Invalid resource amounts.\n";
    }
}

void Resources::addResources(int f, int w, int s, int i) {
    food += f;
    wood += w;
    stone += s;
    iron += i;
}

void Resources::consumeResources(int f, int w, int s, int i) {
    food = max(0, food - f);
    wood = max(0, wood - w);
    stone = max(0, stone - s);
    iron = max(0, iron - i);
}

void Resources::saveToFile(ofstream& out) {
    out << "# Resources\n";
    out << "Food: " << food << "\n";
    out << "Wood: " << wood << "\n";
    out << "Stone: " << stone << "\n";
    out << "Iron: " << iron << "\n";
}

void Resources::loadFromFile(ifstream& in) {
    readField(in, "Food", food);
    readField(in, "Wood", wood);
    readField(in, "Stone", stone);
    readField(in, "Iron", iron);
    food = max(0, food);
    wood = max(0, wood);
    stone = max(0, stone);
    iron = max(0, iron);
}

Resources::~Resources() {
    cout << "Resources destroyed.\n";
}
