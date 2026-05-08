/*
  TradeLite_CPP - A simple beginner-friendly C++ trading management system
  Inspired by Angel One / Zerodha (mini project style)
  Author: TradeLite_CPP template for ORIONDEV3/oops
  Compile: g++ main.cpp -o tradeapp
  Run: ./tradeapp

  Features:
  - User signup/login (stored in users.txt)
  - Dashboard menu
  - View dummy market stocks
  - Buy / Sell (updates user's wallet and portfolio)
  - Portfolio management (stored per user)
  - Wallet balance display
  - Transaction history (per user)
  - Market overview (static)
  - Exit

  Data storage:
  - users.txt : username|password|wallet
  - portfolio_<username>.txt : symbol|quantity|avgPrice
  - transactions_<username>.txt : timestamp|type|symbol|qty|price|total
*/

#include <bits/stdc++.h>
using namespace std;

// -----------------------------
// Basic utilities & constants
// -----------------------------
#ifdef _WIN32
  const string CLEAR_CMD = "cls";
#else
  const string CLEAR_CMD = "clear";
#endif

// ANSI colors for a dark-themed console look (works in many terminals)
const string C_RESET = "\033[0m";
const string C_BOLD = "\033[1m";
const string C_DIM = "\033[2m";
const string C_HEADER = "\033[38;5;45m";      // cyan-ish
const string C_ACCENT = "\033[38;5;220m";     // yellow-ish
const string C_SUCCESS = "\033[38;5;82m";     // green
const string C_ERROR = "\033[38;5;196m";      // red
const string C_PANEL = "\033[38;5;250m";      // gray

// -----------------------------
// Data structures
// -----------------------------
struct Stock {
    string symbol;
    string name;
    double price;
    double changePercent; // e.g., +1.25 or -0.54
};

struct User {
    string username;
    string password;
    double wallet;
};

struct PortfolioItem {
    string symbol;
    int quantity;
    double avgPrice;
};

struct Transaction {
    time_t timestamp;
    string type; // "BUY" or "SELL"
    string symbol;
    int qty;
    double price;
    double total;
};

// -----------------------------
// Helper functions
// -----------------------------
string nowDateTime() {
    time_t t = time(nullptr);
    char buf[64];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&t));
    return string(buf);
}

string dateTimeFromTime(time_t t) {
    char buf[64];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&t));
    return string(buf);
}

void clearScreen() {
    system(CLEAR_CMD.c_str());
}

