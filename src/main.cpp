#include <iostream>
#include <limits>
#include <stdexcept>
#include <cstdlib>
#include <vector>
#include "HabitTracker.h"
using namespace std;

int readInt(const string& prompt) {
    int x;
    cout << prompt;
    while (!(cin >> x)) {
        if (cin.eof()) exit(0);               // no more input
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid number. Try again: ";
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    return x;
}

string readLine(const string& prompt) {
    string s;
    cout << prompt;
    getline(cin, s);
    return s;
}

int main() {
    HabitTracker tracker;
    try {
        tracker.loadFromFile();
    } catch (const exception& e) {
        cout << "Load error: " << e.what() << endl;
    }

    // First run: ask name and reward category
    if (tracker.getUser().getName() == "Guest") {
        string name = readLine("Enter your name: ");
        tracker.getUser().setName(name.empty() ? "User" : name);
        cout << "Choose your reward category:\n"
             << "1. Beauty and Makeup\n2. Sports and Fitness\n3. Books and Stationery\n"
             << "4. Tech Gadgets\n5. Food and Cafes\n";
        int c = readInt("Choice: ");
        string cats[] = {"Beauty and Makeup", "Sports and Fitness", "Books and Stationery",
                         "Tech Gadgets", "Food and Cafes"};
        if (c < 1 || c > 5) c = 1;
        tracker.getUser().setRewardCategory(cats[c - 1]);
    }

    cout << "Welcome, " << tracker.getUser().getName() << "!" << endl;

    int choice;
    do {
        cout << "\n===== StreakForge =====\n"
             << "1. Add Daily habit\n"
             << "2. Add Weekly habit\n"
             << "3. Add Smart habit (with reminder)\n"
             << "4. View all habits\n"
             << "5. Mark habit as done\n"
             << "6. Show freezes left\n"
             << "7. Search habit\n"
             << "8. Delete habit\n"
             << "9. Weekly Rank Report\n"
             << "10. View my coupons\n"
             << "11. Habit count per category\n"
             << "12. Next day\n"
             << "13. Save and Exit\n";
        choice = readInt("Choose: ");

        try {
            switch (choice) {
            case 1: {
                string n = readLine("Habit name: ");
                string c = readLine("Category: ");
                tracker.addHabit(n, c);
                cout << "Daily habit added." << endl;
                break;
            }
            case 2: {
                string n = readLine("Habit name: ");
                string c = readLine("Category: ");
                tracker.addWeeklyHabit(n, c);
                cout << "Weekly habit added." << endl;
                break;
            }
            case 3: {
                string n = readLine("Habit name: ");
                string c = readLine("Category: ");
                string m = readLine("Reminder message: ");
                tracker.addHabit(n, c, m);
                cout << "Smart habit added." << endl;
                break;
            }
            case 4: tracker.showHabits(); break;
            case 5: tracker.markHabitDone(readInt("Habit number: ")); break;
            case 6: cout << "Freezes left: " << tracker.freezesLeft() << endl; break;
            case 7: {
                int how = readInt("Search by 1) name or 2) minimum streak: ");
                if (how == 1) tracker.searchHabit(readLine("Name: "));
                else if (how == 2) tracker.searchHabit(readInt("Minimum streak: "));
                else throw invalid_argument("Please choose 1 or 2.");
                break;
            }
            case 8: tracker.deleteHabit(readInt("Habit number: ")); break;
            case 9: tracker.showRankReport(); break;
            case 10: tracker.showCoupons(); break;
            case 11: tracker.showCategoryCounts(); break;
            case 12: {
                vector<int> missed = tracker.nextDay();
                for (int n : missed) {
                    cout << "Habit " << n << " was not done yesterday. Use a Streak Freeze? (1 = yes, 2 = no): ";
                    int use = readInt("");
                    try {
                        if (use == 1) tracker.useStreakFreeze(n);
                        else tracker.breakStreak(n);
                    } catch (const exception& e) {
                        cout << "Error: " << e.what() << endl;
                        tracker.breakStreak(n);
                    }
                }
                break;
            }
            case 13: break;
            default:
                throw invalid_argument("Please choose a number from the menu.");
            }
        } catch (const exception& e) {
            cout << "Error: " << e.what() << endl;
        }
    } while (choice != 13);

    try {
        tracker.saveToFile();
    } catch (const exception& e) {
        cout << "Save error: " << e.what() << endl;
    }
    return 0;
}
