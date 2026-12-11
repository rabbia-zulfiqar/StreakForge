#ifndef SERVICES_REWARD_SERVICE_H
#define SERVICES_REWARD_SERVICE_H

#include <algorithm>
#include <string>
#include <vector>
#include "../models/Badge.h"
#include "../models/Coupon.h"
#include "../models/Habit.h"
#include "../models/User.h"

// Decides when a coupon is earned, creates it, and explains how close the next one is.
class RewardService {
public:
    static std::string storeFor(const std::string& category) {
        if (category == "Food and Cafes") return "Foodpanda";
        return "Daraz";
    }

    static std::string prefixFor(const std::string& category) {
        if (category == "Beauty and Makeup")    return "BEAUTY";
        if (category == "Sports and Fitness")   return "SPORTS";
        if (category == "Books and Stationery") return "BOOKS";
        if (category == "Tech Gadgets")         return "TECH";
        if (category == "Food and Cafes")       return "FOOD";
        return "GEN";
    }

    // Returns the new coupon code, or "" if no new badge was reached
    static std::string issueCoupon(Habit& h, const User& user, std::vector<Coupon*>& coupons) {
        int level = badgeLevel(h.calculatePoints());
        if (level == 0 || level <= h.getRewardedLevel()) return "";

        std::string cat = user.getRewardCategory();
        std::string serial = std::to_string(coupons.size() + 1);
        while (serial.size() < 3) serial = "0" + serial;

        std::string code = "SF-" + prefixFor(cat) + "-" + badgeLetter(level)
                         + std::to_string(discountFor(level)) + "-" + serial;

        coupons.push_back(new Coupon(code, storeFor(cat), cat, discountFor(level)));
        h.setRewardedLevel(level);
        return code;
    }

    // "You're 100 points away from Silver (50% off)"
    static std::string nextRewardHint(const Habit& h) {
        int points = h.calculatePoints();
        int level = std::max(badgeLevel(points), h.getRewardedLevel()) + 1;
        if (level > 3) return "All coupons unlocked for this habit.";
        int needed = pointsNeededFor(level) - points;
        return std::to_string(needed) + " points away from " + badgeName(level)
             + " (" + std::to_string(discountFor(level)) + "% off)";
    }
};

#endif
