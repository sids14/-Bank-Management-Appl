#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <iomanip>
#include <ctime>
#include <algorithm>

using namespace std;

const string FILE_NAME = "bank_data.dat";
const string LOG_FILE  = "transactions.log";

// ─────────────────────────────────────────────
//  Transaction Class
// ─────────────────────────────────────────────
class Transaction {
public:
    char type[20];
    double amount;
    double balanceAfter;
    char timestamp[30];

    Transaction() {}
    Transaction(const string& t, double amt, double bal) {
        strncpy(type, t.c_str(), 19);
        amount = amt;
        balanceAfter = bal;

        time_t now = time(0);
        strncpy(timestamp, ctime(&now), 29);
        timestamp[strlen(timestamp) - 1] = '\0'; // remove newline
    }
};

// ─────────────────────────────────────────────
//  Account Class
// ─────────────────────────────────────────────
class Account {
private:
    int accountNumber;
    char holderName[50];
    char password[20];
    double balance;
    char accountType[15]; // Savings / Current

public:
    // Constructor
    Account() {}
    Account(int accNo, const string& name, const string& pass,
            double bal, const string& type) {
        accountNumber = accNo;
        strncpy(holderName, name.c_str(), 49);
        strncpy(password,   pass.c_str(), 19);
        strncpy(accountType, type.c_str(), 14);
        balance = bal;
    }

    // Getters
    int    getAccountNumber() const { return accountNumber; }
    string getName()          const { return string(holderName); }
    double getBalance()       const { return balance; }
    string getAccountType()   const { return string(accountType); }

    bool verifyPassword(const string& pass) const {
        return string(password) == pass;
    }

    // Operations
    bool deposit(double amount) {
        if (amount <= 0) return false;
        balance += amount;
        logTransaction("DEPOSIT", amount);
        return true;
    }

    bool withdraw(double amount) {
        if (amount <= 0 || amount > balance) return false;
        balance -= amount;
        logTransaction("WITHDRAWAL", amount);
        return true;
    }

    void display() const {
        cout << "\n  ┌─────────────────────────────────────┐\n";
        cout << "  │  Account No  : " << left << setw(22) << accountNumber << "│\n";
        cout << "  │  Name        : " << left << setw(22) << holderName    << "│\n";
        cout << "  │  Type        : " << left << setw(22) << accountType   << "│\n";
        cout << "  │  Balance     : ₹" << left << setw(21) << fixed << setprecision(2) << balance << "│\n";
        cout << "  └─────────────────────────────────────┘\n";
    }

    void logTransaction(const string& type, double amount) {
        ofstream fout(LOG_FILE, ios::app);
        time_t now = time(0);
        string ts = string(ctime(&now));
        ts.pop_back();
        fout << "[" << ts << "] AccNo:" << accountNumber
             << " | " << type
             << " | Amount: ₹" << fixed << setprecision(2) << amount
             << " | Balance: ₹" << balance << "\n";
        fout.close();
    }
};

// ─────────────────────────────────────────────
//  Bank Class
// ─────────────────────────────────────────────
class Bank {
private:
    vector<Account> accounts;

    void loadFromFile() {
        accounts.clear();
        ifstream fin(FILE_NAME, ios::binary);
        if (!fin) return;
        Account a;
        while (fin.read(reinterpret_cast<char*>(&a), sizeof(Account)))
            accounts.push_back(a);
        fin.close();
    }

    void saveToFile() {
        ofstream fout(FILE_NAME, ios::binary | ios::trunc);
        for (const auto& a : accounts)
            fout.write(reinterpret_cast<const char*>(&a), sizeof(Account));
        fout.close();
    }

    int generateAccountNumber() {
        if (accounts.empty()) return 100001;
        int maxNo = 0;
        for (const auto& a : accounts)
            maxNo = max(maxNo, a.getAccountNumber());
        return maxNo + 1;
    }

