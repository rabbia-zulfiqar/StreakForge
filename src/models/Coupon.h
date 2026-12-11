#ifndef MODELS_COUPON_H
#define MODELS_COUPON_H

#include <iostream>
#include <string>

// A reward coupon (simulated discount for the project demo)
class Coupon {
private:
    std::string code;
    std::string store;
    std::string category;
    int discountPercent;
    inline static int totalCoupons = 0;   // static member: coupons alive

public:
    Coupon(const std::string& c, const std::string& s, const std::string& cat, int d)
        : code(c), store(s), category(cat), discountPercent(d) {
        totalCoupons++;
    }
    ~Coupon() { totalCoupons--; }

    std::string getCode() const { return code; }
    std::string getStore() const { return store; }
    std::string getCategory() const { return category; }
    int getDiscount() const { return discountPercent; }

    static int getTotalCoupons() { return totalCoupons; }

    friend std::ostream& operator<<(std::ostream& os, const Coupon& c) {
        os << c.code << " (" << c.discountPercent << "% off at " << c.store << ")";
        return os;
    }
};

#endif
