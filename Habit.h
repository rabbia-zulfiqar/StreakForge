#ifndef HABIT_H
#define HABIT_H

#include <string>
#include <iostream>
using namespace std;

// Abstract base class for every habit type
class Habit {
protected:
    string name;
    string category;
    int streak;          // current streak in days
    int bestStreak;      // best streak ever
    int rewardedLevel;   // 0 = none, 1 = Bronze, 2 = Silver, 3 = Gold (coupon already given)
    int lastDay;         // day number when the habit was last marked done (-1 = never)

public:
    inline static int totalHabits = 0;   // static member: how many habits exist

    Habit(const string& n, const string& c)
        : name(n), category(c), streak(0), bestStreak(0), rewardedLevel(0), lastDay(-1) {
        totalHabits++;
    }

    virtual ~Habit() { totalHabits--; }

    // Pure virtual = abstract. Each child class gives its own formula.
    virtual int calculatePoints() const = 0;

    virtual void display() const {
        cout << name << " (" << category << ") | streak: " << streak
             << " | points: " << calculatePoints() << " | badge: " << getBadge() << endl;
    }

    void markDone(int today) {
        streak++;
        if (streak > bestStreak) bestStreak = streak;
        lastDay = today;
    }

    void resetStreak() { streak = 0; }

    string getName() const { return name; }
    string getCategory() const { return category; }
    int getStreak() const { return streak; }
    int getBestStreak() const { return bestStreak; }
    int getRewardedLevel() const { return rewardedLevel; }
    int getLastDay() const { return lastDay; }

    void setRewardedLevel(int level) { rewardedLevel = level; }
    void setLastDay(int d) { lastDay = d; }
    void setStreak(int s) { streak = s; if (s > bestStreak) bestStreak = s; }
    void setBestStreak(int b) { bestStreak = b; }

    string getBadge() const {
        int p = calculatePoints();
        if (p >= 300) return "Gold";
        if (p >= 150) return "Silver";
        if (p >= 50)  return "Bronze";
        return "None";
    }

    // Operator overloading
    bool operator<(const Habit& other) const {
        return calculatePoints() < other.calculatePoints();
    }
    int operator+(const Habit& other) const {
        return calculatePoints() + other.calculatePoints();
    }
    friend ostream& operator<<(ostream& os, const Habit& h) {
        os << h.name << " (" << h.category << ") " << h.calculatePoints() << " points";
        return os;
    }
};

#endif
