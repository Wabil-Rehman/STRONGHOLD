#include "Stronghold.h"

using namespace std;

Message::Message() : senderId(-1), recipientId(-1), content(""), active(false) {}

Communication::Communication() : messageCount(0) {}

void Communication::sendMessage(int senderId, int recipientId, string content) {
    if (senderId != recipientId && !content.empty()) {
        if (messageCount == MAX_MESSAGES) { // full: drop the oldest message
            for (int i = 1; i < MAX_MESSAGES; i++) {
                messages[i - 1] = messages[i];
            }
            messageCount--;
        }
        messages[messageCount].senderId = senderId;
        messages[messageCount].recipientId = recipientId;
        messages[messageCount].content = content;
        messages[messageCount].active = true;
        messageCount++;
        cout << "Letter sent to Player " << recipientId << ".\n";
    }
    else {
        cout << "Cannot send message: invalid recipient, or empty content.\n";
    }
}

void Communication::saveToFile(ofstream& outFile) {
    outFile << "# Communication\n";
    outFile << "MessageCount: " << messageCount << "\n";
    for (int i = 0; i < messageCount; i++) {
        outFile << "Message" << i << "_Sender: " << messages[i].senderId << "\n";
        outFile << "Message" << i << "_Recipient: " << messages[i].recipientId << "\n";
        outFile << "Message" << i << "_Content: " << messages[i].content << "\n";
    }
    outFile << "\n";
}

void Communication::loadFromFile(ifstream& inFile) {
    readField(inFile, "MessageCount", messageCount);
    messageCount = max(0, min(+MAX_MESSAGES, messageCount));
    for (int i = 0; i < messageCount; i++) {
        string label = "Message" + to_string(i);
        readField(inFile, label + "_Sender", messages[i].senderId);
        readField(inFile, label + "_Recipient", messages[i].recipientId);
        readField(inFile, label + "_Content", messages[i].content);
        messages[i].active = true;
    }
}

Communication::~Communication() {
    cout << "Communication system destroyed.\n";
}
