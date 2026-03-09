#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>

using namespace std;

// ────────────────────────────────────────────
//  ENCRYPTION  (Reverse + two-pass XOR: 0xFF then 0x55)
// ────────────────────────────────────────────
const unsigned char XOR_KEY1 = 0xFF;
const unsigned char XOR_KEY2 = 0x55;

string encrypt(const string& data) {
    string result = data;
    reverse(result.begin(), result.end());         // Step 1: reverse
    for (char& c : result) c ^= XOR_KEY1;         // Step 2: first XOR pass (0xFF)
    for (char& c : result) c ^= XOR_KEY2;         // Step 3: second XOR pass (0x55)
    return result;
}

string decrypt(const string& data) {
    string result = data;
    for (char& c : result) c ^= XOR_KEY2;         // Step 1: undo second pass
    for (char& c : result) c ^= XOR_KEY1;         // Step 2: undo first pass
    reverse(result.begin(), result.end());         // Step 3: undo reverse
    return result;
}

// ────────────────────────────────────────────
//  PKR FORMATTER  e.g. 50000 -> Rs. 50,000
// ────────────────────────────────────────────
string pkr(double amount) {
    long long val = (long long)amount;
    string s      = to_string(val);
    string result;
    int len   = s.length();
    int first = len % 3 == 0 ? 3 : len % 3;
    int i = 0;
    result += s.substr(0, first);
    i = first;
    while (i < len) {
        result += "," + s.substr(i, 3);
        i += 3;
    }
    return "Rs. " + result;
}

// ────────────────────────────────────────────
//  ACCOUNT CLASS
// ────────────────────────────────────────────
class Account {
private:
    int            id;
    string         name;
    string         pin;
    double         balance;
    vector<string> history;

public:
    Account(int id, const string& name, const string& pin, double balance)
        : id(id), name(name), pin(pin), balance(balance) {}

    int    getId()      const { return id; }
    string getName()    const { return name; }
    double getBalance() const { return balance; }

    bool checkPin(const string& p) const { return pin == p; }

    void deposit(double amount) {
        balance += amount;
        history.push_back("+ Deposit     " + pkr(amount));
        cout << "\n  Deposited " << pkr(amount)
             << "  --  Balance: " << pkr(balance) << "\n";
    }

    bool withdraw(double amount) {
        if (amount > balance) {
            cout << "\n  Insufficient funds.\n";
            return false;
        }
        balance -= amount;
        history.push_back("- Withdrawal  " + pkr(amount));
        cout << "\n  Withdrawn " << pkr(amount)
             << "  --  Balance: " << pkr(balance) << "\n";
        return true;
    }

    bool transfer(Account& target, double amount) {
        if (amount > balance) {
            cout << "\n  Insufficient funds for this transfer.\n";
            return false;
        }
        balance        -= amount;
        target.balance += amount;
        history.push_back("-> Sent to   " + target.name + "   " + pkr(amount));
        target.history.push_back("<- Received  " + name + "   " + pkr(amount));
        cout << "\n  Transferred " << pkr(amount) << " to " << target.name << ".\n";
        return true;
    }

    void showHistory() const {
        cout << "\n  -- Transaction History: " << name << " --\n";
        if (history.empty()) {
            cout << "  No transactions on record.\n";
            return;
        }
        for (const auto& h : history) cout << "  " << h << "\n";
    }

    void display() const {
        cout << "  [" << id << "]  " << name
             << "  --  " << pkr(balance) << "\n";
    }

    string serialize() const {
        string s;
        s += to_string(id)                   + "\n";
        s += name                            + "\n";
        s += pin                             + "\n";
        s += to_string(balance)              + "\n";
        s += to_string((int)history.size())  + "\n";
        for (const auto& h : history) s += h + "\n";
        s += "---\n";
        return s;
    }

    void loadFields(const string& _name, const string& _pin,
                    double _balance, const vector<string>& _hist) {
        name    = _name;
        pin     = _pin;
        balance = _balance;
        history = _hist;
    }
};

// ────────────────────────────────────────────
//  FILE HELPERS
// ────────────────────────────────────────────
const string FILE_NAME = "accounts.dat";

void saveToFile(const vector<Account*>& accounts) {
    string raw;
    for (const auto* a : accounts) raw += a->serialize();

    ofstream out(FILE_NAME, ios::binary);
    if (!out) { cout << "  Could not open file for writing.\n"; return; }
    out << encrypt(raw);
    out.close();
    cout << "\n  Data saved.\n";
}

