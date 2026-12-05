// Bank Management Application
// Console-based banking simulation using Object-Oriented Programming
// (encapsulation, inheritance, polymorphism, abstraction) and file handling.

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <memory>
#include <string>
#include <iomanip>
#include <limits>
#include <cmath>
#include <cstdint>
#include <random>
using namespace std;

const string DATA_FILE = "accounts.dat";
const int MAX_PIN_ATTEMPTS = 3;

// ---------- Helpers ----------

// Money is stored as a whole number of paise to avoid floating-point errors.
string formatMoney(long long paise) {
    ostringstream os;
    os << "Rs. " << paise / 100 << "." << setw(2) << setfill('0') << paise % 100;
    return os.str();
}

string readLine(const string &prompt) {
    string s;
    while (true) {
        cout << prompt;
        getline(cin, s);
        if (!s.empty()) return s;
        cout << "Input cannot be empty.\n";
    }
}

int readInt(const string &prompt) {
    while (true) {
        string s = readLine(prompt);
        try {
            size_t pos;
            int v = stoi(s, &pos);
            if (pos == s.size()) return v;
        } catch (...) {}
        cout << "Invalid input. Please enter a number.\n";
    }
}

// Reads an amount such as 1500 or 1500.75 and returns it in paise.
long long readAmount(const string &prompt, bool allowZero = false) {
    while (true) {
        string s = readLine(prompt);
        try {
            size_t pos;
            double v = stod(s, &pos);
            if (pos == s.size() && v >= 0 && v < 1e11 && (allowZero || v > 0))
                return llround(v * 100);
        } catch (...) {}
        cout << "Invalid amount. Enter a positive number.\n";
    }
}

string readPin(const string &prompt) {
    while (true) {
        string s = readLine(prompt);
        bool ok = s.size() == 4;
        for (char c : s) if (c < '0' || c > '9') ok = false;
        if (ok) return s;
        cout << "PIN must be exactly 4 digits.\n";
    }
}

// ---------- Account hierarchy ----------

class Account {
protected:
    int accNo;
    string name;
    string salt;
    uint64_t pinHash;
    long long balance; // in paise

public:
    Account(int no, const string &n, const string &s, uint64_t h, long long bal)
        : accNo(no), name(n), salt(s), pinHash(h), balance(bal) {}
    virtual ~Account() {}

    virtual string type() const = 0;             // abstract
    virtual long long minBalance() const = 0;    // abstract

    // Salted, iterated FNV-1a hash of the PIN so the PIN itself is never stored.
    // Educational only: real systems should use bcrypt / Argon2.
    static uint64_t hashPin(const string &salt, const string &pin) {
        uint64_t h = 1469598103934665603ULL;
        string data = salt + pin;
        for (int round = 0; round < 1000; round++)
            for (unsigned char c : data) {
                h ^= c;
                h *= 1099511628211ULL;
            }
        return h;
    }

    static string makeSalt() {
        random_device rd;
        ostringstream os;
        os << hex << setw(8) << setfill('0') << rd() << setw(8) << rd();
        return os.str();
    }

    bool verifyPin(const string &pin) const { return hashPin(salt, pin) == pinHash; }

    void deposit(long long amt) { balance += amt; }

    bool withdraw(long long amt) {
        if (balance - amt < minBalance()) return false;
        balance -= amt;
        return true;
    }

    int getAccNo() const { return accNo; }
    const string &getName() const { return name; }
    long long getBalance() const { return balance; }

    string serialize() const {
        ostringstream os;
        os << type() << '|' << accNo << '|' << name << '|' << salt << '|'
           << pinHash << '|' << balance;
        return os.str();
    }
};

class SavingsAccount : public Account {
public:
    using Account::Account;
    string type() const override { return "SAVINGS"; }
    long long minBalance() const override { return 50000; } // Rs. 500
};

class CurrentAccount : public Account {
public:
    using Account::Account;
    string type() const override { return "CURRENT"; }
    long long minBalance() const override { return 0; }
};

// ---------- Bank (manages accounts and persistence) ----------

class Bank {
    vector<unique_ptr<Account>> accounts;

    int nextAccNo() const {
        int mx = 1000;
        for (const auto &a : accounts) mx = max(mx, a->getAccNo());
        return mx + 1;
    }

public:
    Bank() { load(); }