    Account* findAccount(int accNo) {
        for (auto& a : accounts)
            if (a.getAccountNumber() == accNo) return &a;
        return nullptr;
    }

public:
    Bank() { loadFromFile(); }

    // ── Create Account ──────────────────────────
    void createAccount() {
        clearScreen();
        printHeader("OPEN NEW ACCOUNT");

        string name, pass, type;
        double initialDeposit;

        cin.ignore();
        cout << "  Enter Full Name        : ";
        getline(cin, name);

        cout << "  Set Password           : ";
        cin >> pass;

        cout << "  Account Type\n";
        cout << "  [1] Savings  [2] Current\n";
        cout << "  Choice: ";
        int ch; cin >> ch;
        type = (ch == 2) ? "Current" : "Savings";

        cout << "  Initial Deposit (₹)    : ";
        cin >> initialDeposit;

        if (initialDeposit < 500) {
            cout << "\n  [!] Minimum initial deposit is ₹500.\n";
            pause();
            return;
        }

        int accNo = generateAccountNumber();
        Account newAcc(accNo, name, pass, initialDeposit, type);
        accounts.push_back(newAcc);
        saveToFile();

        cout << "\n  [✓] Account created successfully!\n";
        cout << "  [✓] Your Account Number: " << accNo << "\n";
        cout << "  [!] Please save your account number.\n";
        pause();
    }

    // ── Deposit ──────────────────────────────────
    void deposit() {
        clearScreen();
        printHeader("DEPOSIT MONEY");

        int accNo; string pass; double amount;
        cout << "  Account Number : "; cin >> accNo;
        cout << "  Password       : "; cin >> pass;

        Account* acc = findAccount(accNo);
        if (!acc || !acc->verifyPassword(pass)) {
            cout << "\n  [!] Invalid account number or password.\n";
            pause();
            return;
        }

        cout << "  Amount to deposit (₹): "; cin >> amount;

        if (acc->deposit(amount)) {
            saveToFile();
            cout << "\n  [✓] ₹" << fixed << setprecision(2) << amount << " deposited successfully!\n";
            cout << "  [✓] New Balance: ₹" << acc->getBalance() << "\n";
        } else {
            cout << "\n  [!] Invalid amount.\n";
        }
        pause();
    }

    // ── Withdraw ─────────────────────────────────
    void withdraw() {
        clearScreen();
        printHeader("WITHDRAW MONEY");

        int accNo; string pass; double amount;
        cout << "  Account Number : "; cin >> accNo;
        cout << "  Password       : "; cin >> pass;

        Account* acc = findAccount(accNo);
        if (!acc || !acc->verifyPassword(pass)) {
            cout << "\n  [!] Invalid account number or password.\n";
            pause();
            return;
        }

        cout << "  Current Balance: ₹" << fixed << setprecision(2) << acc->getBalance() << "\n";
        cout << "  Amount to withdraw (₹): "; cin >> amount;

        if (acc->withdraw(amount)) {
            saveToFile();
            cout << "\n  [✓] ₹" << fixed << setprecision(2) << amount << " withdrawn successfully!\n";
            cout << "  [✓] Remaining Balance: ₹" << acc->getBalance() << "\n";
        } else {
            cout << "\n  [!] Insufficient balance or invalid amount.\n";
        }
        pause();
    }

    // ── Balance Check ────────────────────────────
    void checkBalance() {
        clearScreen();
        printHeader("CHECK BALANCE");

        int accNo; string pass;
        cout << "  Account Number : "; cin >> accNo;
        cout << "  Password       : "; cin >> pass;

        Account* acc = findAccount(accNo);
        if (!acc || !acc->verifyPassword(pass)) {
            cout << "\n  [!] Invalid account number or password.\n";
            pause();
            return;
        }

        acc->display();
        pause();
    }