vector<Account*> loadFromFile() {
    vector<Account*> accounts;
    ifstream in(FILE_NAME, ios::binary);
    if (!in) return accounts;

    string enc((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
    in.close();
    if (enc.empty()) return accounts;

    string raw = decrypt(enc);

    vector<string> lines;
    string line;
    for (char c : raw) {
        if (c == '\n') { lines.push_back(line); line.clear(); }
        else           { line += c; }
    }

    int i = 0;
    while (i + 4 < (int)lines.size()) {
        int    id      = stoi(lines[i++]);
        string name    = lines[i++];
        string pin     = lines[i++];
        double balance = stod(lines[i++]);
        int    hCount  = stoi(lines[i++]);

        vector<string> hist;
        for (int h = 0; h < hCount && i < (int)lines.size(); h++)
            hist.push_back(lines[i++]);

        if (i < (int)lines.size() && lines[i] == "---") i++;

        Account* a = new Account(id, name, pin, balance);
        a->loadFields(name, pin, balance, hist);
        accounts.push_back(a);
    }

    cout << "  " << accounts.size() << " account(s) loaded.\n";
    return accounts;
}

// ────────────────────────────────────────────
//  HELPERS
// ────────────────────────────────────────────
int nextId(const vector<Account*>& accounts) {
    int maxId = 1000;
    for (const auto* a : accounts)
        if (a->getId() > maxId) maxId = a->getId();
    return maxId + 1;
}

Account* findById(vector<Account*>& accounts, int id) {
    for (auto* a : accounts) if (a->getId() == id) return a;
    return nullptr;
}

Account* login(vector<Account*>& accounts) {
    int    id;
    string pin;
    cout << "\n  Account ID : "; cin >> id;
    cout << "  PIN        : "; cin >> pin;
    Account* a = findById(accounts, id);
    if (!a || !a->checkPin(pin)) {
        cout << "\n  Incorrect ID or PIN.\n";
        return nullptr;
    }
    cout << "\n  Welcome back, " << a->getName() << ".\n";
    return a;
}

// ────────────────────────────────────────────
//  MENUS
// ────────────────────────────────────────────
void accountMenu(Account* acc, vector<Account*>& accounts) {
    int choice;
    do {
        cout << "\n  ==================================\n";
        cout << "   " << acc->getName()
             << "  --  " << pkr(acc->getBalance()) << "\n";
        cout << "  ==================================\n";
        cout << "  1. Deposit\n";
        cout << "  2. Withdraw\n";
        cout << "  3. Transfer\n";
        cout << "  4. Transaction History\n";
        cout << "  5. Save & Logout\n";
        cout << "  > ";
        cin >> choice;

        if (choice == 1) {
            double amt;
            cout << "  Amount (Rs.): "; cin >> amt;
            if (amt <= 0) cout << "\n  Amount must be greater than zero.\n";
            else acc->deposit(amt);

        } else if (choice == 2) {
            double amt;
            cout << "  Amount (Rs.): "; cin >> amt;
            if (amt <= 0) cout << "\n  Amount must be greater than zero.\n";
            else acc->withdraw(amt);

        } else if (choice == 3) {
            int    targetId;
            double amt;
            cout << "  Recipient Account ID : "; cin >> targetId;
            cout << "  Amount (Rs.)         : "; cin >> amt;
            Account* target = findById(accounts, targetId);
            if (!target)            cout << "\n  Account not found.\n";
            else if (target == acc) cout << "\n  Cannot transfer to your own account.\n";
            else if (amt <= 0)      cout << "\n  Amount must be greater than zero.\n";
            else acc->transfer(*target, amt);

        } else if (choice == 4) {
            acc->showHistory();

        } else if (choice == 5) {
            saveToFile(accounts);

        } else {
            cout << "\n  Invalid option.\n";
        }

    } while (choice != 5);
}

void mainMenu(vector<Account*>& accounts) {
    int choice;
    do {
        cout << "\n  +============================+\n";
        cout << "  |    BANKING SYSTEM v1.0     |\n";
        cout << "  +============================+\n";
        cout << "  1. Open New Account\n";
        cout << "  2. Login\n";
        cout << "  3. View All Accounts\n";
        cout << "  4. Exit\n";
        cout << "  > ";
        cin >> choice;

        if (choice == 1) {
            string name, pin;
            double initial;
            cout << "\n  Full Name              : "; cin >> ws; getline(cin, name);
            cout << "  Set PIN                : "; cin >> pin;
            cout << "  Opening Balance (Rs.)  : "; cin >> initial;
            if (initial < 0) {
                cout << "\n  Opening balance cannot be negative.\n";
                continue;
            }
            int id = nextId(accounts);
            accounts.push_back(new Account(id, name, pin, initial));
            cout << "\n  Account opened. Your ID is: " << id << "\n";
            saveToFile(accounts);

        } else if (choice == 2) {
            Account* acc = login(accounts);
            if (acc) accountMenu(acc, accounts);

        } else if (choice == 3) {
            cout << "\n  -- All Accounts --\n";
            if (accounts.empty()) cout << "  No accounts on record.\n";
            for (const auto* a : accounts) a->display();

        } else if (choice == 4) {
            cout << "\n  Goodbye.\n";

        } else {
            cout << "\n  Invalid option.\n";
        }

    } while (choice != 4);
}

// ────────────────────────────────────────────
//  MAIN
// ────────────────────────────────────────────
int main() {
    vector<Account*> accounts = loadFromFile();
    mainMenu(accounts);
    for (auto* a : accounts) delete a;
    return 0;
}
