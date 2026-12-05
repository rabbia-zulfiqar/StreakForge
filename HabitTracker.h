#ifndef HABITTRACKER_H
#define HABITTRACKER_H

#include <vector>
#include <map>
#include <string>
#include <fstream>
#include <algorithm>
#include <stdexcept>
#include "Habits.h"
#include "Coupon.h"
#include "User.h"
#include "utils.h"
using namespace std;

class HabitTracker;
void showWeeklyReport(const HabitTracker& t);   // friend function (defined below)

class HabitTracker {
private:
    vector<Habit*> habits;          // dynamic memory: Habit* pointers
    vector<Coupon> coupons;         // composition: coupons owned by tracker
    User user;                      // composition: one user
    map<string, string> storeFor;   // reward category -> store name
    map<string, string> prefixFor;  // reward category -> code prefix
    int today;                      // current day number (advanced by "Next day")
    string filename;

    Habit* getHabit(int index) const {
        if (index < 1 || index > (int)habits.size())
            throw out_of_range("No habit with that number.");
        return habits[index - 1];
    }

    int badgeLevel(int points) const {
        if (points >= 300) return 3;
        if (points >= 150) return 2;
        if (points >= 50)  return 1;
        return 0;
    }

    int discountFor(int level) const {
        if (level == 1) return 20;
        if (level == 2) return 50;
        return 60;
    }

    string levelLetter(int level) const {
        if (level == 1) return "B";
        if (level == 2) return "S";
        return "G";
    }

    string serialText(size_t n) const {
        string s = to_string(n);
        while (s.size() < 3) s = "0" + s;
        return s;
    }

public:
    HabitTracker(const string& file = "data/streakforge_data.txt")
        : today(0), filename(file) {
        storeFor["Beauty and Makeup"] = "Daraz";
        storeFor["Sports and Fitness"] = "Daraz";
        storeFor["Books and Stationery"] = "Daraz";
        storeFor["Tech Gadgets"] = "Daraz";
        storeFor["Food and Cafes"] = "Foodpanda";

        prefixFor["Beauty and Makeup"] = "BEAUTY";
        prefixFor["Sports and Fitness"] = "SPORTS";
        prefixFor["Books and Stationery"] = "BOOKS";
        prefixFor["Tech Gadgets"] = "TECH";
        prefixFor["Food and Cafes"] = "FOOD";
    }

    ~HabitTracker() {                 // destructor frees all dynamic habits
        for (Habit* h : habits) delete h;
        habits.clear();
    }

    HabitTracker(const HabitTracker&) = delete;             // avoid double delete
    HabitTracker& operator=(const HabitTracker&) = delete;

    User& getUser() { return user; }
    int size() const { return (int)habits.size(); }

    // Function overloading: add habit without reminder (Daily by default)
    void addHabit(const string& name, const string& category) {
        if (name.empty()) throw invalid_argument("Habit name cannot be empty.");
        habits.push_back(new DailyHabit(name, category));
    }

    void addWeeklyHabit(const string& name, const string& category) {
        if (name.empty()) throw invalid_argument("Habit name cannot be empty.");
        habits.push_back(new WeeklyHabit(name, category));
    }

    // Function overloading: Smart habit with a reminder message
    void addHabit(const string& name, const string& category, const string& message) {
        if (name.empty()) throw invalid_argument("Habit name cannot be empty.");
        if (message.empty()) throw invalid_argument("Reminder message cannot be empty.");
        habits.push_back(new SmartHabit(name, category, message));
    }

    // Marks a habit done for today. A missed day (no freeze) breaks the streak.
    void markHabitDone(int index) {
        Habit* h = getHabit(index);
        if (h->getLastDay() == today)
            throw runtime_error("This habit is already done today.");

        if (h->getLastDay() >= 0 && today - h->getLastDay() > 1)
            h->resetStreak();   // safety check; nextDay() normally resolves missed days first

        h->markDone(today);
        cout << h->getName() << " marked done. Streak: " << h->getStreak() << endl;
        issueCoupon(h);
    }

