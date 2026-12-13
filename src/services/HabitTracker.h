#ifndef SERVICES_HABIT_TRACKER_H
#define SERVICES_HABIT_TRACKER_H

#include <algorithm>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
#include "../common/Utils.h"
#include "../models/Badge.h"
#include "../models/Coupon.h"
#include "../models/Habit.h"
#include "../models/User.h"
#include "RewardService.h"

enum class HabitType { Daily, Weekly, Smart };

// One reminder line shown on the home screen
struct ReminderItem {
    std::string habit;
    std::string category;
    std::string message;
};

// Controller layer: the central coordinator. It owns the habits, coupons and user,
// and it does not print to the screen (ConsoleUI does that).
class HabitTracker {
private:
    std::vector<Habit*> habits_;     // Habit* list: polymorphism + dynamic memory
    std::vector<Coupon*> coupons_;   // earned coupons
    User user_;
    int today_;
    std::vector<std::string> history_;

    void log(const std::string& text) {
        history_.push_back("Day " + std::to_string(today_) + ": " + text);
    }

    Habit& habitAt(int index) const {
        if (index < 1 || index > (int)habits_.size())
            throw std::out_of_range("Pick a number from the habit list.");
        return *habits_[index - 1];
    }

    static void requireName(const std::string& name) {
        if (name.empty()) throw std::invalid_argument("Habit name can't be empty, bestie.");
    }

public:
    HabitTracker() : today_(1) {}      // a new user starts on Day 1

    ~HabitTracker() {                  // destructor frees dynamic memory
        for (Habit* h : habits_) delete h;
        for (Coupon* c : coupons_) delete c;
        habits_.clear();
        coupons_.clear();
    }

    HabitTracker(const HabitTracker&) = delete;
    HabitTracker& operator=(const HabitTracker&) = delete;

    // ---------- read-only views ----------
    const std::vector<Habit*>& habits() const { return habits_; }
    const std::vector<Coupon*>& coupons() const { return coupons_; }
    const std::vector<std::string>& history() const { return history_; }
    const User& user() const { return user_; }
    User& user() { return user_; }
    int today() const { return today_; }
    int freezesLeft() const { return user_.getFreezesLeft(); }
    bool freezeAllowed() const { return today_ - user_.getLastFreezeDay() >= 7; }
    int nextFreezeDay() const { return user_.getLastFreezeDay() + 7; }

    // ---------- restore (used by FileStorage) ----------
    void setUser(const User& u) { user_ = u; }
    void setToday(int d) { today_ = d; }
    void restoreHabit(Habit* h) { habits_.push_back(h); }
    void restoreCoupon(Coupon* c) { coupons_.push_back(c); }

    // ---------- habit operations (overloaded addHabit) ----------
    std::string addHabit(const std::string& name, const std::string& category, HabitType type) {
        requireName(name);
        if (type == HabitType::Smart)
            throw std::invalid_argument("Smart habits need a reminder text. Use option 3.");
        Habit* h = (type == HabitType::Daily)
                 ? static_cast<Habit*>(new DailyHabit(name, category))
                 : static_cast<Habit*>(new WeeklyHabit(name, category));
        habits_.push_back(h);
        log("Added " + h->typeName() + " habit: " + name);
        int perDay = (type == HabitType::Daily) ? 10 : 50;
        return name + " is live! Mark it done today to earn your first "
             + std::to_string(perDay) + " points.";
    }

    std::string addHabit(const std::string& name, const std::string& category,
                         HabitType type, const std::string& reminder) {
        requireName(name);
        if (type != HabitType::Smart)
            throw std::invalid_argument("Only Smart habits take a reminder.");
        habits_.push_back(new SmartHabit(name, category, reminder));   // reminder may be empty
        log("Added Smart habit: " + name);
        if (reminder.empty())
            return name + " is live! Add its reminder from box 12 (Reminder). Hit 7 days for a +20 bonus.";
        return name + " is live with a reminder! Hit 7 days for a +20 bonus.";
    }

    std::string markHabitDone(int index) {
        Habit& h = habitAt(index);
        if (h.getLastDay() == today_)
            throw std::runtime_error(h.getName() + " is already done today. Come back tomorrow!");

        std::string msg;
        if (h.getLastDay() >= 0 && today_ - h.getLastDay() > 1) {
            h.resetStreak();
            msg = "Old streak ended, fresh start. ";
        }
        int before = h.calculatePoints();
        h.markDone(today_);
        int gained = h.calculatePoints() - before;
        msg += "+" + std::to_string(gained) + " points! " + h.getName()
             + " streak is now " + std::to_string(h.getStreak()) + ".";
        log(h.getName() + " done (+" + std::to_string(gained) + " points)");

        std::string code = issueCoupon(h);
        if (!code.empty()) msg += "\nBadge unlocked! Your coupon code: " + code;
        return msg;
    }

    // Coupon is created only when a NEW badge level is reached
    std::string issueCoupon(Habit& h) {
        std::string code = RewardService::issueCoupon(h, user_, coupons_);
        if (!code.empty()) log("Coupon earned: " + code);
        return code;
    }

