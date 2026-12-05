#ifndef USER_H
#define USER_H

#include <string>
using namespace std;

class User {
private:
    string name;
    int freezesLeft;
    string rewardCategory;

public:
    User() : name("Guest"), freezesLeft(2), rewardCategory("Beauty and Makeup") {}
    User(const string& n, int f, const string& r)
        : name(n), freezesLeft(f), rewardCategory(r) {}

    bool useFreeze() {
        if (freezesLeft <= 0) return false;
        freezesLeft--;
        return true;
    }

    string getName() const { return name; }
    int getFreezesLeft() const { return freezesLeft; }
    string getRewardCategory() const { return rewardCategory; }

    void setName(const string& name) { this->name = name; }   // this pointer
    void setRewardCategory(const string& r) { rewardCategory = r; }
};

#endif