    // Habits whose previous day was not done (and not yet resolved)
    vector<int> missedHabitNumbers() const {
        vector<int> missed;
        for (size_t i = 0; i < habits.size(); i++) {
            int last = habits[i]->getLastDay();
            if (last >= 0 && last < today - 1) missed.push_back((int)i + 1);
        }
        return missed;
    }

    // Streak Freeze (user chooses): protects exactly one missed day
    void useStreakFreeze(int index) {
        Habit* h = getHabit(index);
        int gap = today - h->getLastDay();
        if (h->getLastDay() < 0 || gap < 2)
            throw runtime_error("Nothing to protect: this habit has no missed day.");
        if (gap > 2)
            throw runtime_error("A Streak Freeze protects only one missed day.");
        if (!user.useFreeze())
            throw runtime_error("No Streak Freeze left. Streak is not protected.");
        h->setLastDay(today - 1);
        cout << "Freeze used. Streak of " << h->getName() << " is protected." << endl;
    }

    // No freeze used: the streak breaks
    void breakStreak(int index) {
        Habit* h = getHabit(index);
        h->resetStreak();
        h->setLastDay(today - 1);   // day is resolved, so it is not asked again
        cout << "Streak of " << h->getName() << " is broken (0)." << endl;
    }

    int freezesLeft() const { return user.getFreezesLeft(); }

    // Reward coupon: one coupon per badge level per habit
    void issueCoupon(Habit* h) {
        int level = badgeLevel(h->calculatePoints());
        if (level == 0 || level <= h->getRewardedLevel()) return;

        string cat = user.getRewardCategory();
        string store = storeFor.count(cat) ? storeFor[cat] : "Daraz";
        string prefix = prefixFor.count(cat) ? prefixFor[cat] : "GEN";
        int disc = discountFor(level);
        string code = "SF-" + prefix + "-" + levelLetter(level) + to_string(disc)
                      + "-" + serialText(coupons.size() + 1);

        coupons.emplace_back(code, store, cat, disc);
        h->setRewardedLevel(level);
        cout << "Congrats! You earned a " << (level == 1 ? "Bronze" : level == 2 ? "Silver" : "Gold")
             << " badge. Coupon: " << coupons.back() << endl;
    }

    // Function overloading: search by name
    void searchHabit(const string& name) const {
        bool found = false;
        for (Habit* h : habits) {
            if (h->getName().find(name) != string::npos) {
                h->display();
                found = true;
            }
        }
        if (!found) cout << "No habit found with that name." << endl;
    }

    // Function overloading: search by minimum streak
    void searchHabit(int minStreak) const {
        bool found = false;
        for (Habit* h : habits) {
            if (h->getStreak() >= minStreak) {
                h->display();
                found = true;
            }
        }
        if (!found) cout << "No habit with streak " << minStreak << " or more." << endl;
    }

    void deleteHabit(int index) {
        Habit* h = getHabit(index);
        cout << "Deleted: " << h->getName() << endl;
        delete h;
        habits.erase(habits.begin() + (index - 1));
    }

    void showHabits() const {
        if (habits.empty()) { cout << "No habits yet." << endl; return; }
        for (size_t i = 0; i < habits.size(); i++) {
            cout << (i + 1) << ". ";
            habits[i]->display();
        }
    }

    // map<string,int>: how many habits are in each category
    void showCategoryCounts() const {
        if (habits.empty()) { cout << "No habits yet." << endl; return; }
        map<string, int> counts;
        for (Habit* h : habits) counts[h->getCategory()]++;
        for (const auto& pair : counts)
            cout << pair.first << ": " << pair.second << " habit(s)" << endl;
    }

    void showRankReport() const {
        showWeeklyReport(*this);
    }

    void showCoupons() const {
        if (coupons.empty()) { cout << "No coupons yet. Earn a badge to get one." << endl; return; }
        for (const Coupon& c : coupons) c.display();
        cout << "Total coupons issued: " << Coupon::getTotalCoupons() << endl;
    }