    void load() {
        accounts.clear();
        ifstream in(DATA_FILE);
        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            string type, no, name, salt, hash, bal;
            getline(ss, type, '|');
            getline(ss, no, '|');
            getline(ss, name, '|');
            getline(ss, salt, '|');
            getline(ss, hash, '|');
            getline(ss, bal, '|');
            try {
                int accNo = stoi(no);
                uint64_t h = stoull(hash);
                long long b = stoll(bal);
                if (type == "SAVINGS")
                    accounts.push_back(unique_ptr<Account>(new SavingsAccount(accNo, name, salt, h, b)));
                else if (type == "CURRENT")
                    accounts.push_back(unique_ptr<Account>(new CurrentAccount(accNo, name, salt, h, b)));
            } catch (...) {
                // skip corrupted record
            }
        }
    }

    bool save() const {
        ofstream out(DATA_FILE, ios::trunc);
        if (!out) {
            cout << "Error: could not write to " << DATA_FILE << "\n";
            return false;
        }
        for (const auto &a : accounts) out << a->serialize() << '\n';
        return true;
    }

    Account *find(int accNo) {
        for (auto &a : accounts)
            if (a->getAccNo() == accNo) return a.get();
        return nullptr;
    }

    void createAccount() {
        cout << "\n--- Create New Account ---\n";
        string name = readLine("Customer name: ");
        for (char &c : name) if (c == '|') c = ' ';

        int t;
        do {
            t = readInt("Account type (1 = Savings [min balance Rs. 500], 2 = Current): ");
        } while (t != 1 && t != 2);

        string pin = readPin("Set a 4-digit PIN: ");
        string confirm = readPin("Confirm PIN: ");
        if (pin != confirm) {
            cout << "PINs do not match. Account not created.\n";
            return;
        }

        long long minBal = (t == 1) ? 50000 : 0;
        long long opening;
        while (true) {
            opening = readAmount("Opening deposit: ", true);
            if (opening >= minBal) break;
            cout << "Opening deposit must be at least " << formatMoney(minBal) << ".\n";
        }

        string salt = Account::makeSalt();
        uint64_t h = Account::hashPin(salt, pin);
        int no = nextAccNo();
        if (t == 1)
            accounts.push_back(unique_ptr<Account>(new SavingsAccount(no, name, salt, h, opening)));
        else
            accounts.push_back(unique_ptr<Account>(new CurrentAccount(no, name, salt, h, opening)));

        if (save()) cout << "Account created successfully. Your account number is " << no << ".\n";
    }

    Account *login() {
        int no = readInt("\nAccount number: ");
        Account *acc = find(no);
        if (!acc) {
            cout << "Account not found.\n";
            return nullptr;
        }
        for (int attempt = 1; attempt <= MAX_PIN_ATTEMPTS; attempt++) {
            string pin = readPin("Enter PIN: ");
            if (acc->verifyPin(pin)) {
                cout << "Welcome, " << acc->getName() << "!\n";
                return acc;
            }
            cout << "Incorrect PIN (" << attempt << "/" << MAX_PIN_ATTEMPTS << ").\n";
        }
        cout << "Too many failed attempts. Returning to main menu.\n";
        return nullptr;
    }

    void accountMenu(Account *acc) {
        int choice;
        do {
            cout << "\n--- Account " << acc->getAccNo() << " (" << acc->type() << ") ---\n"
                 << "1. Deposit\n2. Withdraw\n3. Check Balance\n4. Logout\n";
            choice = readInt("Enter your choice: ");
            switch (choice) {
                case 1: {
                    long long amt = readAmount("Amount to deposit: ");
                    acc->deposit(amt);
                    if (save()) cout << "Deposited " << formatMoney(amt) << ". New balance: "
                                     << formatMoney(acc->getBalance()) << "\n";
                    break;
                }
                case 2: {
                    long long amt = readAmount("Amount to withdraw: ");
                    if (acc->withdraw(amt)) {
                        if (save()) cout << "Withdrew " << formatMoney(amt) << ". New balance: "
                                         << formatMoney(acc->getBalance()) << "\n";
                    } else {
                        cout << "Insufficient funds. A minimum balance of "
                             << formatMoney(acc->minBalance()) << " must be maintained.\n";
                    }
                    break;
                }
                case 3:
                    cout << "Current balance: " << formatMoney(acc->getBalance()) << "\n";
                    break;
                case 4:
                    cout << "Logged out.\n";
                    break;
                default:
                    cout << "Invalid choice. Try again.\n";
            }
        } while (choice != 4);
    }
};

// ---------- Main ----------

int main() {
    Bank bank;
    int choice;
    do {
        cout << "\n===== Bank Management Application =====\n"
             << "1. Create Account\n2. Login\n3. Exit\n";
        choice = readInt("Enter your choice: ");
        switch (choice) {
            case 1: bank.createAccount(); break;
            case 2: {
                Account *acc = bank.login();
                if (acc) bank.accountMenu(acc);
                break;
            }
            case 3: cout << "Thank you for banking with us. Goodbye!\n"; break;
            default: cout << "Invalid choice. Try again.\n";
        }
    } while (choice != 3);
    return 0;
}
