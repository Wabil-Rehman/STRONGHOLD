#include "Stronghold.h"

using namespace std;

TradeOffer::TradeOffer() : senderId(-1), recipientId(-1), offerFood(0), offerWood(0), offerStone(0), offerIron(0),
requestFood(0), requestWood(0), requestStone(0), requestIron(0), smuggling(false), active(false) {
}

Market::Market() : offerCount(0) {}

void Market::proposeTrade(int senderId, int recipientId, int offerF, int offerW, int offerS, int offerI,
    int requestF, int requestW, int requestS, int requestI, bool smuggling) {
    // Reuse the slot of a finished offer before taking a new one
    int slot = 0;
    while (slot < offerCount && offers[slot].active) slot++;
    if (slot < MAX_OFFERS && senderId != recipientId &&
        offerF >= 0 && offerW >= 0 && offerS >= 0 && offerI >= 0 &&
        requestF >= 0 && requestW >= 0 && requestS >= 0 && requestI >= 0) {
        offers[slot].senderId = senderId;
        offers[slot].recipientId = recipientId;
        offers[slot].offerFood = offerF;
        offers[slot].offerWood = offerW;
        offers[slot].offerStone = offerS;
        offers[slot].offerIron = offerI;
        offers[slot].requestFood = requestF;
        offers[slot].requestWood = requestW;
        offers[slot].requestStone = requestS;
        offers[slot].requestIron = requestI;
        offers[slot].smuggling = smuggling;
        offers[slot].active = true;
        if (slot == offerCount) offerCount++;
        cout << "Trade offer sent to Player " << recipientId << ".\n";
    }
    else {
        cout << "Cannot propose trade: invalid parameters or offer limit reached.\n";
    }
}

void Market::acceptTrade(int offerIndex, Player* players, Diplomacy* diplomacy) {
    if (offerIndex < 0 || offerIndex >= offerCount || !offers[offerIndex].active) {
        cout << "Invalid trade offer.\n";
        return;
    }
    TradeOffer& offer = offers[offerIndex];
    Player& sender = players[offer.senderId];
    Player& recipient = players[offer.recipientId];

    if (sender.resources->hasResources(offer.offerFood, offer.offerWood, offer.offerStone, offer.offerIron) &&
        recipient.resources->hasResources(offer.requestFood, offer.requestWood, offer.requestStone, offer.requestIron)) {
        if (offer.smuggling && (rand() % 100) < 30) {
            cout << "* Smuggling between Player " << offer.senderId << " and Player " << offer.recipientId << " is uncovered! Half of the goods are seized.\n";
            sender.resources->consumeResources(offer.offerFood / 2, offer.offerWood / 2, offer.offerStone / 2, offer.offerIron / 2);
            recipient.resources->consumeResources(offer.requestFood / 2, offer.requestWood / 2, offer.requestStone / 2, offer.requestIron / 2);
            sender.leadership->changeApproval(-10);
            recipient.leadership->changeApproval(-10);
            diplomacy->breakTreaties(offer.senderId, offer.recipientId);
        }
        else {
            // Customs keep a tenth of open trades. Smugglers and trade treaty partners don't pay.
            int arrives = (offer.smuggling || diplomacy->hasTreaty(offer.senderId, offer.recipientId, "Trade")) ? 100 : 90;
            sender.resources->consumeResources(offer.offerFood, offer.offerWood, offer.offerStone, offer.offerIron);
            recipient.resources->consumeResources(offer.requestFood, offer.requestWood, offer.requestStone, offer.requestIron);
            recipient.resources->addResources(offer.offerFood * arrives / 100, offer.offerWood * arrives / 100,
                offer.offerStone * arrives / 100, offer.offerIron * arrives / 100);
            sender.resources->addResources(offer.requestFood * arrives / 100, offer.requestWood * arrives / 100,
                offer.requestStone * arrives / 100, offer.requestIron * arrives / 100);
            cout << "Trade with Player " << offer.senderId << " completed.\n";
        }
        offer.active = false;
    }
    else {
        cout << "One side no longer has the goods for this trade.\n";
    }
}

void Market::declineTrade(int offerIndex) {
    if (offerIndex >= 0 && offerIndex < offerCount && offers[offerIndex].active) {
        offers[offerIndex].active = false;
        cout << "Trade offer from Player " << offers[offerIndex].senderId << " declined.\n";
    }
}

bool Market::cancelOffers(int playerId) {
    bool found = false;
    for (int i = 0; i < offerCount; i++) {
        if (offers[i].active && (offers[i].senderId == playerId || offers[i].recipientId == playerId)) {
            offers[i].active = false;
            found = true;
        }
    }
    return found;
}

void Market::saveToFile(ofstream& outFile) {
    outFile << "# Market\n";
    int activeCount = 0;
    for (int i = 0; i < offerCount; i++) {
        if (offers[i].active) activeCount++;
    }
    outFile << "OfferCount: " << activeCount << "\n";
    int n = 0; // saved entries are numbered 0, 1, 2... with no gaps
    for (int i = 0; i < offerCount; i++) {
        if (offers[i].active) {
            outFile << "Offer" << n << "_Sender: " << offers[i].senderId << "\n";
            outFile << "Offer" << n << "_Recipient: " << offers[i].recipientId << "\n";
            outFile << "Offer" << n << "_Food: " << offers[i].offerFood << "\n";
            outFile << "Offer" << n << "_Wood: " << offers[i].offerWood << "\n";
            outFile << "Offer" << n << "_Stone: " << offers[i].offerStone << "\n";
            outFile << "Offer" << n << "_Iron: " << offers[i].offerIron << "\n";
            outFile << "Offer" << n << "_RequestFood: " << offers[i].requestFood << "\n";
            outFile << "Offer" << n << "_RequestWood: " << offers[i].requestWood << "\n";
            outFile << "Offer" << n << "_RequestStone: " << offers[i].requestStone << "\n";
            outFile << "Offer" << n << "_RequestIron: " << offers[i].requestIron << "\n";
            outFile << "Offer" << n << "_Smuggling: " << offers[i].smuggling << "\n";
            n++;
        }
    }
    outFile << "\n";
}

void Market::loadFromFile(ifstream& inFile) {
    readField(inFile, "OfferCount", offerCount);
    offerCount = max(0, min(+MAX_OFFERS, offerCount));
    for (int i = 0; i < offerCount; i++) {
        string label = "Offer" + to_string(i);
        readField(inFile, label + "_Sender", offers[i].senderId);
        readField(inFile, label + "_Recipient", offers[i].recipientId);
        readField(inFile, label + "_Food", offers[i].offerFood);
        readField(inFile, label + "_Wood", offers[i].offerWood);
        readField(inFile, label + "_Stone", offers[i].offerStone);
        readField(inFile, label + "_Iron", offers[i].offerIron);
        readField(inFile, label + "_RequestFood", offers[i].requestFood);
        readField(inFile, label + "_RequestWood", offers[i].requestWood);
        readField(inFile, label + "_RequestStone", offers[i].requestStone);
        readField(inFile, label + "_RequestIron", offers[i].requestIron);
        readField(inFile, label + "_Smuggling", offers[i].smuggling);
        offers[i].active = true;
    }
}

Market::~Market() {
    cout << "Market system destroyed.\n";
}
