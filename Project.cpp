/*
 * RAILWAY TICKET BOOKING SYSTEM - C++14 compatible
 * No C++17 extensions (no structured bindings)
 * All DSA topics retained.
 */

#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <queue>
#include <stack>
#include <algorithm>
#include <iomanip>
#include <cstdlib>
#include <ctime>
#include <climits>

using namespace std;

// ---------------------- PNR Generator ----------------------
static int pnrCounter = 1000;
string generatePNR()
{
    string letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    string pnr = "R";
    pnr += letters[rand() % 26];
    pnr += letters[rand() % 26];
    pnr += letters[rand() % 26];
    pnr += to_string(++pnrCounter);
    return pnr;
}

// ---------------------- Doubly Linked List: Seat ----------------------
struct SeatNode
{
    int seatNumber;
    string berth;
    string passengerName;
    bool isOccupied;
    SeatNode *prev;
    SeatNode *next;

    SeatNode(int num, const string &b)
        : seatNumber(num), berth(b), passengerName(""), isOccupied(false), prev(nullptr), next(nullptr) {}
};

class CoachLinkedList
{
public:
    SeatNode *head;
    SeatNode *tail;
    int totalSeats;
    int availableSeats;

    CoachLinkedList(int seats) : head(nullptr), tail(nullptr), totalSeats(seats), availableSeats(seats)
    {
        string berths[] = {"Lower", "Middle", "Upper", "Side-Lower", "Side-Upper"};
        for (int i = 1; i <= seats; ++i)
        {
            SeatNode *node = new SeatNode(i, berths[(i - 1) % 5]);
            if (!head)
                head = tail = node;
            else
            {
                tail->next = node;
                node->prev = tail;
                tail = node;
            }
        }
    }

    vector<SeatNode *> findFreeSeats(int n)
    {
        vector<SeatNode *> freeSeats;
        SeatNode *curr = head;
        while (curr && (int)freeSeats.size() < n)
        {
            if (!curr->isOccupied)
                freeSeats.push_back(curr);
            curr = curr->next;
        }
        if ((int)freeSeats.size() == n)
            return freeSeats;
        return {};
    }

    bool allocateSeats(int n, const string &passengerName, vector<int> &allocated)
    {
        vector<SeatNode *> seats = findFreeSeats(n);
        if (seats.empty())
            return false;
        for (size_t i = 0; i < seats.size(); ++i)
        {
            SeatNode *s = seats[i];
            s->isOccupied = true;
            s->passengerName = passengerName;
            allocated.push_back(s->seatNumber);
        }
        availableSeats -= n;
        return true;
    }

    void freeSeats(const vector<int> &seatNums)
    {
        SeatNode *curr = head;
        while (curr)
        {
            for (size_t i = 0; i < seatNums.size(); ++i)
            {
                if (curr->seatNumber == seatNums[i])
                {
                    curr->isOccupied = false;
                    curr->passengerName = "";
                    availableSeats++;
                }
            }
            curr = curr->next;
        }
    }

    void printSeats()
    {
        SeatNode *curr = head;
        cout << "  Seat# | Berth       | Status     | Passenger\n";
        cout << "  ------|-------------|------------|-----------\n";
        while (curr)
        {
            cout << "  " << setw(5) << curr->seatNumber << " | "
                 << setw(11) << curr->berth << " | "
                 << setw(10) << (curr->isOccupied ? "Occupied" : "Free") << " | "
                 << curr->passengerName << "\n";
            curr = curr->next;
        }
    }

    ~CoachLinkedList()
    {
        SeatNode *curr = head;
        while (curr)
        {
            SeatNode *next = curr->next;
            delete curr;
            curr = next;
        }
    }
};

// ---------------------- Train ----------------------
struct Train
{
    int trainNumber;
    string name;
    string source;
    string destination;
    int departureTime;
    int arrivalTime;
    vector<string> daysOfOperation;
    int totalSeats;
    CoachLinkedList *coach;

