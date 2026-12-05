#ifndef COUPON_H
#define COUPON_H

#include <string>
#include <iostream>
using namespace std;

class Coupon {
private:
    string code;
    string store;
    string category;
    int discountPercent;
    inline static int totalCoupons = 0;   // static member: coupons issued

public:
    Coupon(const string& c, const string& s, const string& cat, int d)
        : code(c), store(s), category(cat), discountPercent(d) {
        totalCoupons++;
    }

    string getCode() const { return code; }
    string getStore() const { return store; }
    string getCategory() const { return category; }
    int getDiscount() const { return discountPercent; }

    void display() const {
        cout << code << " | " << store << " | " << category
             << " | " << discountPercent << "% off" << endl;
    }

    static int getTotalCoupons() { return totalCoupons; }

    friend ostream& operator<<(ostream& os, const Coupon& c) {
        os << c.code << " (" << c.discountPercent << "% off at " << c.store << ")";
        return os;
    }
};

#endif
