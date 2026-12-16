#include "Stronghold.h"

using namespace std;

Leadership::Leadership() {
    currentLeader = "King";
    policy = "Peace";
    approval = 70;
}

void Leadership::electNewLeader(string name) {
    if (!name.empty()) {
        currentLeader = name;
        cout << "New leader crowned: " << currentLeader << "\n";
    }
    else {
        cout << "Invalid leader name.\n";
    }
}

void Leadership::changePolicy(string newPolicy) {
    if (!newPolicy.empty()) {
        policy = newPolicy;
        cout << "New policy: " << policy << "\n";
    }
    else {
        cout << "Invalid policy.\n";
    }
}

void Leadership::saveToFile(ofstream& out) {
    out << "# Leadership\n";
    out << "Leader: " << currentLeader << "\n";
    out << "Policy: " << policy << "\n";
    out << "Approval: " << approval << "\n";
}

void Leadership::loadFromFile(ifstream& in) {
    readField(in, "Leader", currentLeader);
    readField(in, "Policy", policy);
    readField(in, "Approval", approval);
    changeApproval(0); // keeps it between 0 and 100
}

Leadership::~Leadership() {
    cout << "Leadership system destroyed.\n";
}