    Train(int num, const string &nm, const string &src, const string &dst,
          int dep, int arr, const vector<string> &days, int seats)
        : trainNumber(num), name(nm), source(src), destination(dst),
          departureTime(dep), arrivalTime(arr), daysOfOperation(days),
          totalSeats(seats), coach(new CoachLinkedList(seats)) {}

    int availableSeats() const { return coach->availableSeats; }
    int maxWaitlist() const { return max(1, totalSeats / 10); }

    ~Train() { delete coach; }
};

// ---------------------- Booking ----------------------
struct Booking
{
    string pnr;
    string passengerName;
    int age;
    int trainNumber;
    string date;
    int numSeats;
    vector<int> seatNumbers;
    string status;
    string username;
};

// ---------------------- Action for Undo ----------------------
struct Action
{
    string type; // "CANCEL"
    Booking booking;
};

// ---------------------- Main System ----------------------
class RailwayBookingSystem
{
    unordered_map<int, Train *> trains;
    unordered_map<string, Booking> bookings;
    unordered_map<int, queue<string>> waitlist;
    unordered_map<int, unordered_set<int>> allocatedSeats;
    stack<Action> undoStack;

    // User management
    unordered_map<string, string> userCredentials;
    unordered_map<string, vector<string>> userBookings;

    // DP fare graph
    vector<string> stations;
    vector<vector<int>> fare;

    bool isAdminLoggedIn;
    string currentUser;

public:
    RailwayBookingSystem() : isAdminLoggedIn(false), currentUser("")
    {
        addTrain(12345, "Rajdhani Express", "Delhi", "Mumbai", 600, 2200, {"Mon", "Wed", "Fri"}, 20);
        addTrain(22222, "Shatabdi Express", "Delhi", "Agra", 700, 1000, {"Daily"}, 15);
        addTrain(11111, "Duronto Express", "Mumbai", "Pune", 800, 1100, {"Tue", "Thu", "Sat"}, 10);
        addTrain(33333, "Garib Rath", "Delhi", "Jaipur", 1200, 1700, {"Daily"}, 12);

        stations.push_back("Delhi");
        stations.push_back("Mumbai");
        stations.push_back("Pune");
        stations.push_back("Agra");
        stations.push_back("Jaipur");
        int n = stations.size();
        fare.assign(n, vector<int>(n, -1));
        auto addFare = [&](int a, int b, int f)
        { fare[a][b] = fare[b][a] = f; };
        addFare(0, 1, 1500);
        addFare(1, 2, 300);
        addFare(0, 3, 250);
        addFare(0, 4, 400);
        addFare(3, 4, 200);
        addFare(3, 1, 1200);

        userCredentials["alice"] = "alice123";
        userCredentials["bob"] = "bob123";
    }

    ~RailwayBookingSystem()
    {
        for (unordered_map<int, Train *>::iterator it = trains.begin(); it != trains.end(); ++it)
            delete it->second;
    }

    void mainMenu()
    {
        cout << "\n╔══════════════════════════════════════╗\n";
        cout << "║   RAILWAY TICKET BOOKING SYSTEM      ║\n";
        cout << "╚══════════════════════════════════════╝\n";
        cout << "1. Admin Login\n2. User Login\n3. Create New User Account\n0. Exit\nChoice: ";
        int ch;
        cin >> ch;
        cin.ignore();
        if (ch == 1)
            adminLogin();
        else if (ch == 2)
            userLogin();
        else if (ch == 3)
            createUser();
        else if (ch == 0)
            exit(0);
        else
        {
            cout << "Invalid choice.\n";
            mainMenu();
        }
    }

    void adminLogin()
    {
        string pass;
        cout << "Admin Password: ";
        getline(cin, pass);
        if (pass == "admin123")
        {
            isAdminLoggedIn = true;
            adminMenu();
        }
        else
        {
            cout << "Wrong password.\n";
            mainMenu();
        }
    }

