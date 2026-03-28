/*
 * Stock Portfolio Tracker
 * BACSE104 - Structured & Object-Oriented Programming
 * Language : C++ (with C-style I/O kept for FAMS compatibility)
 *
 * C++ features added:
 *   - Abstract base class  Asset  (pure virtual display/getType)
 *   - Inheritance          Stock  : public Asset
 *   - Polymorphism         virtual display(), virtual getType()
 *   - Encapsulation        private data members + public getters/setters
 *   - Constructor / Destructor in every class
 *   - STL                  std::vector<Stock*>, std::string helpers
 *   - Exception handling   try / catch (std::exception, custom)
 *   - Recursion            recursive search in transaction history
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <stdexcept>
#include <cstring>
#include <cstdlib>
#include <algorithm>

using namespace std;

/* ─────────────────────────────────────────────
   CONSTANTS
───────────────────────────────────────────── */
#define MAX_TICKER   10
#define MAX_NAME     50
#define PORTFOLIO_FILE "portfolio.txt"
#define HISTORY_FILE   "transactions.txt"

/* ─────────────────────────────────────────────
   CUSTOM EXCEPTION CLASS
───────────────────────────────────────────── */
class PortfolioException : public exception {
private:
    string message;
public:
    PortfolioException(const string& msg) : message(msg) {}
    const char* what() const noexcept override {
        return message.c_str();
    }
};

/* ─────────────────────────────────────────────
   ABSTRACT BASE CLASS : Asset
   Demonstrates: abstraction, polymorphism
───────────────────────────────────────────── */
class Asset {
protected:
    string ticker;
    string name;
    float  currentPrice;

public:
    /* Constructor */
    Asset(const string& tk, const string& nm, float price)
        : ticker(tk), name(nm), currentPrice(price) {}

    /* Virtual Destructor — required for proper cleanup via base pointer */
    virtual ~Asset() {}

    /* Pure virtual functions — must be implemented by derived classes */
    virtual void  display()    const = 0;
    virtual string getType()   const = 0;
    virtual float  getValue()  const = 0;

    /* Getters (Encapsulation) */
    string getTicker()       const { return ticker; }
    string getName()         const { return name; }
    float  getCurrentPrice() const { return currentPrice; }

    /* Setter */
    void setCurrentPrice(float p) {
        if (p <= 0)
            throw PortfolioException("Price must be positive.");
        currentPrice = p;
    }
};

/* ─────────────────────────────────────────────
   DERIVED CLASS : Stock  (inherits from Asset)
   Demonstrates: inheritance, encapsulation,
                 constructor, destructor
───────────────────────────────────────────── */
class Stock : public Asset {
private:
    float buyPrice;   /* weighted average buy price */
    int   quantity;

public:
    /* Constructor */
    Stock(const string& tk, const string& nm, float bp, float cp, int qty)
        : Asset(tk, nm, cp), buyPrice(bp), quantity(qty) {}

    /* Destructor */
    ~Stock() override {}

    /* ── Overridden virtual functions (Polymorphism) ── */
    void display() const override {
        float current  = currentPrice * quantity;
        float pl_pct   = ((currentPrice - buyPrice) / buyPrice) * 100.0f;
        char sign      = (pl_pct >= 0) ? '+' : ' ';

        printf("  %-8s  %-22s  %8.2f  %8.2f  %6d  %10.2f  %c%.2f%%\n",
               ticker.c_str(), name.c_str(),
               buyPrice, currentPrice,
               quantity, current, sign, pl_pct);
    }

    string getType() const override { return "STOCK"; }

    float getValue() const override {
        return currentPrice * quantity;
    }

    /* ── Getters ── */
    float getBuyPrice() const { return buyPrice; }
    int   getQuantity() const { return quantity;  }

    /* ── Business logic ── */
    void buyMore(int qty, float price) {
        if (qty <= 0 || price <= 0)
            throw PortfolioException("Invalid quantity or price for buy.");
        float totalCost = (buyPrice * quantity) + (price * qty);
        quantity  += qty;
        buyPrice   = totalCost / quantity;
        currentPrice = price;
    }

    float sell(int qty, float price) {
        if (qty <= 0 || qty > quantity)
            throw PortfolioException(
                "Invalid sell quantity. You hold " +
                to_string(quantity) + " shares.");
        float profit = (price - buyPrice) * qty;
        quantity    -= qty;
        currentPrice = price;
        return profit;
    }

