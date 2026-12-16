#include "Stronghold.h"
#include <sstream>

using namespace std;

static const Terrain LAND[Map::MAP_SIZE][Map::MAP_SIZE] = {
    { MOUNTAINS, VILLAGE, OAKS, MEADOW, MOUNTAINS },
    { OAKS, MEADOW, LAKE, PINES, VILLAGE },
    { FIELDS, PINES, OAKS, MEADOW, OAKS },
    { VILLAGE, MEADOW, FIELDS, LAKE, PINES },
    { MEADOW, OAKS, FIELDS, VILLAGE, MOUNTAINS }
};

Terrain Map::getTerrain(int x, int y) { return LAND[x][y]; }

// What one tile gives its owner every turn
Goods Map::yieldOf(Terrain t) {
    switch (t) {
    case FIELDS: return Goods(40);
    case LAKE: return Goods(30);
    case MEADOW: return Goods(20);
    case PINES: return Goods(0, 25);
    case OAKS: return Goods(0, 25);
    case MOUNTAINS: return Goods(0, 0, 20, 10);
    default: return Goods(0, 0, 0, 0, 40); // village
    }
}

string Map::nameOf(Terrain t) {
    static const char* names[7] = { "Wheat fields", "Pine forest", "Oak forest", "Mountains", "Lake", "Village", "Meadow" };
    return names[t];
}

Map::Map() {
    for (int i = 0; i < MAP_SIZE; i++) {
        for (int j = 0; j < MAP_SIZE; j++) {
            grid[i][j] = -1;
        }
    }
    for (int i = 0; i < 4; i++) {
        playerPositions[i].x = -1;
        playerPositions[i].y = -1;
    }
}

// Puts every player on a random tile, at least three steps apart if possible
void Map::initialize(int numPlayers) {
    for (int i = 0; i < numPlayers; i++) {
        int x, y, tries = 0;
        bool validPosition;
        do {
            x = rand() % MAP_SIZE;
            y = rand() % MAP_SIZE;
            int distance = tries < 200 ? 3 : tries < 400 ? 2 : 1;
            validPosition = true;
            for (int j = 0; j < i; j++) {
                if (abs(x - playerPositions[j].x) + abs(y - playerPositions[j].y) < distance) validPosition = false;
            }
            tries++;
        } while (!validPosition);
        grid[x][y] = i;
        playerPositions[i].x = x;
        playerPositions[i].y = y;
    }
}

int Map::playerAt(int x, int y) {
    for (int i = 0; i < 4; i++) {
        if (playerPositions[i].x == x && playerPositions[i].y == y) return i;
    }
    return -1;
}

bool Map::canMove(int playerId, int newX, int newY) {
    if (playerId < 0 || playerId >= 4 || newX < 0 || newX >= MAP_SIZE || newY < 0 || newY >= MAP_SIZE) {
        return false;
    }
    if (playerPositions[playerId].x == -1) return false;
    int steps = abs(newX - playerPositions[playerId].x) + abs(newY - playerPositions[playerId].y);
    return steps == 1 && playerAt(newX, newY) == -1;
}

// The player keeps the land they leave and claims the land they enter
void Map::movePlayer(int playerId, int newX, int newY) {
    if (!canMove(playerId, newX, newY)) {
        cout << "Invalid move.\n";
        return;
    }
    int owner = grid[newX][newY];
    string land = nameOf(getTerrain(newX, newY));
    if (owner == playerId) {
        cout << "Moved back to your own land: " << land << ".\n";
    }
    else if (owner == -1) {
        cout << "* Player " << playerId << " claims new land: " << land << ".\n";
    }
    else {
        cout << "* Player " << playerId << " seizes land from Player " << owner << ": " << land << ".\n";
    }
    grid[newX][newY] = playerId;
    playerPositions[playerId].x = newX;
    playerPositions[playerId].y = newY;
}

bool Map::captureLand(int winnerId, int loserId) {
    int choices = 0, pickX = -1, pickY = -1;
    for (int i = 0; i < MAP_SIZE; i++) {
        for (int j = 0; j < MAP_SIZE; j++) {
            if (grid[i][j] != loserId || playerAt(i, j) != -1) continue;
            choices++;
            if (rand() % choices == 0) { // every tile has the same chance
                pickX = i;
                pickY = j;
            }
        }
    }
    if (choices == 0) return false;
    grid[pickX][pickY] = winnerId;
    cout << "* Player " << winnerId << " takes land from Player " << loserId << ": " << nameOf(getTerrain(pickX, pickY)) << ".\n";
    return true;
}

void Map::removePlayer(int playerId, int newOwner) {
    for (int i = 0; i < MAP_SIZE; i++) {
        for (int j = 0; j < MAP_SIZE; j++) {
            if (grid[i][j] == playerId) grid[i][j] = newOwner;
        }
    }
    playerPositions[playerId].x = -1;
    playerPositions[playerId].y = -1;
}

bool Map::areAdjacent(int player1Id, int player2Id) {
    if (player1Id < 0 || player1Id >= 4 || player2Id < 0 || player2Id >= 4) {
        return false;
    }
    int x1 = playerPositions[player1Id].x;
    int y1 = playerPositions[player1Id].y;
    int x2 = playerPositions[player2Id].x;
    int y2 = playerPositions[player2Id].y;
    if (x1 == -1 || y1 == -1 || x2 == -1 || y2 == -1) {
        return false;
    }
    return abs(x1 - x2) + abs(y1 - y2) == 1;
}

int Map::countLand(int playerId) {
    int count = 0;
    for (int i = 0; i < MAP_SIZE; i++) {
        for (int j = 0; j < MAP_SIZE; j++) {
            if (grid[i][j] == playerId) count++;
        }
    }
    return count;
}

Goods Map::landYield(int playerId) {
    Goods sum;
    for (int i = 0; i < MAP_SIZE; i++) {
        for (int j = 0; j < MAP_SIZE; j++) {
            if (grid[i][j] != playerId) continue;
            Goods g = yieldOf(getTerrain(i, j));
            sum.food += g.food;
            sum.wood += g.wood;
            sum.stone += g.stone;
            sum.iron += g.iron;
            sum.gold += g.gold;
        }
    }
    return sum;
}

void Map::saveToFile(ofstream& outFile) {
    outFile << "# Map\n";
    outFile << "Grid: ";
    for (int i = 0; i < MAP_SIZE; i++) {
        for (int j = 0; j < MAP_SIZE; j++) {
            outFile << grid[i][j] << " ";
        }
    }
    outFile << "\n";
    for (int i = 0; i < 4; i++) {
        outFile << "Player" << i << "_X: " << playerPositions[i].x << "\n";
        outFile << "Player" << i << "_Y: " << playerPositions[i].y << "\n";
    }
    outFile << "\n";
}

void Map::loadFromFile(ifstream& inFile) {
    string numbers;
    readField(inFile, "Grid", numbers);
    istringstream row(numbers);
    for (int i = 0; i < MAP_SIZE; i++) {
        for (int j = 0; j < MAP_SIZE; j++) {
            row >> grid[i][j];
        }
    }
    for (int i = 0; i < 4; i++) {
        string label = "Player" + to_string(i);
        readField(inFile, label + "_X", playerPositions[i].x);
        readField(inFile, label + "_Y", playerPositions[i].y);
    }
}

Map::~Map() {
    cout << "Map destroyed.\n";
}
