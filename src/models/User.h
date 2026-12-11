#ifndef MODELS_USER_H
#define MODELS_USER_H

#include <string>

// The person using the app
class User {
private:
    std::string name;
    int freezesLeft;
    std::string rewardCategory;   // favorite shop category for coupons
    int lastFreezeDay;            // day of the last freeze (-100 = never)

public:
    User() : name("Guest"), freezesLeft(2), rewardCategory("Beauty and Makeup"),
             lastFreezeDay(-100) {}
    User(const std::string& n, int f, const std::string& r, int lastFreeze = -100)
        : name(n), freezesLeft(f), rewardCategory(r), lastFreezeDay(lastFreeze) {}

    bool useFreeze() {
        if (freezesLeft <= 0) return false;
        freezesLeft--;
        return true;
    }

    std::string getName() const { return name; }
    int getFreezesLeft() const { return freezesLeft; }
    std::string getRewardCategory() const { return rewardCategory; }
    int getLastFreezeDay() const { return lastFreezeDay; }

    void setName(const std::string& n) { this->name = n; }
    void setRewardCategory(const std::string& r) { rewardCategory = r; }
    void setLastFreezeDay(int d) { lastFreezeDay = d; }
};

#endif