    /* Serialise to one pipe-delimited line */
    string serialise() const {
        ostringstream oss;
        oss << ticker << "|" << name << "|"
            << buyPrice << "|" << currentPrice << "|" << quantity;
        return oss.str();
    }
};

/* ─────────────────────────────────────────────
   TRANSACTION (plain struct kept for simplicity)
───────────────────────────────────────────── */
struct Transaction {
    string ticker;
    string type;   /* "BUY" or "SELL" */
    float  price;
    int    quantity;
    string date;
};

/* ─────────────────────────────────────────────
   PORTFOLIO CLASS
   Uses STL vector<Stock*> and manages lifetime
───────────────────────────────────────────── */
class Portfolio {
private:
    vector<Stock*> stocks;   /* STL vector of polymorphic pointers */

    /* ── File helpers ── */
    void saveToFile() const {
        ofstream f(PORTFOLIO_FILE);
        if (!f.is_open())
            throw PortfolioException("Cannot open portfolio file for writing.");
        for (Stock* s : stocks)
            f << s->serialise() << "\n";
    }

    void logTransaction(const Transaction& t) const {
        ofstream f(HISTORY_FILE, ios::app);
        if (!f.is_open()) return;
        f << t.ticker << "|" << t.type << "|"
          << t.price  << "|" << t.quantity << "|" << t.date << "\n";
    }

public:
    /* Constructor */
    Portfolio() { loadFromFile(); }

    /* Destructor — frees all heap-allocated Stock objects */
    ~Portfolio() {
        for (Stock* s : stocks)
            delete s;
    }

    /* ── Load ── */
    void loadFromFile() {
        ifstream f(PORTFOLIO_FILE);
        if (!f.is_open()) return;
        string line;
        while (getline(f, line)) {
            if (line.empty()) continue;
            istringstream ss(line);
            string tk, nm, bp_s, cp_s, qty_s;
            getline(ss, tk,   '|');
            getline(ss, nm,   '|');
            getline(ss, bp_s, '|');
            getline(ss, cp_s, '|');
            getline(ss, qty_s,'|');
            try {
                stocks.push_back(new Stock(
                    tk, nm,
                    stof(bp_s), stof(cp_s), stoi(qty_s)
                ));
            } catch (...) { /* skip malformed lines */ }
        }
    }

    /* ── Utilities ── */
    static string toUpper(string s) {
        transform(s.begin(), s.end(), s.begin(), ::toupper);
        return s;
    }

    /* Returns pointer to Stock or nullptr */
    Stock* findStock(const string& ticker) {
        string key = toUpper(ticker);
        for (Stock* s : stocks)
            if (toUpper(s->getTicker()) == key)
                return s;
        return nullptr;
    }

    int count() const { return (int)stocks.size(); }

    /* ── Polymorphic display — calls Stock::display() via base ptr ── */
    void viewPortfolio() const {
        printf("\033[2J\033[H");
        printf("=================================================================\n");
        printf("  STOCK PORTFOLIO TRACKER  |  Holdings\n");
        printf("=================================================================\n");

        if (stocks.empty()) {
            printf("  No stocks in portfolio.\n");
            printf("-----------------------------------------------------------------\n");
            printf("\nPress ENTER to continue...");
            cin.ignore(); cin.get();
            return;
        }

        printf("  %-8s  %-22s  %8s  %8s  %6s  %10s  %7s\n",
               "TICKER","COMPANY","BUY(Rs)","CUR(Rs)","QTY","VALUE(Rs)","P/L %%");
        printf("-----------------------------------------------------------------\n");

        float totalInvested = 0, totalCurrent = 0;

        /* Polymorphic call: Asset* ptr -> Stock::display() */
        for (Asset* a : stocks) {
            a->display();
            Stock* s = dynamic_cast<Stock*>(a);
            if (s) {
                totalInvested += s->getBuyPrice()    * s->getQuantity();
                totalCurrent  += s->getCurrentPrice()* s->getQuantity();
            }
        }

        float totalPL    = totalCurrent - totalInvested;
        float totalPLpct = (totalInvested > 0)
                           ? (totalPL / totalInvested) * 100.0f : 0.0f;
        printf("-----------------------------------------------------------------\n");
        printf("  %-8s  %-22s  %8s  %8s  %6s  %10.2f\n",
               "","TOTAL","","","",totalCurrent);
        printf("  Total Invested : Rs %.2f\n", totalInvested);
        printf("  Total P/L      : %c%.2f  (%c%.2f%%)\n",
               (totalPL>=0?'+':' '), totalPL,
               (totalPLpct>=0?'+':' '), totalPLpct);
        printf("=================================================================\n");
        printf("\nPress ENTER to continue...");
        cin.ignore(); cin.get();
    }

