#include "Stronghold.h"

using namespace std;

Economy::Economy() {
    income = 0.0f;
    expenditure = 0.0f;
    taxRate = 0.1f;
}

void Economy::saveToFile(ofstream& out) {
    out << "# Economy\n";
    out << "Income: " << income << "\n";
    out << "Expenditure: " << expenditure << "\n";
    out << "TaxRate: " << taxRate << "\n";
}

void Economy::loadFromFile(ifstream& in) {
    readField(in, "Income", income);
    readField(in, "Expenditure", expenditure);
    readField(in, "TaxRate", taxRate);
    income = max(0.0f, income);
    expenditure = max(0.0f, expenditure);
    setTaxRate(taxRate);
}

Economy::~Economy() {
    cout << "Economy system destroyed.\n";
}
