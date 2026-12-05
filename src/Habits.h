#ifndef HABITS_H
#define HABITS_H

#include "Habit.h"

// Helper class: second parent of SmartHabit (multiple inheritance)
class Reminder {
protected:
    string message;
public:
    Reminder(const string& m = "") : message(m) {}
    void setMessage(const string& m) { message = m; }
    string getMessage() const { return message; }
    void showReminder() const { cout << "   Reminder: " << message << endl; }
};

// Single inheritance: 10 points per streak day
class DailyHabit : public Habit {
public:
    DailyHabit(const string& n, const string& c) : Habit(n, c) {}
    int calculatePoints() const override { return streak * 10; }
    void display() const override { cout << "[Daily] "; Habit::display(); }
};

// Single inheritance: 50 points per streak day
class WeeklyHabit : public Habit {
public:
    WeeklyHabit(const string& n, const string& c) : Habit(n, c) {}
    int calculatePoints() const override { return streak * 50; }
    void display() const override { cout << "[Weekly] "; Habit::display(); }
};

// Multiple inheritance: Habit + Reminder, with a bonus at 7+ streak
class SmartHabit : public Habit, public Reminder {
public:
    SmartHabit(const string& n, const string& c, const string& msg)
        : Habit(n, c), Reminder(msg) {}
    int calculatePoints() const override {
        int bonus = (streak >= 7) ? 20 : 0;
        return streak * 10 + bonus;
    }
    void display() const override {
        cout << "[Smart] ";
        Habit::display();
        showReminder();
    }
};

#endif