    /* ── Buy ── */
    void buyStock() {
        printf("\033[2J\033[H");
        printf("=================================================================\n");
        printf("  STOCK PORTFOLIO TRACKER  |  Buy Stock\n");
        printf("=================================================================\n");

        string ticker, name, date;
        int    qty;
        float  price;

        printf("  Ticker Symbol   : "); getline(cin, ticker);
        printf("  Company Name    : "); getline(cin, name);
        printf("  Quantity        : ");
        string qty_s; getline(cin, qty_s);
        printf("  Buy Price (Rs)  : ");
        string price_s; getline(cin, price_s);
        printf("  Date(DD-MM-YYYY): "); getline(cin, date);

        try {
            qty   = stoi(qty_s);
            price = stof(price_s);
            if (qty <= 0 || price <= 0)
                throw PortfolioException("Quantity and price must be positive.");

            Stock* existing = findStock(ticker);
            if (existing) {
                existing->buyMore(qty, price);
                printf("\n  [OK] Updated %s. Avg buy: Rs %.2f  Qty: %d\n",
                       ticker.c_str(), existing->getBuyPrice(), existing->getQuantity());
            } else {
                stocks.push_back(new Stock(ticker, name, price, price, qty));
                printf("\n  [OK] Added %s to portfolio.\n", ticker.c_str());
            }

            Transaction t{ toUpper(ticker), "BUY", price, qty, date };
            logTransaction(t);
            saveToFile();

        } catch (const PortfolioException& e) {
            printf("\n  [ERROR] %s\n", e.what());
        } catch (const invalid_argument&) {
            printf("\n  [ERROR] Please enter valid numbers.\n");
        }

        printf("\nPress ENTER to continue...");
        cin.get();
    }

    /* ── Sell ── */
    void sellStock() {
        printf("\033[2J\033[H");
        printf("=================================================================\n");
        printf("  STOCK PORTFOLIO TRACKER  |  Sell Stock\n");
        printf("=================================================================\n");

        string ticker;
        printf("  Ticker Symbol   : "); getline(cin, ticker);

        try {
            Stock* s = findStock(ticker);
            if (!s) throw PortfolioException(ticker + " not found in portfolio.");

            printf("  You hold %d shares of %s (avg buy: Rs %.2f)\n",
                   s->getQuantity(), s->getName().c_str(), s->getBuyPrice());

            string qty_s, price_s, date;
            printf("  Quantity to sell: "); getline(cin, qty_s);
            printf("  Sell Price (Rs) : "); getline(cin, price_s);
            printf("  Date(DD-MM-YYYY): "); getline(cin, date);

            int   qty   = stoi(qty_s);
            float price = stof(price_s);

            float profit = s->sell(qty, price);
            printf("\n  Realised P/L : %c Rs %.2f\n",
                   (profit >= 0 ? '+' : ' '), profit);

            Transaction t{ toUpper(ticker), "SELL", price, qty, date };
            logTransaction(t);

            if (s->getQuantity() == 0) {
                /* Remove from vector */
                stocks.erase(
                    remove(stocks.begin(), stocks.end(), s),
                    stocks.end());
                delete s;
                printf("  [OK] Fully exited position.\n");
            } else {
                printf("  [OK] Remaining: %d shares.\n", s->getQuantity());
            }
            saveToFile();

        } catch (const PortfolioException& e) {
            printf("\n  [ERROR] %s\n", e.what());
        } catch (const invalid_argument&) {
            printf("\n  [ERROR] Please enter valid numbers.\n");
        }

        printf("\nPress ENTER to continue...");
        cin.get();
    }