    void userLogin()
    {
        string uname, pwd;
        cout << "Username: ";
        getline(cin, uname);
        cout << "Password: ";
        getline(cin, pwd);
        if (userCredentials.count(uname) && userCredentials[uname] == pwd)
        {
            currentUser = uname;
            userMenu();
        }
        else
        {
            cout << "Invalid credentials.\n";
            mainMenu();
        }
    }

    void createUser()
    {
        string uname, pwd;
        cout << "New Username: ";
        getline(cin, uname);
        if (userCredentials.count(uname))
        {
            cout << "Username already exists.\n";
            mainMenu();
            return;
        }
        cout << "Password: ";
        getline(cin, pwd);
        userCredentials[uname] = pwd;
        userBookings[uname] = vector<string>();
        cout << "Account created! Please login.\n";
        mainMenu();
    }

    void adminMenu()
    {
        int choice;
        do
        {
            cout << "\n===== ADMIN MENU =====\n";
            cout << "1. Add Train\n2. Remove Train\n3. List All Trains\n4. Show Coach Seats\n";
            cout << "5. Show All Bookings\n6. Show Waitlist (by Train)\n7. Undo Last Cancellation\n";
            cout << "8. Suggest Train (Greedy)\n9. Compute Min Fare (DP)\n0. Logout\nChoice: ";
            cin >> choice;
            cin.ignore();
            switch (choice)
            {
            case 1:
            {
                int num, dep, arr, seats;
                string name, src, dst;
                cout << "Train Number: ";
                cin >> num;
                cin.ignore();
                cout << "Name: ";
                getline(cin, name);
                cout << "Source: ";
                getline(cin, src);
                cout << "Destination: ";
                getline(cin, dst);
                cout << "Departure (HHMM): ";
                cin >> dep;
                cin.ignore();
                cout << "Arrival (HHMM): ";
                cin >> arr;
                cin.ignore();
                cout << "Total Seats: ";
                cin >> seats;
                cin.ignore();
                addTrain(num, name, src, dst, dep, arr, vector<string>(1, "Daily"), seats);
                break;
            }
            case 2:
            {
                int num;
                cout << "Train Number: ";
                cin >> num;
                cin.ignore();
                removeTrain(num);
                break;
            }
            case 3:
                listTrains();
                break;
            case 4:
            {
                int num;
                cout << "Train Number: ";
                cin >> num;
                cin.ignore();
                showCoach(num);
                break;
            }
            case 5:
                showAllBookings();
                break;
            case 6:
            {
                int num;
                cout << "Train Number: ";
                cin >> num;
                cin.ignore();
                showWaitlist(num);
                break;
            }
            case 7:
                undoLastAction();
                break;
            case 8:
            {
                string src, dst;
                int dep, arr;
                cout << "Source: ";
                getline(cin, src);
                cout << "Destination: ";
                getline(cin, dst);
                cout << "Earliest Dep (HHMM): ";
                cin >> dep;
                cin.ignore();
                cout << "Latest Arr (HHMM): ";
                cin >> arr;
                cin.ignore();
                suggestTrains(src, dst, dep, arr);
                break;
            }
            case 9:
            {
                string src, dst;
                cout << "Source: ";
                getline(cin, src);
                cout << "Destination: ";
                getline(cin, dst);
                computeMinFare(src, dst);
                break;
            }
            case 0:
                isAdminLoggedIn = false;
                mainMenu();
                return;
            default:
                cout << "Invalid choice.\n";
            }
        } while (true);
    }

