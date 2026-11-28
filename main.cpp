/*
 * RouteWise - Smart Delivery and Route Optimization System
 * File 3 of 3: main.cpp  (menu and input handling)
 */

#include "routewise.h"

#include <iostream>
#include <string>

using namespace std;

/* Thrown when standard input is closed so the program can exit cleanly
 * (and still run all destructors that free the dynamic memory). */
struct InputClosed {};

/* ---------------------------------------------------------------------
 *  Safe input helpers (never leave cin in a failed state)
 * --------------------------------------------------------------------- */

static string readLine(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) throw InputClosed();
    return trimText(s);
}

static bool isNumber(const string& s, bool allowDecimal) {
    if (s.empty()) return false;
    int dots = 0;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '.' && allowDecimal && dots == 0 && s.size() > 1) { dots++; continue; }
        if (!isDigitChar(s[i])) return false;
    }
    return true;
}

static int readInt(const string& prompt, int lo, int hi) {
    while (true) {
        string s = readLine(prompt);
        if (isNumber(s, false) && s.size() < 9) {
            int v = toInt(s);
            if (v >= lo && v <= hi) return v;
        }
        cout << "  Please enter a whole number between " << lo << " and " << hi << ".\n";
    }
}

static double readPositiveDouble(const string& prompt) {
    while (true) {
        string s = readLine(prompt);
        if (isNumber(s, true) && s.size() < 12) {
            double v = toDouble(s);
            if (v > 0) return v;
        }
        cout << "  Please enter a positive number.\n";
    }
}

/* ---------------------------------------------------------------------
 *  Menu
 * --------------------------------------------------------------------- */

static void printMenu() {
    cout << "\n==========================================\n"
        "        ROUTEWISE DELIVERY SYSTEM\n"
        "==========================================\n"
        " 1.  Register Customer\n"
        " 2.  Register Parcel\n"
        " 3.  Search Parcel\n"
        " 4.  Add Normal Delivery Request\n"
        " 5.  Add Urgent Delivery Request\n"
        " 6.  Process Next Delivery\n"
        " 7.  Mark Parcel as Delivered\n"
        " 8.  Undo Last Operation\n"
        " 9.  Display Pending Deliveries\n"
        " 10. Display Parcel Records\n"
        " 11. Display City Network\n"
        " 12. BFS Network Traversal\n"
        " 13. DFS Network Traversal\n"
        " 14. Find Shortest Delivery Route\n"
        " 15. Generate Minimum Delivery Network\n"
        " 16. Compare BST and AVL Performance\n"
        " 17. Display System Statistics\n"
        " 18. Exit\n"
        "==========================================\n";
}

static void networkMenu(RouteWise& app) {
    while (true) {
        app.showNetwork();
        cout << "\n  1. Add location\n  2. Add / update road\n  0. Back\n";
        int c = readInt("  Choice: ", 0, 2);
        if (c == 0) return;
        if (c == 1) {
            app.addLocation(readLine("  New location name: "));
        }
        else {
            if (app.locationCount() < 2) {
                cout << "  Add at least two locations first.\n";
                continue;
            }
            app.showLocations();
            string a = readLine("  First location (name or number): ");
            string b = readLine("  Second location (name or number): ");
            int w = readInt("  Distance in km: ", 1, 100000);
            app.addRoad(a, b, w);
        }
    }
}

static bool requireNetwork(const RouteWise& app) {
    if (app.locationCount() == 0) {
        cout << "The city network is empty. Add locations first (option 11).\n";
        return false;
    }
    return true;
}

static void run(RouteWise& app) {
    while (true) {
        printMenu();
        int choice = readInt("Enter your choice: ", 1, 18);

        switch (choice) {
        case 1: {
            string name = readLine("Customer name: ");
            string phone = readLine("Phone number: ");
            string address = readLine("Address: ");
            app.registerCustomer(name, phone, address);
            break;
        }
        case 2: {
            if (!requireNetwork(app)) break;
            int cid = readInt("Customer ID: ", 0, 99999999);
            cout << "Locations:\n";
            app.showLocations();
            string src = readLine("Source (name or number): ");
            string dst = readLine("Destination (name or number): ");
            double wt = readPositiveDouble("Weight (kg): ");
            int pr = readInt("Priority (1 = lowest ... 5 = highest): ", 1, 5);
            app.registerParcel(cid, src, dst, wt, pr);
            break;
        }
        case 3:
            app.searchParcel(readInt("Tracking ID: ", 0, 99999999));
            break;
        case 4:
            app.addNormalRequest(readInt("Tracking ID: ", 0, 99999999));
            break;
        case 5:
            app.addUrgentRequest(readInt("Tracking ID: ", 0, 99999999));
            break;
        case 6:
            app.processNext();
            break;
        case 7:
            app.markDelivered(readInt("Tracking ID: ", 0, 99999999));
            break;
        case 8:
            app.undoLast();
            break;
        case 9:
            app.displayPending();
            break;
        case 10:
            app.displayRecords();
            break;
        case 11:
            networkMenu(app);
            break;
        case 12:
        case 13: {
            if (!requireNetwork(app)) break;
            app.showLocations();
            string start = readLine("Start location (name or number): ");
            string dest = readLine("Destination to check reachability (blank to skip): ");
            if (choice == 12) app.runBFS(start, dest);
            else app.runDFS(start, dest);
            break;
        }
        case 14: {
            if (!requireNetwork(app)) break;
            app.showLocations();
            string from = readLine("Source (name or number): ");
            string to = readLine("Destination (name or number): ");
            app.findRoute(from, to);
            break;
        }
        case 15:
            if (requireNetwork(app)) app.buildMST();
            break;
        case 16: {
            int n = readInt("Also run a demo with N sorted parcels? (0 to skip, max 2000): ", 0, 2000);
            app.compareTrees(n);
            break;
        }
        case 17:
            app.showStatistics();
            break;
        case 18:
            cout << "Thank you for using RouteWise. Goodbye!\n";
            return;
        }
    }
}

int main(int argc, char* argv[]) {
    RouteWise app;      // all structures are destroyed (memory released) when main returns

    string dataFile = (argc > 1) ? argv[1] : "routewise_data.txt";
    if (!app.loadFromFile(dataFile)) {
        cout << "Data file '" << dataFile << "' not found. ";
        app.loadSampleData();
    }

    try {
        run(app);
    }
    catch (const InputClosed&) {
        cout << "\nInput closed. Exiting.\n";
    }
    return 0;
}