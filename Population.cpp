#include "Stronghold.h"

using namespace std;

Population::Population() {
    total = 200;
    sick = 0;
    rebels = 0;
    foodLevel = 60;
    shelterLevel = 60;
}

void Population::setLevels(int food, int shelter) {
    foodLevel = max(0, min(100, food));
    shelterLevel = max(0, min(100, shelter));
}

// Hunger and cold make people sick. When both needs are met, the sick recover.
int Population::sicknessChange(int food, int shelter) {
    int change = 0;
    if (food < 50) change += 10;
    if (shelter < 50) change += 5;
    if (change == 0) change = -10;
    return max(-sick, change);
}

int Population::birthsWith(int food, int shelter) {
    if (food < 50 || shelter < 50) return 0;
    return total * (food + shelter) / 4000; // 2.5% to 5% of the people
}

int Population::deathsWith(int food, int shelter, bool war) {
    int deaths = (sick + sicknessChange(food, shelter)) / 2;
    if (food < 20) deaths += total / 10; // famine
    if (war) deaths += 10;
    return min(total, deaths);
}

int Population::rebelChange(int approval) {
    if (approval < 40) return 10;
    if (approval >= 60) return -min(rebels, 10);
    return 0;
}

void Population::updatePopulation(int food, int shelter, bool war, int approval) {
    int births = birthsWith(food, shelter), deaths = deathsWith(food, shelter, war);
    sick += sicknessChange(food, shelter);
    total = max(0, total + births - deaths);
    sick = min(sick, total);
    addRebels(rebelChange(approval));
}

void Population::saveToFile(ofstream& out) {
    out << "# Population\n";
    out << "Total: " << total << "\n";
    out << "Sick: " << sick << "\n";
    out << "Rebels: " << rebels << "\n";
    out << "FoodLevel: " << foodLevel << "\n";
    out << "ShelterLevel: " << shelterLevel << "\n";
}

void Population::loadFromFile(ifstream& in) {
    readField(in, "Total", total);
    readField(in, "Sick", sick);
    readField(in, "Rebels", rebels);
    readField(in, "FoodLevel", foodLevel);
    readField(in, "ShelterLevel", shelterLevel);
    total = max(0, total);
    sick = max(0, sick);
    rebels = max(0, rebels);
    setLevels(foodLevel, shelterLevel);
}

Population::~Population() {
    cout << "Population destroyed.\n";
}