    void userMenu()
    {
        int choice;
        do
        {
            cout << "\n===== USER MENU (Logged in as " << currentUser << ") =====\n";
            cout << "1. Book Ticket\n2. Cancel Ticket\n3. Show My Bookings\n";
            cout << "4. Show Waitlist (by Train)\n5. Suggest Train (Greedy)\n";
            cout << "6. Compute Min Fare (DP)\n7. List All Trains\n0. Logout\nChoice: ";
            cin >> choice;
            cin.ignore();
            switch (choice)
            {
            case 1:
            {
                string name, date;
                int age, tNum, seats;
                cout << "Passenger Name: ";
                getline(cin, name);
                cout << "Age: ";
                cin >> age;
                cin.ignore();
                cout << "Train Number: ";
                cin >> tNum;
                cin.ignore();
                cout << "Date (DD/MM/YY): ";
                getline(cin, date);
                cout << "Number of Seats: ";
                cin >> seats;
                cin.ignore();
                bookTicket(name, age, tNum, date, seats);
                break;
            }
            case 2:
            {
                string pnr;
                cout << "Enter PNR: ";
                getline(cin, pnr);
                cancelTicket(pnr);
                break;
            }
            case 3:
                showMyBookings();
                break;
            case 4:
            {
                int num;
                cout << "Train Number: ";
                cin >> num;
                cin.ignore();
                showWaitlist(num);
                break;
            }
            case 5:
            {
                string src, dst;
                int dep, arr;
                cout << "Source: ";
                getline(cin, src);
                cout << "Destination: ";
                getline(cin, dst);
                cout << "Earliest Dep (HHMM): ";
                cin >> dep;
                cin.ignore();
                cout << "Latest Arr (HHMM): ";
                cin >> arr;
                cin.ignore();
                suggestTrains(src, dst, dep, arr);
                break;
            }
            case 6:
            {
                string src, dst;
                cout << "Source: ";
                getline(cin, src);
                cout << "Destination: ";
                getline(cin, dst);
                computeMinFare(src, dst);
                break;
            }
            case 7:
                listTrains();
                break;
            case 0:
                currentUser = "";
                mainMenu();
                return;
            default:
                cout << "Invalid choice.\n";
            }
        } while (true);
    }

    // ---------------------- Core Functions ----------------------
    void addTrain(int num, const string &name, const string &src, const string &dst,
                  int dep, int arr, vector<string> days, int seats)
    {
        if (trains.count(num))
        {
            cout << "Train " << num << " already exists.\n";
            return;
        }
        trains[num] = new Train(num, name, src, dst, dep, arr, days, seats);
        waitlist[num] = queue<string>();
        allocatedSeats[num] = unordered_set<int>();
        cout << "Train " << num << " (" << name << ") added.\n";
    }

    void removeTrain(int num)
    {
        if (!trains.count(num))
        {
            cout << "Train not found.\n";
            return;
        }
        delete trains[num];
        trains.erase(num);
        waitlist.erase(num);
        allocatedSeats.erase(num);
        cout << "Train " << num << " removed.\n";
    }

    void listTrains()
    {
        cout << "\n=== All Trains ===\n";
        cout << left << setw(8) << "Train#" << setw(22) << "Name"
             << setw(12) << "Source" << setw(14) << "Dest"
             << setw(8) << "Dep" << setw(8) << "Arr"
             << setw(8) << "Avail" << "Days\n";
        cout << string(90, '-') << "\n";
        for (unordered_map<int, Train *>::iterator it = trains.begin(); it != trains.end(); ++it)
        {
            int num = it->first;
            Train *t = it->second;
            string days;
            for (size_t i = 0; i < t->daysOfOperation.size(); ++i)
                days += t->daysOfOperation[i] + " ";
            cout << left << setw(8) << num << setw(22) << t->name
                 << setw(12) << t->source << setw(14) << t->destination
                 << setw(8) << t->departureTime << setw(8) << t->arrivalTime
                 << setw(8) << t->availableSeats() << days << "\n";
        }
    }