    /* ── Update price ── */
    void updatePrice() {
        printf("\033[2J\033[H");
        printf("=================================================================\n");
        printf("  STOCK PORTFOLIO TRACKER  |  Update Current Price\n");
        printf("=================================================================\n");

        string ticker;
        printf("  Ticker Symbol : "); getline(cin, ticker);

        try {
            Stock* s = findStock(ticker);
            if (!s) throw PortfolioException(ticker + " not found.");

            printf("  Company       : %s\n", s->getName().c_str());
            printf("  Recorded price: Rs %.2f\n", s->getCurrentPrice());
            printf("  New Price(Rs) : ");
            string p_s; getline(cin, p_s);

            s->setCurrentPrice(stof(p_s));   /* throws if <= 0 */

            float pl = (s->getCurrentPrice() - s->getBuyPrice()) * s->getQuantity();
            printf("\n  [OK] Price updated. Unrealised P/L: %cRs %.2f\n",
                   (pl >= 0 ? '+' : ' '), pl);
            saveToFile();

        } catch (const PortfolioException& e) {
            printf("\n  [ERROR] %s\n", e.what());
        } catch (const invalid_argument&) {
            printf("\n  [ERROR] Invalid price entered.\n");
        }

        printf("\nPress ENTER to continue...");
        cin.get();
    }

    /* ── Search ── */
    void searchStock() const {
        printf("\033[2J\033[H");
        printf("=================================================================\n");
        printf("  STOCK PORTFOLIO TRACKER  |  Search Stock\n");
        printf("=================================================================\n");

        string ticker;
        printf("  Enter Ticker : "); getline(cin, ticker);

        string key = toUpper(ticker);
        Stock* found = nullptr;
        for (Stock* s : stocks)
            if (toUpper(s->getTicker()) == key) { found = s; break; }

        if (!found) {
            printf("\n  [NOT FOUND] %s is not in your portfolio.\n", ticker.c_str());
        } else {
            float invested = found->getBuyPrice()    * found->getQuantity();
            float current  = found->getCurrentPrice()* found->getQuantity();
            float pl       = current - invested;
            float pl_pct   = (invested > 0) ? (pl / invested) * 100.0f : 0.0f;

            printf("  -----------------------------------------\n");
            printf("  Type          : %s\n",     found->getType().c_str());
            printf("  Ticker        : %s\n",     found->getTicker().c_str());
            printf("  Company       : %s\n",     found->getName().c_str());
            printf("  Avg Buy Price : Rs %.2f\n", found->getBuyPrice());
            printf("  Current Price : Rs %.2f\n", found->getCurrentPrice());
            printf("  Quantity      : %d shares\n", found->getQuantity());
            printf("  Total Invested: Rs %.2f\n", invested);
            printf("  Current Value : Rs %.2f\n", current);
            printf("  Unrealised P/L: %cRs %.2f  (%c%.2f%%)\n",
                   (pl>=0?'+':' '), pl, (pl_pct>=0?'+':' '), pl_pct);
            printf("  -----------------------------------------\n");
        }

        printf("\nPress ENTER to continue...");
        cin.get();
    }
};

/* ─────────────────────────────────────────────
   RECURSION : search transaction history
   Recursively scans lines from a vector
   looking for a matching ticker
───────────────────────────────────────────── */
void searchHistoryRecursive(const vector<string>& lines,
                             const string& key,
                             int index)
{
    if (index >= (int)lines.size()) return;   /* base case */

    const string& line = lines[index];
    /* first token before '|' is the ticker */
    size_t pos = line.find('|');
    if (pos != string::npos) {
        string tk = line.substr(0, pos);
        transform(tk.begin(), tk.end(), tk.begin(), ::toupper);
        if (tk == key) {
            /* parse and print the matched line */
            istringstream ss(line);
            string t1,t2,t3,t4,t5;
            getline(ss,t1,'|'); getline(ss,t2,'|');
            getline(ss,t3,'|'); getline(ss,t4,'|'); getline(ss,t5,'|');
            printf("  %-8s  %-5s  %10s  %6s  %-12s\n",
                   t1.c_str(),t2.c_str(),t3.c_str(),t4.c_str(),t5.c_str());
        }
    }
    searchHistoryRecursive(lines, key, index + 1);  /* recursive call */
}