    // Freeze: protects exactly one missed day, max one freeze per 7 days
    std::string checkStreakFreeze(int index) {
        Habit& h = habitAt(index);
        int gap = today_ - h.getLastDay();
        if (h.getLastDay() < 0 || gap < 2)
            throw std::runtime_error("No missed day for " + h.getName() + ". Nothing to protect.");
        if (gap > 2)
            throw std::runtime_error("A freeze protects only one missed day.");
        if (!freezeAllowed())
            throw std::runtime_error("Only 1 freeze per 7 days. Next one on day "
                                     + std::to_string(nextFreezeDay()) + ".");
        if (!user_.useFreeze())
            throw std::runtime_error("No freezes left. Streak not protected.");

        user_.setLastFreezeDay(today_);
        h.setLastDay(today_ - 1);
        log("Freeze used for " + h.getName());
        return "Freeze used! " + h.getName() + " streak is safe. Freezes left: "
             + std::to_string(user_.getFreezesLeft()) + ".";
    }

    std::string breakStreak(int index) {
        Habit& h = habitAt(index);
        h.resetStreak();
        h.setLastDay(today_ - 1);          // resolved: not asked again
        log("Streak broken: " + h.getName());
        return h.getName() + " streak dropped to 0. Bounce back tomorrow.";
    }

    std::string deleteHabit(int index) {
        Habit& h = habitAt(index);
        std::string name = h.getName();
        delete &h;
        habits_.erase(habits_.begin() + (index - 1));
        log("Deleted habit: " + name);
        return name + " is gone from your list.";
    }

    // Reminder for tomorrow: only Smart habits have a reminder
    std::string setReminderForTomorrow(int index, const std::string& text) {
        Habit& h = habitAt(index);
        SmartHabit* s = dynamic_cast<SmartHabit*>(&h);
        if (!s) throw std::invalid_argument(h.getName() + " is a " + h.typeName()
                    + " habit. Only Smart habits take reminders. Add it with option 3 to get one.");
        if (text.empty()) throw std::invalid_argument("Reminder text can't be empty.");
        s->setPending(text);
        log("Reminder set for tomorrow: " + h.getName());
        return "Reminder for " + h.getName() + " goes live tomorrow. Future you says thanks!";
    }

    // ---------- day logic ----------
    std::vector<int> missedHabits() const {
        std::vector<int> missed;
        for (size_t i = 0; i < habits_.size(); i++) {
            int last = habits_[i]->getLastDay();
            if (last >= 0 && last < today_ - 1) missed.push_back((int)i + 1);
        }
        return missed;
    }

    std::vector<int> nextDay() {
        today_++;
        log("Next day started");
        for (Habit* h : habits_)
            if (SmartHabit* s = dynamic_cast<SmartHabit*>(h)) s->applyPending();
        return missedHabits();
    }

    // ---------- home screen and coupon helpers ----------
    std::vector<ReminderItem> todaysReminders() const {
        std::vector<ReminderItem> items;
        for (Habit* h : habits_) {
            const SmartHabit* s = dynamic_cast<const SmartHabit*>(h);
            if (s && h->getLastDay() != today_ && !s->getMessage().empty())
                items.push_back({h->getName(), h->getCategory(), s->getMessage()});
        }
        return items;
    }

    std::vector<std::string> couponHints() const {
        std::vector<std::string> hints;
        for (Habit* h : habits_)
            hints.push_back(h->getName() + ": " + RewardService::nextRewardHint(*h));
        return hints;
    }

    // ---------- search and counts ----------
    std::vector<int> searchByName(const std::string& text) const {
        std::vector<int> found;
        for (size_t i = 0; i < habits_.size(); i++)
            if (habits_[i]->getName().find(text) != std::string::npos) found.push_back((int)i + 1);
        return found;
    }

    std::vector<int> searchByStreak(int minStreak) const {
        std::vector<int> found;
        for (size_t i = 0; i < habits_.size(); i++)
            if (habits_[i]->getStreak() >= minStreak) found.push_back((int)i + 1);
        return found;
    }

    std::map<std::string, int> categoryCounts() const {     // STL map grouping
        std::map<std::string, int> counts;
        for (Habit* h : habits_) counts[h->getCategory()]++;
        return counts;
    }

    // Friend function: reads the private habit list directly
    friend void showWeeklyRankReport(const HabitTracker& tracker);
};

// Weekly Rank Report (friend function). Prints the ranked list.
inline void showWeeklyRankReport(const HabitTracker& tracker) {
    if (tracker.habits_.empty()) {
        std::cout << "No habits to rank yet. Add one and start climbing.\n";
        return;
    }
    std::vector<Habit*> ranked = tracker.habits_;
    std::sort(ranked.begin(), ranked.end(),
              [](Habit* a, Habit* b) { return *b < *a; });   // operator< overloading

    std::cout << "Weekly Rank Report (Day " << tracker.today_ << ")\n";
    int topPoints = 0, topStreak = 0;
    for (size_t i = 0; i < ranked.size(); i++) {
        topPoints = getMax(topPoints, ranked[i]->calculatePoints());   // template
        topStreak = getMax(topStreak, ranked[i]->getStreak());
        std::cout << "  #" << (i + 1) << "  " << *ranked[i]
                  << "  [" << ranked[i]->getBadge() << "]\n";
    }
    std::cout << "  Highest points: " << topPoints << "\n";
    std::cout << "  Highest streak: " << topStreak << "\n";
    if (ranked.size() >= 2)
        std::cout << "  Top two combined: " << (*ranked[0] + *ranked[1]) << " points\n";
}

#endif