    // Starts a new day and returns the numbers of habits missed yesterday
    vector<int> nextDay() {
        today++;
        cout << "Day " << today << " started." << endl;
        return missedHabitNumbers();
    }

    void saveToFile() const {
        ofstream out(filename);
        if (!out) throw runtime_error("Could not open " + filename + " for saving.");

        out << "USER|" << user.getName() << "|" << user.getFreezesLeft()
            << "|" << user.getRewardCategory() << "|" << today << "\n";

        for (Habit* h : habits) {
            string type = "DAILY";
            string extra;
            if (dynamic_cast<SmartHabit*>(h)) {
                type = "SMART";
                extra = "|" + dynamic_cast<SmartHabit*>(h)->getMessage();
            } else if (dynamic_cast<WeeklyHabit*>(h)) {
                type = "WEEKLY";
            }
            out << type << "|" << h->getName() << "|" << h->getCategory() << "|"
                << h->getStreak() << "|" << h->getBestStreak() << "|"
                << h->getRewardedLevel() << "|" << h->getLastDay() << extra << "\n";
        }

        for (const Coupon& c : coupons) {
            out << "COUPON|" << c.getCode() << "|" << c.getStore() << "|"
                << c.getCategory() << "|" << c.getDiscount() << "\n";
        }
        out.close();
        cout << "Data saved to " << filename << endl;
    }

    void loadFromFile() {
        ifstream in(filename);
        if (!in) return;                 // no file yet: start empty

        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            vector<string> p = splitLine(line);
            try {
                if (p[0] == "USER" && p.size() >= 5) {
                    user = User(p[1], stoi(p[2]), p[3]);
                    today = stoi(p[4]);
                } else if ((p[0] == "DAILY" || p[0] == "WEEKLY" || p[0] == "SMART") && p.size() >= 7) {
                    int streak = stoi(p[3]);
                    int best = stoi(p[4]);
                    int level = stoi(p[5]);
                    int last = stoi(p[6]);
                    Habit* h;
                    if (p[0] == "DAILY") h = new DailyHabit(p[1], p[2]);
                    else if (p[0] == "WEEKLY") h = new WeeklyHabit(p[1], p[2]);
                    else h = new SmartHabit(p[1], p[2], p.size() > 7 ? p[7] : "");
                    h->setStreak(streak);
                    h->setBestStreak(best);
                    h->setRewardedLevel(level);
                    h->setLastDay(last);
                    habits.push_back(h);
                } else if (p[0] == "COUPON" && p.size() >= 5) {
                    coupons.emplace_back(p[1], p[2], p[3], stoi(p[4]));
                }
            } catch (const exception& e) {
                cout << "Skipping bad line in file: " << e.what() << endl;
            }
        }
    }

    // Friend: can read the private habit list directly
    friend void showWeeklyReport(const HabitTracker& t);
};

// Weekly Rank Report (friend function)
void showWeeklyReport(const HabitTracker& t) {
    if (t.habits.empty()) { cout << "No habits to rank." << endl; return; }

    vector<Habit*> ranked = t.habits;
    sort(ranked.begin(), ranked.end(),
         [](Habit* a, Habit* b) { return *b < *a; });   // uses overloaded operator<

    string labels[] = {"1st", "2nd", "3rd"};
    cout << "=== WEEKLY RANK REPORT (Day " << t.today << ") ===" << endl;

    int topPoints = 0, topStreak = 0;
    for (size_t i = 0; i < ranked.size(); i++) {
        topPoints = getMax(topPoints, ranked[i]->calculatePoints());   // template
        topStreak = getMax(topStreak, ranked[i]->getStreak());         // template
        string label = (i < 3) ? labels[i] : to_string(i + 1) + "th";
        cout << label << ": " << *ranked[i] << " | Badge: " << ranked[i]->getBadge() << endl;
    }
    cout << "Highest points: " << topPoints << endl;
    cout << "Highest streak: " << topStreak << endl;
    if (ranked.size() >= 2)
        cout << "Top two combined points: " << (*ranked[0] + *ranked[1]) << endl;
}

#endif
