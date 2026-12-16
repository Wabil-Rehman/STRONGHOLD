#include "Stronghold.h"

using namespace std;

Bank::Bank() {
    treasury = 2000.0f;
    loanDebt = 1000.0f;
    interestRate = 0.05f;
}

void Bank::takeLoan(float amount) {
    if (amount > 0 && loanDebt + amount <= MAX_DEBT) {
        loanDebt += amount;
        treasury += amount;
        cout << "Loan taken: " << amount << ". Current debt: " << loanDebt << ".\n";
    }
    else {
        cout << "The bank won't lend that much.\n";
    }
}

void Bank::repayLoan(float amount) {
    if (amount > 0 && amount <= loanDebt && amount <= treasury) {
        loanDebt -= amount;
        treasury -= amount;
        cout << "Loan repaid: " << amount << ". Remaining debt: " << loanDebt << ".\n";
    }
    else {
        cout << "Invalid repayment amount or insufficient funds.\n";
    }
}

void Bank::saveToFile(ofstream& out) {
    out << "# Bank\n";
    out << "Treasury: " << treasury << "\n";
    out << "LoanDebt: " << loanDebt << "\n";
    out << "InterestRate: " << interestRate << "\n";
}

void Bank::loadFromFile(ifstream& in) {
    readField(in, "Treasury", treasury);
    readField(in, "LoanDebt", loanDebt);
    readField(in, "InterestRate", interestRate);
    treasury = max(0.0f, treasury);
    loanDebt = max(0.0f, loanDebt);
    interestRate = max(0.0f, interestRate);
}

Bank::~Bank() {
    cout << "Bank destroyed.\n";
}