    void bookTicket(const string &pname, int age, int trainNum, const string &date, int numSeats)
    {
        if (!trains.count(trainNum))
        {
            cout << "Train not found.\n";
            return;
        }
        if (currentUser.empty() && !isAdminLoggedIn)
        {
            cout << "Not logged in.\n";
            return;
        }

        Train *t = trains[trainNum];
        string pnr = generatePNR();
        Booking b;
        b.pnr = pnr;
        b.passengerName = pname;
        b.age = age;
        b.trainNumber = trainNum;
        b.date = date;
        b.numSeats = numSeats;
        b.username = currentUser;

        if (t->availableSeats() >= numSeats)
        {
            if (!t->coach->allocateSeats(numSeats, pname, b.seatNumbers))
            {
                cout << "Seat allocation failed.\n";
                return;
            }
            for (size_t i = 0; i < b.seatNumbers.size(); ++i)
                allocatedSeats[trainNum].insert(b.seatNumbers[i]);
            b.status = "Confirmed";
            bookings[pnr] = b;
            userBookings[currentUser].push_back(pnr);
            cout << "\n✔ Booking CONFIRMED!\n";
            cout << "  PNR: " << pnr << "\n  Passenger: " << pname << "\n  Train: " << t->name
                 << "\n  Date: " << date << "\n  Seats: ";
            for (size_t i = 0; i < b.seatNumbers.size(); ++i)
                cout << b.seatNumbers[i] << " ";
            cout << "\n";
        }
        else
        {
            int wlSize = waitlist[trainNum].size();
            if (wlSize >= t->maxWaitlist())
            {
                cout << "✘ No seats & waitlist full. Booking rejected.\n";
                return;
            }
            b.status = "Waitlisted";
            bookings[pnr] = b;
            userBookings[currentUser].push_back(pnr);
            waitlist[trainNum].push(pnr);
            cout << "\n⚠ No seats. Added to WAITLIST (Pos " << (wlSize + 1) << ").\n";
            cout << "  PNR: " << pnr << "\n";
        }
    }

    void cancelTicket(const string &pnr)
    {
        if (!bookings.count(pnr))
        {
            cout << "Invalid PNR.\n";
            return;
        }
        Booking b = bookings[pnr];
        if (!isAdminLoggedIn && b.username != currentUser)
        {
            cout << "You are not authorized to cancel this booking.\n";
            return;
        }

        Train *t = trains[b.trainNumber];
        if (isAdminLoggedIn)
            undoStack.push({"CANCEL", b});

        if (b.status == "Confirmed")
        {
            t->coach->freeSeats(b.seatNumbers);
            for (size_t i = 0; i < b.seatNumbers.size(); ++i)
                allocatedSeats[b.trainNumber].erase(b.seatNumbers[i]);

            if (!waitlist[b.trainNumber].empty())
            {
                string wPnr = waitlist[b.trainNumber].front();
                waitlist[b.trainNumber].pop();
                Booking &wb = bookings[wPnr];
                vector<int> newSeats;
                if (t->coach->allocateSeats(wb.numSeats, wb.passengerName, newSeats))
                {
                    wb.seatNumbers = newSeats;
                    wb.status = "Confirmed";
                    for (size_t i = 0; i < newSeats.size(); ++i)
                        allocatedSeats[b.trainNumber].insert(newSeats[i]);
                    cout << "\n✔ Waitlisted passenger promoted to Confirmed!\n";
                    cout << "  PNR: " << wPnr << " | " << wb.passengerName << " | Seats: ";
                    for (size_t i = 0; i < newSeats.size(); ++i)
                        cout << newSeats[i] << " ";
                    cout << "\n";
                }
            }
        }
        else
        {
            queue<string> newQ;
            queue<string> &wq = waitlist[b.trainNumber];
            while (!wq.empty())
            {
                if (wq.front() != pnr)
                    newQ.push(wq.front());
                wq.pop();
            }
            wq = newQ;
        }

        vector<string> &userVec = userBookings[b.username];
        userVec.erase(remove(userVec.begin(), userVec.end(), pnr), userVec.end());
        bookings.erase(pnr);
        cout << "\n✔ Booking " << pnr << " CANCELLED.\n";
    }

