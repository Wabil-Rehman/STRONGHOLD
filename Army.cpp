#include "Stronghold.h"

using namespace std;

Army::Army() {
    soldiers = 100;
    trained = 0;
    morale = 100;
    food = 200;
}

void Army::recruit(int people, Population* pop) {
    if (people < 0) {
        cout << "Cannot recruit negative people.\n";
        return;
    }
    if (pop->getTotal() >= people) {
        soldiers += people;
        pop->setTotal(pop->getTotal() - people);
        cout << people << " soldiers recruited.\n";
    }
    else {
        cout << "Not enough population to recruit.\n";
    }
}

void Army::train() {
    int recruits = min(10, soldiers - trained);
    if (recruits > 0 && food >= TRAIN_FOOD) {
        trained += recruits;
        food -= TRAIN_FOOD;
        cout << recruits << " soldiers trained. The army has " << food << " food left.\n";
    }
    else {
        cout << "Not enough food or untrained soldiers.\n";
    }
}

void Army::feed(int rations) {
    if (rations > 0) {
        int before = morale;
        food += rations;
        changeMorale(rations / 10);
        cout << "Sent " << rations << " food to the army. Morale rose by " << morale - before << ".\n";
    }
}

// Hungry soldiers lose heart, and some go home
void Army::eat() {
    int change = moraleChange();
    if (change < 0) {
        int deserters = soldiers / 10;
        food = 0;
        reduceSoldiers(deserters);
        cout << "The army went hungry. " << deserters << " soldiers deserted.\n";
    }
    else {
        food -= mealsNeeded();
    }
    changeMorale(change);
}

// Trained soldiers fall in the same proportion as the rest
void Army::reduceSoldiers(int amount) {
    amount = max(0, min(soldiers, amount));
    if (soldiers > 0) trained -= trained * amount / soldiers;
    soldiers -= amount;
    trained = min(trained, soldiers);
}

void Army::saveToFile(ofstream& out) {
    out << "# Army\n";
    out << "Soldiers: " << soldiers << "\n";
    out << "Trained: " << trained << "\n";
    out << "Morale: " << morale << "\n";
    out << "Food: " << food << "\n";
}

void Army::loadFromFile(ifstream& in) {
    readField(in, "Soldiers", soldiers);
    readField(in, "Trained", trained);
    readField(in, "Morale", morale);
    readField(in, "Food", food);
    soldiers = max(0, soldiers);
    trained = max(0, min(soldiers, trained));
    morale = max(0, min(100, morale));
    food = max(0, food);
}

Army::~Army() {
    cout << "Army destroyed.\n";
}