void pauseConsole() {
    cout << C_DIM << "\nPress Enter to continue..." << C_RESET;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

// Safe input for integers and doubles
int readInt(const string &prompt) {
    int x;
    while (true) {
        cout << prompt;
        if (cin >> x) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return x;
        } else {
            cout << C_ERROR << "Invalid input. Enter a number." << C_RESET << "\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    }
}

double readDouble(const string &prompt) {
    double x;
    while (true) {
        cout << prompt;
        if (cin >> x) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return x;
        } else {
            cout << C_ERROR << "Invalid input. Enter a number." << C_RESET << "\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    }
}

// -----------------------------
// File handling helpers
// -----------------------------
vector<User> loadUsers(const string &filename = "users.txt") {
    vector<User> users;
    ifstream fin(filename);
    if (!fin) return users; // no users yet
    string line;
    while (getline(fin, line)) {
        if (line.empty()) continue;
        // format: username|password|wallet
        stringstream ss(line);
        string username, password, walletStr;
        if (!getline(ss, username, '|')) continue;
        if (!getline(ss, password, '|')) continue;
        if (!getline(ss, walletStr)) continue;
        double wallet = stod(walletStr);
        users.push_back({username, password, wallet});
    }
    fin.close();
    return users;
}

bool saveUsers(const vector<User> &users, const string &filename = "users.txt") {
    ofstream fout(filename, ios::trunc);
    if (!fout) return false;
    for (const auto &u : users) {
        fout << u.username << "|" << u.password << "|" << fixed << setprecision(2) << u.wallet << "\n";
    }
    fout.close();
    return true;
}

vector<PortfolioItem> loadPortfolio(const string &username) {
    vector<PortfolioItem> portfolio;
    string fname = "portfolio_" + username + ".txt";
    ifstream fin(fname);
    if (!fin) return portfolio;
    string line;
    while (getline(fin, line)) {
        if (line.empty()) continue;
        // symbol|quantity|avgPrice
        stringstream ss(line);
        string sym, qtyStr, avgStr;
        if (!getline(ss, sym, '|')) continue;
        if (!getline(ss, qtyStr, '|')) continue;
        if (!getline(ss, avgStr)) continue;
        portfolio.push_back({sym, stoi(qtyStr), stod(avgStr)});
    }
    fin.close();
    return portfolio;
}

bool savePortfolio(const string &username, const vector<PortfolioItem> &portfolio) {
    string fname = "portfolio_" + username + ".txt";
    ofstream fout(fname, ios::trunc);
    if (!fout) return false;
    for (const auto &p : portfolio) {
        fout << p.symbol << "|" << p.quantity << "|" << fixed << setprecision(2) << p.avgPrice << "\n";
    }
    fout.close();
    return true;
}

void appendTransaction(const string &username, const Transaction &t) {
    string fname = "transactions_" + username + ".txt";
    ofstream fout(fname, ios::app);
    if (!fout) return;
    fout << (long long)t.timestamp << "|" << t.type << "|" << t.symbol << "|" << t.qty << "|" << fixed << setprecision(2) << t.price << "|" << t.total << "\n";
    fout.close();
}

vector<Transaction> loadTransactions(const string &username) {
    vector<Transaction> txs;
    string fname = "transactions_" + username + ".txt";
    ifstream fin(fname);
    if (!fin) return txs;
    string line;
    while (getline(fin, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        string tsStr, type, symbol, qtyStr, priceStr, totalStr;
        if (!getline(ss, tsStr, '|')) continue;
        if (!getline(ss, type, '|')) continue;
        if (!getline(ss, symbol, '|')) continue;
        if (!getline(ss, qtyStr, '|')) continue;
        if (!getline(ss, priceStr, '|')) continue;
        if (!getline(ss, totalStr)) continue;
        Transaction t;
        t.timestamp = (time_t)stoll(tsStr);
        t.type = type;
        t.symbol = symbol;
        t.qty = stoi(qtyStr);
        t.price = stod(priceStr);
        t.total = stod(totalStr);
        txs.push_back(t);
    }
    fin.close();
    return txs;
}

// -----------------------------
// Trading system class
// -----------------------------
class TradingSystem {
private:
    vector<Stock> market;
    vector<User> users;
    User *currentUser = nullptr;
    vector<PortfolioItem> currentPortfolio;

public:
    TradingSystem() {
        // Initialize some dummy/static market data
        market = {
            {"INFY", "Infosys Ltd", 1700.50, +0.78},
            {"TCS",  "Tata Consultancy Services", 3450.25, -0.34},
            {"RELI", "Reliance Industries", 2950.10, +1.12},
            {"HDFCB", "HDFC Bank", 1560.75, -0.45},
            {"ICICIB", "ICICI Bank", 810.40, +0.20},
            {"LT", "Larsen & Toubro", 2100.00, +0.05},
            {"WIPRO", "Wipro Ltd", 410.60, -1.10},
            {"AXISB", "Axis Bank", 620.35, +0.88}
        };
        users = loadUsers();
    }

    // Entry point
    void run() {
        while (true) {
            clearScreen();
            printTitle();
            cout << C_PANEL << "1. Login\n2. Sign Up\n3. Exit\n" << C_RESET;
            int ch = readInt("\nChoose option: ");
            if (ch == 1) {
                if (login()) dashboard();
            } else if (ch == 2) {
                signUp();
            } else if (ch == 3) {
                cout << C_ACCENT << "\nThank you for using TradeLite_CPP. Goodbye!\n" << C_RESET;
                break;
            } else {
                cout << C_ERROR << "Invalid choice.\n" << C_RESET;
                pauseConsole();
            }
        }
    }

private:
    void printTitle() {
        cout << C_HEADER << C_BOLD;
        cout << "=============================================\n";
        cout << "             TRADELITE_CPP PLATFORM          \n";
        cout << "     Mini Trading Management System (C++)    \n";
        cout << "=============================================\n" << C_RESET;
        cout << "\n";
    }

    void signUp() {
        clearScreen();
        printPanel("Sign Up - Create a new account");
        cout << "Enter username: ";
        string username;
        getline(cin, username);
        if (username.empty()) {
            cout << C_ERROR << "Username cannot be empty.\n" << C_RESET;
            pauseConsole();
            return;
        }
        for (const auto &u : users) {
            if (u.username == username) {
                cout << C_ERROR << "Username already exists. Try logging in.\n" << C_RESET;
                pauseConsole();
                return;
            }
        }
        cout << "Enter password: ";
        string password;
        getline(cin, password);
        double initWallet = 50000.00; // starter balance for demo
        users.push_back({username, password, initWallet});
        if (!saveUsers(users)) {
            cout << C_ERROR << "Failed to save user. Check file permissions.\n" << C_RESET;
            pauseConsole();
            return;
        }
        // create empty portfolio and transaction files
        savePortfolio(username, {});
        cout << C_SUCCESS << "Account created successfully! Initial wallet: Rs " << fixed << setprecision(2) << initWallet << C_RESET << "\n";
        pauseConsole();
    }

    bool login() {
        clearScreen();
        printPanel("Login");
        cout << "Username: ";
        string username;
        getline(cin, username);
        cout << "Password: ";
        string password;
        getline(cin, password);
        for (auto &u : users) {
            if (u.username == username && u.password == password) {
                currentUser = &u;
                // load portfolio for user
                currentPortfolio = loadPortfolio(currentUser->username);
                cout << C_SUCCESS << "\nLogin successful. Welcome, " << currentUser->username << "!\n" << C_RESET;
                pauseConsole();
                return true;
            }
        }
        cout << C_ERROR << "Invalid username or password.\n" << C_RESET;
        pauseConsole();
        return false;
    }

    void dashboard() {
        while (true) {
            clearScreen();
            printHeaderPanel("Dashboard - " + currentUser->username);
            cout << C_PANEL;
            cout << "1. View Available Stocks\n";
            cout << "2. Buy Stocks\n";
            cout << "3. Sell Stocks\n";
            cout << "4. Portfolio\n";
            cout << "5. Wallet Balance\n";
            cout << "6. Transaction History\n";
            cout << "7. Market Overview\n";
            cout << "8. Logout\n";
            cout << C_RESET;
            int ch = readInt("\nChoose option: ");
            switch (ch) {
                case 1: viewAvailableStocks(); break;
                case 2: buyStocks(); break;
                case 3: sellStocks(); break;
                case 4: viewPortfolio(); break;
                case 5: viewWallet(); break;
                case 6: viewTransactions(); break;
                case 7: marketOverview(); break;
                case 8:
                    // save current user wallet and portfolio before logout
                    saveUsers(users);
                    savePortfolio(currentUser->username, currentPortfolio);
                    currentUser = nullptr;
                    currentPortfolio.clear();
                    return;
                default:
                    cout << C_ERROR << "Invalid option.\n" << C_RESET;
                    pauseConsole();
            }
        }
    }

    void viewAvailableStocks() {
        clearScreen();
        printPanel("Available Stocks");
        cout << C_BOLD << left << setw(8) << "SYM" << setw(28) << "NAME" << setw(10) << "PRICE" << setw(10) << "CHANGE" << C_RESET << "\n";
        cout << C_PANEL << "-------------------------------------------------------------\n" << C_RESET;
        for (const auto &s : market) {
            string changeStr = (s.changePercent >= 0 ? "+" : "") + to_string(s.changePercent) + "%";
            cout << left << setw(8) << s.symbol << setw(28) << s.name << "Rs " << setw(6) << fixed << setprecision(2) << s.price;
            if (s.changePercent >= 0) cout << C_SUCCESS << setw(8) << ("+" + to_string(s.changePercent) + "%") << C_RESET;
            else cout << C_ERROR << setw(8) << (to_string(s.changePercent) + "%") << C_RESET;
            cout << "\n";
        }
        pauseConsole();
    }

    // find stock pointer by symbol
    Stock* findStock(const string &symbol) {
        for (auto &s : market) {
            if (s.symbol == symbol) return &s;
        }
        return nullptr;
    }

    void buyStocks() {
        clearScreen();
        printPanel("Buy Stocks");
        viewMarketBrief();
        cout << "Enter stock symbol to buy (e.g., INFY): ";
        string sym;
        getline(cin, sym);
        Stock *s = findStock(sym);
        if (!s) {
            cout << C_ERROR << "Stock not found.\n" << C_RESET;
            pauseConsole();
            return;
        }
        int qty = readInt("Enter quantity: ");
        if (qty <= 0) {
            cout << C_ERROR << "Quantity must be positive.\n" << C_RESET;
            pauseConsole();
            return;
        }
        double cost = qty * s->price;
        cout << "Total cost: Rs " << fixed << setprecision(2) << cost << "\n";
        if (currentUser->wallet < cost) {
            cout << C_ERROR << "Insufficient balance. Add more money (not implemented) or buy less.\n" << C_RESET;
            pauseConsole();
            return;
        }
        // Update wallet
        currentUser->wallet -= cost;
        // Update portfolio: find symbol
        bool found = false;
        for (auto &p : currentPortfolio) {
            if (p.symbol == s->symbol) {
                // new avg price weighted
                double totalExisting = p.avgPrice * p.quantity;
                double totalNew = s->price * qty;
                int newQty = p.quantity + qty;
                p.avgPrice = (totalExisting + totalNew) / newQty;
                p.quantity = newQty;
                found = true;
                break;
            }
        }
        if (!found) {
            currentPortfolio.push_back({s->symbol, qty, s->price});
        }
        // transaction record
        Transaction t;
        t.timestamp = time(nullptr);
        t.type = "BUY";
        t.symbol = s->symbol;
        t.qty = qty;
        t.price = s->price;
        t.total = cost;
        appendTransaction(currentUser->username, t);
        // Save users and portfolio
        saveUsers(users);
        savePortfolio(currentUser->username, currentPortfolio);
        cout << C_SUCCESS << "Bought " << qty << " shares of " << s->symbol << " successfully.\n" << C_RESET;
        pauseConsole();
    }

    void sellStocks() {
        clearScreen();
        printPanel("Sell Stocks");
        if (currentPortfolio.empty()) {
            cout << C_PANEL << "Your portfolio is empty. Nothing to sell.\n" << C_RESET;
            pauseConsole();
            return;
        }
        viewPortfolioBrief();
        cout << "Enter stock symbol to sell (e.g., INFY): ";
        string sym;
        getline(cin, sym);
        Stock *s = findStock(sym);
        if (!s) {
            cout << C_ERROR << "Stock not found in market.\n" << C_RESET;
            pauseConsole();
            return;
        }
        int idx = -1;
        for (size_t i = 0; i < currentPortfolio.size(); ++i) {
            if (currentPortfolio[i].symbol == sym) {
                idx = (int)i;
                break;
            }
        }
        if (idx == -1) {
            cout << C_ERROR << "You do not own this stock.\n" << C_RESET;
            pauseConsole();
            return;
        }
        int qty = readInt("Enter quantity to sell: ");
        if (qty <= 0 || qty > currentPortfolio[idx].quantity) {
            cout << C_ERROR << "Invalid quantity.\n" << C_RESET;
            pauseConsole();
            return;
        }
        double proceeds = qty * s->price;
        currentUser->wallet += proceeds;
        // update portfolio
        currentPortfolio[idx].quantity -= qty;
        if (currentPortfolio[idx].quantity == 0) {
            currentPortfolio.erase(currentPortfolio.begin() + idx);
        }
        // transaction
        Transaction t;
        t.timestamp = time(nullptr);
        t.type = "SELL";
        t.symbol = s->symbol;
        t.qty = qty;
        t.price = s->price;
        t.total = proceeds;
        appendTransaction(currentUser->username, t);
        // save
        saveUsers(users);
        savePortfolio(currentUser->username, currentPortfolio);
        cout << C_SUCCESS << "Sold " << qty << " shares of " << s->symbol << ". Proceeds: Rs " << fixed << setprecision(2) << proceeds << "\n" << C_RESET;
        pauseConsole();
    }

    void viewPortfolio() {
        clearScreen();
        printPanel("Portfolio - Detailed View");
        if (currentPortfolio.empty()) {
            cout << C_PANEL << "No holdings yet.\n" << C_RESET;
            pauseConsole();
            return;
        }
        cout << C_BOLD << left << setw(8) << "SYM" << setw(12) << "QTY" << setw(14) << "AVG PRICE" << setw(14) << "LTP" << setw(14) << "VALUE" << C_RESET << "\n";
        cout << C_PANEL << "-------------------------------------------------------------\n" << C_RESET;
        double totalVal = 0.0;
        for (const auto &p : currentPortfolio) {
            Stock *s = findStock(p.symbol);
            double ltp = s ? s->price : 0;
            double val = ltp * p.quantity;
            totalVal += val;
            cout << left << setw(8) << p.symbol << setw(12) << p.quantity << "Rs " << setw(10) << fixed << setprecision(2) << p.avgPrice;
            cout << "Rs " << setw(10) << fixed << setprecision(2) << ltp;
            cout << "Rs " << setw(10) << fixed << setprecision(2) << val << "\n";
        }
        cout << C_ACCENT << "\nTotal Portfolio Value: Rs " << fixed << setprecision(2) << totalVal << C_RESET << "\n";
        pauseConsole();
    }

    void viewWallet() {
        clearScreen();
        printPanel("Wallet Balance");
        cout << C_BOLD << "User: " << currentUser->username << C_RESET << "\n";
        cout << C_ACCENT << "Available Balance: Rs " << fixed << setprecision(2) << currentUser->wallet << C_RESET << "\n";
        pauseConsole();
    }

    void viewTransactions() {
        clearScreen();
        printPanel("Transaction History");
        auto txs = loadTransactions(currentUser->username);
        if (txs.empty()) {
            cout << C_PANEL << "No transactions found.\n" << C_RESET;
            pauseConsole();
            return;
        }
        cout << C_BOLD << left << setw(20) << "TIMESTAMP" << setw(8) << "TYPE" << setw(8) << "SYM" << setw(8) << "QTY" << setw(12) << "PRICE" << setw(12) << "TOTAL" << C_RESET << "\n";
        cout << C_PANEL << "-------------------------------------------------------------------\n" << C_RESET;
        for (const auto &t : txs) {
            cout << left << setw(20) << dateTimeFromTime(t.timestamp) << setw(8) << t.type << setw(8) << t.symbol << setw(8) << t.qty;
            cout << "Rs " << setw(10) << fixed << setprecision(2) << t.price;
            cout << "Rs " << setw(10) << fixed << setprecision(2) << t.total << "\n";
        }
        pauseConsole();
    }

    void marketOverview() {
        clearScreen();
        printPanel("Market Overview (Static Demo)");
        cout << C_BOLD << left << setw(8) << "SYM" << setw(30) << "NAME" << setw(10) << "PRICE" << setw(10) << "CHANGE" << C_RESET << "\n";
        cout << C_PANEL << "----------------------------------------------------------------\n" << C_RESET;
        for (const auto &s : market) {
            string chStr = (s.changePercent >= 0 ? "+" : "") + to_string(s.changePercent) + "%";
            cout << left << setw(8) << s.symbol << setw(30) << s.name << "Rs " << setw(8) << fixed << setprecision(2) << s.price;
            if (s.changePercent >= 0) cout << C_SUCCESS << setw(8) << chStr << C_RESET;
            else cout << C_ERROR << setw(8) << chStr << C_RESET;
            cout << "\n";
        }
        cout << "\n" << C_DIM << "Note: This is static demo data for college project purposes only." << C_RESET << "\n";
        pauseConsole();
    }

    // Small helper panels and views for consistent UI
    void printPanel(const string &title) {
        cout << C_HEADER << "+-----------------------------------------------+\n";
        cout << "| " << title;
        // pad to width
        int pad = 45 - (int)title.size();
        if (pad < 0) pad = 0;
        for (int i = 0; i < pad; ++i) cout << " ";
        cout << "|\n";
        cout << "+-----------------------------------------------+" << C_RESET << "\n\n";
    }

    void printHeaderPanel(const string &title) {
        cout << C_HEADER << "==============================================\n";
        cout << " " << title << "\n";
        cout << "==============================================\n" << C_RESET << "\n";
    }

    void viewMarketBrief() {
        cout << C_BOLD << left << setw(8) << "SYM" << setw(12) << "PRICE" << setw(10) << "CHANGE" << C_RESET << "\n";
        cout << C_PANEL << "---------------------------------\n" << C_RESET;
        for (const auto &s : market) {
            cout << left << setw(8) << s.symbol << "Rs " << setw(10) << fixed << setprecision(2) << s.price;
            if (s.changePercent >= 0) cout << C_SUCCESS << setw(8) << (("+" + to_string(s.changePercent) + "%")) << C_RESET;
            else cout << C_ERROR << setw(8) << (to_string(s.changePercent) + "%") << C_RESET;
            cout << "\n";
        }
        cout << "\n";
    }

    void viewPortfolioBrief() {
        cout << C_BOLD << left << setw(8) << "SYM" << setw(8) << "QTY" << setw(12) << "AVG PRICE" << C_RESET << "\n";
        cout << C_PANEL << "---------------------------------\n" << C_RESET;
        for (const auto &p : currentPortfolio) {
            cout << left << setw(8) << p.symbol << setw(8) << p.quantity << "Rs " << setw(10) << fixed << setprecision(2) << p.avgPrice << "\n";
        }
    }
};

// -----------------------------
// Main
// -----------------------------
int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    TradingSystem app;
    app.run();

    return 0;
}