    // ── Display All Accounts (Admin) ─────────────
    void displayAll() {
        clearScreen();
        printHeader("ALL ACCOUNTS  [ADMIN VIEW]");

        string adminPass;
        cout << "  Admin Password: ";
        cin >> adminPass;

        if (adminPass != "admin123") {
            cout << "\n  [!] Incorrect admin password.\n";
            pause();
            return;
        }

        if (accounts.empty()) {
            cout << "\n  No accounts found.\n";
            pause();
            return;
        }

        cout << "\n  " << left
             << setw(10) << "Acc No"
             << setw(25) << "Name"
             << setw(12) << "Type"
             << setw(15) << "Balance (₹)"
             << "\n";
        cout << "  " << string(60, '-') << "\n";

        for (const auto& a : accounts) {
            cout << "  " << left
                 << setw(10) << a.getAccountNumber()
                 << setw(25) << a.getName()
                 << setw(12) << a.getAccountType()
                 << setw(15) << fixed << setprecision(2) << a.getBalance()
                 << "\n";
        }
        cout << "\n  Total Accounts: " << accounts.size() << "\n";
        pause();
    }

    // ── Transfer Money ───────────────────────────
    void transfer() {
        clearScreen();
        printHeader("TRANSFER MONEY");

        int fromAcc, toAcc; string pass; double amount;
        cout << "  Your Account Number    : "; cin >> fromAcc;
        cout << "  Password               : "; cin >> pass;

        Account* from = findAccount(fromAcc);
        if (!from || !from->verifyPassword(pass)) {
            cout << "\n  [!] Invalid account number or password.\n";
            pause();
            return;
        }

        cout << "  Recipient Account No   : "; cin >> toAcc;
        Account* to = findAccount(toAcc);
        if (!to) {
            cout << "\n  [!] Recipient account not found.\n";
            pause();
            return;
        }

        cout << "  Amount to transfer (₹) : "; cin >> amount;

        if (from->withdraw(amount)) {
            to->deposit(amount);
            saveToFile();
            cout << "\n  [✓] ₹" << fixed << setprecision(2) << amount
                 << " transferred to account " << toAcc << " successfully!\n";
            cout << "  [✓] Your Remaining Balance: ₹" << from->getBalance() << "\n";
        } else {
            cout << "\n  [!] Insufficient balance.\n";
        }
        pause();
    }

    // ── Utilities ────────────────────────────────
    static void clearScreen() {
#ifdef _WIN32
        system("cls");
#else
        system("clear");
#endif
    }

    static void pause() {
        cout << "\n  Press Enter to continue...";
        cin.ignore();
        cin.get();
    }

    static void printHeader(const string& title) {
        cout << "\n";
        cout << "  ╔══════════════════════════════════════════╗\n";
        cout << "  ║      BANK MANAGEMENT APPLICATION         ║\n";
        cout << "  ╠══════════════════════════════════════════╣\n";
        cout << "  ║  " << left << setw(40) << title << "║\n";
        cout << "  ╚══════════════════════════════════════════╝\n\n";
    }
};

// ─────────────────────────────────────────────
//  Main
// ─────────────────────────────────────────────
int main() {
    Bank bank;
    int choice;

    while (true) {
        Bank::clearScreen();
        Bank::printHeader("MAIN MENU");

        cout << "  [1]  Open New Account\n";
        cout << "  [2]  Deposit Money\n";
        cout << "  [3]  Withdraw Money\n";
        cout << "  [4]  Check Balance\n";
        cout << "  [5]  Transfer Money\n";
        cout << "  [6]  Display All Accounts  (Admin)\n";
        cout << "  [0]  Exit\n";
        cout << "\n  Enter your choice: ";
        cin >> choice;

        switch (choice) {
            case 1: bank.createAccount(); break;
            case 2: bank.deposit();       break;
            case 3: bank.withdraw();      break;
            case 4: bank.checkBalance();  break;
            case 5: bank.transfer();      break;
            case 6: bank.displayAll();    break;
            case 0:
                cout << "\n  Thank you for using our banking system. Goodbye!\n\n";
                return 0;
            default:
                cout << "\n  [!] Invalid choice.\n";
                Bank::pause();
        }
    }

    return 0;
}