/* ─────────────────────────────────────────────
   VIEW FULL TRANSACTION HISTORY
───────────────────────────────────────────── */
void viewHistory() {
    printf("\033[2J\033[H");
    printf("=================================================================\n");
    printf("  STOCK PORTFOLIO TRACKER  |  Transaction History\n");
    printf("=================================================================\n");

    ifstream f(HISTORY_FILE);
    if (!f.is_open()) {
        printf("  No transactions recorded yet.\n");
        printf("\nPress ENTER to continue...");
        cin.ignore(); cin.get();
        return;
    }

    printf("  %-8s  %-5s  %10s  %6s  %-12s\n",
           "TICKER","TYPE","PRICE(Rs)","QTY","DATE");
    printf("-----------------------------------------------------------------\n");

    string line;
    while (getline(f, line)) {
        if (line.empty()) continue;
        istringstream ss(line);
        string t1,t2,t3,t4,t5;
        getline(ss,t1,'|'); getline(ss,t2,'|');
        getline(ss,t3,'|'); getline(ss,t4,'|'); getline(ss,t5,'|');
        printf("  %-8s  %-5s  %10s  %6s  %-12s\n",
               t1.c_str(),t2.c_str(),t3.c_str(),t4.c_str(),t5.c_str());
    }

    printf("=================================================================\n");
    printf("\nPress ENTER to continue...");
    cin.get();
}

/* ─────────────────────────────────────────────
   SEARCH HISTORY BY TICKER (uses recursion)
───────────────────────────────────────────── */
void searchHistory() {
    printf("\033[2J\033[H");
    printf("=================================================================\n");
    printf("  STOCK PORTFOLIO TRACKER  |  Search Transaction History\n");
    printf("=================================================================\n");

    string ticker;
    printf("  Enter Ticker to search : "); getline(cin, ticker);
    string key = ticker;
    transform(key.begin(), key.end(), key.begin(), ::toupper);

    ifstream f(HISTORY_FILE);
    if (!f.is_open()) {
        printf("  No transaction history found.\n");
        printf("\nPress ENTER to continue...");
        cin.get();
        return;
    }

    vector<string> lines;
    string line;
    while (getline(f, line))
        if (!line.empty()) lines.push_back(line);
    f.close();

    printf("  %-8s  %-5s  %10s  %6s  %-12s\n",
           "TICKER","TYPE","PRICE(Rs)","QTY","DATE");
    printf("-----------------------------------------------------------------\n");

    /* Recursive search */
    searchHistoryRecursive(lines, key, 0);

    printf("=================================================================\n");
    printf("\nPress ENTER to continue...");
    cin.get();
}

/* ─────────────────────────────────────────────
   MAIN MENU
───────────────────────────────────────────── */
void printMenu() {
    printf("\033[2J\033[H");
    printf("==================================================\n");
    printf("       STOCK PORTFOLIO TRACKER  v2.0 (C++)\n");
    printf("==================================================\n");
    printf("  1. View Portfolio\n");
    printf("  2. Buy Stock\n");
    printf("  3. Sell Stock\n");
    printf("  4. Update Current Price\n");
    printf("  5. Transaction History\n");
    printf("  6. Search Stock (Portfolio)\n");
    printf("  7. Search Transaction History\n");
    printf("  0. Exit\n");
    printf("--------------------------------------------------\n");
    printf("  Enter choice : ");
}

/* ─────────────────────────────────────────────
   MAIN
───────────────────────────────────────────── */
int main() {
    try {
        Portfolio portfolio;   /* Constructor loads from file */
        string choice;

        while (true) {
            printMenu();
            getline(cin, choice);

            try {
                int opt = stoi(choice);
                switch (opt) {
                    case 1: portfolio.viewPortfolio(); break;
                    case 2: portfolio.buyStock();      break;
                    case 3: portfolio.sellStock();     break;
                    case 4: portfolio.updatePrice();   break;
                    case 5: viewHistory();             break;
                    case 6: portfolio.searchStock();   break;
                    case 7: searchHistory();           break;
                    case 0:
                        printf("\n  Goodbye! Portfolio saved.\n\n");
                        return 0;
                    default:
                        printf("  [ERROR] Invalid option. Try again.\n");
                        printf("\nPress ENTER to continue...");
                        cin.get();
                }
            } catch (const invalid_argument&) {
                printf("  [ERROR] Please enter a number.\n");
                printf("\nPress ENTER to continue...");
                cin.get();
            }
        }
    } catch (const exception& e) {
        /* Top-level catch — handles any unexpected fatal error */
        cerr << "\n  [FATAL] " << e.what() << endl;
        return 1;
    }

    return 0;
}