    void showMyBookings()
    {
        cout << "\n=== My Bookings ===\n";
        vector<string> &pnrs = userBookings[currentUser];
        if (pnrs.empty())
        {
            cout << "No bookings found.\n";
            return;
        }
        for (size_t i = 0; i < pnrs.size(); ++i)
        {
            const string &pnr = pnrs[i];
            if (bookings.count(pnr))
            {
                Booking &b = bookings[pnr];
                cout << "PNR: " << b.pnr << " | Train: " << b.trainNumber
                     << " | Date: " << b.date << " | Seats: ";
                for (size_t j = 0; j < b.seatNumbers.size(); ++j)
                    cout << b.seatNumbers[j] << " ";
                cout << " | Status: " << b.status << "\n";
            }
        }
    }

    void showAllBookings()
    {
        if (!isAdminLoggedIn)
        {
            cout << "Admin only.\n";
            return;
        }
        cout << "\n=== All Bookings ===\n";
        if (bookings.empty())
        {
            cout << "No bookings.\n";
            return;
        }
        for (unordered_map<string, Booking>::iterator it = bookings.begin(); it != bookings.end(); ++it)
        {
            Booking &b = it->second;
            cout << "PNR: " << b.pnr << " | User: " << b.username
                 << " | Train: " << b.trainNumber << " | Date: " << b.date
                 << " | Status: " << b.status << "\n";
        }
    }

    void showWaitlist(int trainNum)
    {
        if (!trains.count(trainNum))
        {
            cout << "Train not found.\n";
            return;
        }
        queue<string> wq = waitlist[trainNum];
        if (wq.empty())
        {
            cout << "Waitlist empty.\n";
            return;
        }
        cout << "\n=== Waitlist for Train " << trainNum << " ===\n";
        int pos = 1;
        while (!wq.empty())
        {
            string pnr = wq.front();
            wq.pop();
            Booking &b = bookings[pnr];
            cout << "  " << pos++ << ". PNR: " << pnr << " | " << b.passengerName
                 << " | Seats: " << b.numSeats << "\n";
        }
    }

    void showCoach(int trainNum)
    {
        if (!trains.count(trainNum))
        {
            cout << "Train not found.\n";
            return;
        }
        cout << "\n=== Coach Seats for Train " << trainNum << " ===\n";
        trains[trainNum]->coach->printSeats();
    }

    // Greedy Activity Selection
    void suggestTrains(const string &src, const string &dst, int prefDep, int prefArr)
    {
        cout << "\n=== Train Suggestions (Greedy Activity Selection) ===\n";
        cout << "  Route: " << src << " → " << dst << "\n";
        cout << "  Preferred window: " << prefDep << " - " << prefArr << "\n\n";

        vector<Train *> candidates;
        for (unordered_map<int, Train *>::iterator it = trains.begin(); it != trains.end(); ++it)
        {
            Train *t = it->second;
            if (t->source == src && t->destination == dst)
                candidates.push_back(t);
        }

        if (candidates.empty())
        {
            cout << "  No trains on this route.\n";
            return;
        }

        vector<Train *> inWindow;
        for (size_t i = 0; i < candidates.size(); ++i)
        {
            Train *t = candidates[i];
            if (t->departureTime >= prefDep && t->arrivalTime <= prefArr)
                inWindow.push_back(t);
        }

        if (inWindow.empty())
        {
            cout << "  No trains fit your time window. Showing all:\n";
            inWindow = candidates;
        }

        sort(inWindow.begin(), inWindow.end(),
             [](Train *a, Train *b)
             { return a->arrivalTime < b->arrivalTime; });

        vector<Train *> selected;
        int lastEnd = -1;
        for (size_t i = 0; i < inWindow.size(); ++i)
        {
            Train *t = inWindow[i];
            if (t->departureTime >= lastEnd)
            {
                selected.push_back(t);
                lastEnd = t->arrivalTime;
            }
        }

        cout << "  Recommended (non-overlapping):\n";
        for (size_t i = 0; i < selected.size(); ++i)
        {
            Train *t = selected[i];
            cout << "  Train " << t->trainNumber << " | " << t->name
                 << " | Dep: " << t->departureTime << " | Arr: " << t->arrivalTime
                 << " | Available: " << t->availableSeats() << "\n";
        }
    }

