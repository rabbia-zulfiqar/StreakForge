#ifndef MODELS_HABIT_H
#define MODELS_HABIT_H

#include <iostream>
#include <string>
#include "Badge.h"

// Abstract base class (abstraction + encapsulation).
// Each child decides its own points formula (polymorphism).
class Habit {
protected:
    std::string name;
    std::string category;
    int streak;          // current streak in days
    int bestStreak;      // best streak ever
    int rewardedLevel;   // highest badge level that already gave a coupon
    int lastDay;         // day of the last time it was done (-1 = never)

public:
    inline static int totalHabits = 0;   // static member: habits that exist

    Habit(const std::string& n, const std::string& c)
        : name(n), category(c), streak(0), bestStreak(0), rewardedLevel(0), lastDay(-1) {
        totalHabits++;
    }

    virtual ~Habit() { totalHabits--; }             // virtual destructor

    virtual int calculatePoints() const = 0;        // pure virtual
    virtual std::string typeName() const = 0;       // overridden by each child

    void markDone(int today) {
        streak++;
        if (streak > bestStreak) bestStreak = streak;
        lastDay = today;
    }

    void resetStreak() { streak = 0; }

    std::string getName() const { return name; }
    std::string getCategory() const { return category; }
    int getStreak() const { return streak; }
    int getBestStreak() const { return bestStreak; }
    int getRewardedLevel() const { return rewardedLevel; }
    int getLastDay() const { return lastDay; }
    std::string getBadge() const { return badgeName(badgeLevel(calculatePoints())); }

    void setRewardedLevel(int level) { rewardedLevel = level; }
    void setLastDay(int d) { lastDay = d; }
    void setStreak(int s) { streak = s; if (s > bestStreak) bestStreak = s; }
    void setBestStreak(int b) { bestStreak = b; }

    // Operator overloading
    bool operator<(const Habit& other) const {
        return calculatePoints() < other.calculatePoints();
    }
    int operator+(const Habit& other) const {
        return calculatePoints() + other.calculatePoints();
    }
    friend std::ostream& operator<<(std::ostream& os, const Habit& h) {
        os << h.name << " (" << h.category << ") " << h.calculatePoints() << " points";
        return os;
    }
};

// Helper class: second parent of SmartHabit (multiple inheritance)
class Reminder {
protected:
    std::string message;   // reminder that is live now
    std::string pending;   // reminder that goes live tomorrow

public:
    Reminder(const std::string& m = "") : message(m) {}
    void setMessage(const std::string& m) { this->message = m; }
    std::string getMessage() const { return message; }
    void setPending(const std::string& m) { pending = m; }
    std::string getPending() const { return pending; }
    void applyPending() {
        if (!pending.empty()) { message = pending; pending.clear(); }
    }
};

// Single inheritance: 10 points per streak day
class DailyHabit : public Habit {
public:
    DailyHabit(const std::string& n, const std::string& c) : Habit(n, c) {}
    int calculatePoints() const override { return streak * 10; }
    std::string typeName() const override { return "Daily"; }
};

// Single inheritance: 50 points per streak day
class WeeklyHabit : public Habit {
public:
    WeeklyHabit(const std::string& n, const std::string& c) : Habit(n, c) {}
    int calculatePoints() const override { return streak * 50; }
    std::string typeName() const override { return "Weekly"; }
};

// Multiple inheritance: Habit + Reminder, bonus +20 at 7+ day streak
class SmartHabit : public Habit, public Reminder {
public:
    SmartHabit(const std::string& n, const std::string& c, const std::string& msg)
        : Habit(n, c), Reminder(msg) {}
    int calculatePoints() const override {
        int bonus = (streak >= 7) ? 20 : 0;
        return streak * 10 + bonus;
    }
    std::string typeName() const override { return "Smart"; }
};

#endif
