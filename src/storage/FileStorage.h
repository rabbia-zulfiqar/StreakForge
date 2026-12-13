#ifndef STORAGE_FILE_STORAGE_H
#define STORAGE_FILE_STORAGE_H

#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>
#include "../common/Utils.h"
#include "../models/Coupon.h"
#include "../models/Habit.h"
#include "../models/User.h"
#include "../services/HabitTracker.h"

// Persistence layer: saves and loads |-delimited records in streakforge_data.txt
class FileStorage {
public:
    static void save(const HabitTracker& t, const std::string& file) {
        std::ofstream out(file);
        if (!out) throw std::runtime_error("Could not open " + file + " for saving.");

        out << "USER|" << t.user().getName() << "|" << t.user().getFreezesLeft()
            << "|" << t.user().getRewardCategory() << "|" << t.today()
            << "|" << t.user().getLastFreezeDay() << "\n";

        for (Habit* h : t.habits()) {
            if (SmartHabit* s = dynamic_cast<SmartHabit*>(h)) {
                out << "SMART|" << h->getName() << "|" << h->getCategory() << "|" << h->getStreak()
                    << "|" << h->getBestStreak() << "|" << h->getRewardedLevel() << "|"
                    << h->getLastDay() << "|" << s->getMessage() << "|" << s->getPending() << "\n";
            } else {
                std::string tag = dynamic_cast<WeeklyHabit*>(h) ? "WEEKLY" : "DAILY";
                out << tag << "|" << h->getName() << "|" << h->getCategory() << "|" << h->getStreak()
                    << "|" << h->getBestStreak() << "|" << h->getRewardedLevel() << "|"
                    << h->getLastDay() << "\n";
            }
        }
        for (Coupon* c : t.coupons()) {
            out << "COUPON|" << c->getCode() << "|" << c->getStore() << "|"
                << c->getCategory() << "|" << c->getDiscount() << "\n";
        }
    }

    // Returns warnings for bad lines. The app keeps running.
    static std::vector<std::string> load(HabitTracker& t, const std::string& file) {
        std::vector<std::string> warnings;
        std::ifstream in(file);
        if (!in) return warnings;                       // no file yet: brand-new user

        std::string line;
        while (std::getline(in, line)) {
            if (line.empty()) continue;
            std::vector<std::string> p = splitLine(line);
            try {
                if (p[0] == "USER" && p.size() >= 5) {
                    int lastFreeze = (p.size() >= 6) ? std::stoi(p[5]) : -100;
                    t.setUser(User(p[1], std::stoi(p[2]), p[3], lastFreeze));
                    t.setToday(std::stoi(p[4]));
                } else if ((p[0] == "DAILY" || p[0] == "WEEKLY") && p.size() >= 7) {
                    int streak = std::stoi(p[3]), best = std::stoi(p[4]);
                    int level = std::stoi(p[5]), last = std::stoi(p[6]);
                    Habit* h = (p[0] == "DAILY") ? static_cast<Habit*>(new DailyHabit(p[1], p[2]))
                                                 : static_cast<Habit*>(new WeeklyHabit(p[1], p[2]));
                    h->setStreak(streak);
                    h->setBestStreak(best);
                    h->setRewardedLevel(level);
                    h->setLastDay(last);
                    t.restoreHabit(h);
                } else if (p[0] == "SMART" && p.size() >= 7) {
                    int streak = std::stoi(p[3]), best = std::stoi(p[4]);
                    int level = std::stoi(p[5]), last = std::stoi(p[6]);
                    std::string msg = p.size() > 7 ? p[7] : "";
                    std::string pending = p.size() > 8 ? p[8] : "";
                    SmartHabit* s = new SmartHabit(p[1], p[2], msg);
                    s->setStreak(streak);
                    s->setBestStreak(best);
                    s->setRewardedLevel(level);
                    s->setLastDay(last);
                    s->setPending(pending);
                    t.restoreHabit(s);
                } else if (p[0] == "COUPON" && p.size() >= 5) {
                    t.restoreCoupon(new Coupon(p[1], p[2], p[3], std::stoi(p[4])));
                }
            } catch (const std::exception& e) {
                warnings.push_back("Skipped a bad line in the data file (" + std::string(e.what()) + ").");
            }
        }
        return warnings;
    }
};

#endif