    // Dynamic Programming: Minimum Fare (Floyd-Warshall)
    void computeMinFare(const string &src, const string &dst)
    {
        cout << "\n=== Minimum Fare Calculation (DP) ===\n";
        cout << "  From: " << src << "  To: " << dst << "\n\n";

        int n = stations.size();
        int s = -1, d = -1;
        for (int i = 0; i < n; ++i)
        {
            if (stations[i] == src)
                s = i;
            if (stations[i] == dst)
                d = i;
        }
        if (s == -1 || d == -1)
        {
            cout << "  Station not found.\n  Available: ";
            for (size_t i = 0; i < stations.size(); ++i)
                cout << stations[i] << " ";
            cout << "\n";
            return;
        }

        vector<vector<int>> dist = fare;
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
                if (dist[i][j] == -1 && i != j)
                    dist[i][j] = INT_MAX / 2;

        for (int k = 0; k < n; ++k)
            for (int i = 0; i < n; ++i)
                for (int j = 0; j < n; ++j)
                    if (dist[i][k] + dist[k][j] < dist[i][j])
                        dist[i][j] = dist[i][k] + dist[k][j];

        if (dist[s][d] >= INT_MAX / 2)
        {
            cout << "  No route found.\n";
            return;
        }
        cout << "  Minimum Fare: ₹" << dist[s][d] << "\n";
    }

    void undoLastAction()
    {
        if (!isAdminLoggedIn)
        {
            cout << "Admin only.\n";
            return;
        }
        if (undoStack.empty())
        {
            cout << "Nothing to undo.\n";
            return;
        }
        Action act = undoStack.top();
        undoStack.pop();

        if (act.type == "CANCEL")
        {
            Booking &b = act.booking;
            if (!trains.count(b.trainNumber))
            {
                cout << "Cannot undo: train no longer exists.\n";
                return;
            }
            Train *t = trains[b.trainNumber];
            if (b.status == "Confirmed")
            {
                bool allFree = true;
                for (size_t i = 0; i < b.seatNumbers.size(); ++i)
                {
                    if (allocatedSeats[b.trainNumber].count(b.seatNumbers[i]))
                    {
                        allFree = false;
                        break;
                    }
                }
                if (!allFree)
                {
                    cout << "✘ Cannot undo: seats already taken.\n";
                    return;
                }
                SeatNode *curr = t->coach->head;
                while (curr)
                {
                    for (size_t i = 0; i < b.seatNumbers.size(); ++i)
                    {
                        if (curr->seatNumber == b.seatNumbers[i])
                        {
                            curr->isOccupied = true;
                            curr->passengerName = b.passengerName;
                        }
                    }
                    curr = curr->next;
                }
                t->coach->availableSeats -= b.seatNumbers.size();
                for (size_t i = 0; i < b.seatNumbers.size(); ++i)
                    allocatedSeats[b.trainNumber].insert(b.seatNumbers[i]);
                bookings[b.pnr] = b;
                userBookings[b.username].push_back(b.pnr);
                cout << "✔ Undo: Booking " << b.pnr << " restored.\n";
            }
            else
            {
                bookings[b.pnr] = b;
                userBookings[b.username].push_back(b.pnr);
                waitlist[b.trainNumber].push(b.pnr);
                cout << "✔ Undo: Waitlisted booking " << b.pnr << " restored.\n";
            }
        }
    }
};

int main()
{
    srand(time(0));
    RailwayBookingSystem system;
    system.mainMenu();
    return 0;
}