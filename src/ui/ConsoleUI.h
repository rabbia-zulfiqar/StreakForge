#ifndef UI_CONSOLE_UI_H
#define UI_CONSOLE_UI_H

#include <cstdlib>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#endif
#include "../services/HabitTracker.h"
#include "../storage/FileStorage.h"
#include "Motivation.h"

// Presentation layer. Draws the screen, reads input and shows notifications.
// It calls HabitTracker for every decision and never does habit math itself.
class ConsoleUI {
public:
    struct Notice { std::string kind; std::string text; };   // kind: ok, warn, err
    struct Outcome { Notice notice; std::string detail; };

    static void run() {
        setup();
        HabitTracker tracker;
        const std::string file = "data/streakforge_data.txt";

        std::vector<std::string> warnings = FileStorage::load(tracker, file);
        clearScreen();
        for (const std::string& w : warnings) warning(w);

        Notice notice{"ok", ""};
        if (tracker.user().getName() == "Guest") {
            onboarding(tracker);
            notice = Notice{"ok", "Welcome, " + tracker.user().getName() + "! Let's forge your streak today."};
        } else {
            notice = Notice{"ok", "Welcome back, " + tracker.user().getName() + ". Let's forge your streak today."};
        }

        while (true) {
            clearScreen();
            printHeader(tracker);
            printReminders(tracker);
            if (!notice.text.empty()) printNotice(notice);
            notice = Notice{};
            printMenu();

            int choice = readInt("Pick a number (1-14): ");
            if (choice == 14) break;

            Outcome o;
            try {
                o = handle(tracker, choice);
            } catch (const std::exception& e) {
                o.notice = Notice{"err", e.what()};
            }
            if (!o.detail.empty()) {
                std::cout << o.detail;
                pause("Press Enter to go back...");
            } else {
                notice = o.notice;
            }
        }

        clearScreen();
        printRecap(tracker);
        try {
            FileStorage::save(tracker, file);
            std::cout << "\n  " << BOLD << BGREEN << "Saved. See you tomorrow, bestie!" << RESET << "\n";
        } catch (const std::exception& e) {
            std::cout << "\n  " << BOLD << RED << "Save failed: " << e.what() << RESET << "\n";
        }
        pause("Press Enter to close StreakForge...");
    }

private:
    // ----- ANSI color and style codes -----
    static constexpr const char* RESET   = "\033[0m";
    static constexpr const char* BOLD    = "\033[1m";
    static constexpr const char* DIM     = "\033[2m";
    static constexpr const char* ITALIC  = "\033[3m";
    static constexpr const char* RED     = "\033[31m";
    static constexpr const char* GREEN   = "\033[32m";
    static constexpr const char* YELLOW  = "\033[33m";
    static constexpr const char* CYAN    = "\033[36m";
    static constexpr const char* WHITE   = "\033[97m";
    static constexpr const char* GRAY    = "\033[90m";
    static constexpr const char* BGREEN  = "\033[92m";   // bright green
    static constexpr const char* BYELLOW = "\033[93m";   // bright yellow
    static constexpr const char* BBLUE   = "\033[94m";   // bright blue
    static constexpr const char* BMAGENTA= "\033[95m";   // bright magenta
    static constexpr const char* BCYAN   = "\033[96m";   // bright cyan

    // ----- UTF-8 box characters (written as bytes so they work in any compiler) -----
    static constexpr const char* TL = "\xe2\x95\xad";    // rounded top-left
    static constexpr const char* TR = "\xe2\x95\xae";    // rounded top-right
    static constexpr const char* BL = "\xe2\x95\xb0";    // rounded bottom-left
    static constexpr const char* BR = "\xe2\x95\xaf";    // rounded bottom-right
    static constexpr const char* HZ = "\xe2\x94\x80";    // horizontal line
    static constexpr const char* VT = "\xe2\x94\x82";    // vertical line

    static constexpr size_t BOX_INNER = 48;

    static std::string repeat(const std::string& s, size_t n) {
        std::string out;
        for (size_t i = 0; i < n; i++) out += s;
        return out;
    }

    static std::string padRight(const std::string& s, size_t n) {
        return s.size() >= n ? s : s + std::string(n - s.size(), ' ');
    }

    static void setup() {
#ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);                       // UTF-8 output (box characters)
        HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode = 0;
        if (GetConsoleMode(h, &mode)) SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        system("mode con: cols=100 lines=45");
        system("title StreakForge");
#endif
    }

    static void clearScreen() {
#ifdef _WIN32
        system("cls");
#else
        system("clear");
#endif
    }

    static void heading(const std::string& text) {
        std::cout << "\n  " << BOLD << BMAGENTA << text << RESET << "\n";
    }

    static void info(const std::string& text) { std::cout << "  " << text << "\n"; }
    static void warning(const std::string& text) { std::cout << "  " << BOLD << BYELLOW << text << RESET << "\n"; }

    // Splits text into lines of at most `width` characters
    static std::vector<std::string> wrap(const std::string& text, size_t width) {
        std::vector<std::string> lines;
        std::istringstream paragraphs(text);
        std::string para;
        while (std::getline(paragraphs, para)) {
            std::istringstream words(para);
            std::string word, cur;
            while (words >> word) {
                if (!cur.empty() && cur.size() + 1 + word.size() > width) {
                    lines.push_back(cur);
                    cur.clear();
                }
                cur += cur.empty() ? word : " " + word;
            }
            if (!cur.empty()) lines.push_back(cur);
        }
        return lines;
    }

    // Prints one line; coupon codes (SF-...) are shown in bold gold
    static void printHighlighted(const std::string& line) {
        size_t pos = 0;
        while (pos <= line.size()) {
            size_t sp = line.find(' ', pos);
            if (sp == std::string::npos) sp = line.size();
            std::string tok = line.substr(pos, sp - pos);
            if (tok.rfind("SF-", 0) == 0) std::cout << BOLD << BYELLOW << tok << RESET << BOLD << WHITE;
            else std::cout << tok;
            if (sp < line.size()) std::cout << ' ';
            if (sp >= line.size()) break;
            pos = sp + 1;
        }
    }

    // Rounded notification box
    static void printNotice(const Notice& n) {
        const char* border = (n.kind == "err") ? RED : (n.kind == "warn") ? YELLOW : CYAN;
        const char* tcol   = (n.kind == "err") ? RED : (n.kind == "warn") ? BYELLOW : BGREEN;
        std::string title  = (n.kind == "err") ? "OOPS" : (n.kind == "warn") ? "HEADS UP" : "NICE!";

        std::cout << "\n  " << BOLD << border << TL << repeat(HZ, BOX_INNER) << TR << RESET << "\n";
        std::cout << "  " << BOLD << border << VT << RESET << " " << BOLD << tcol << title << RESET
                  << std::string(BOX_INNER - 1 - title.size(), ' ') << BOLD << border << VT << RESET << "\n";
        for (const std::string& line : wrap(n.text, BOX_INNER - 2)) {
            std::cout << "  " << BOLD << border << VT << RESET << " " << BOLD << WHITE;
            printHighlighted(line);
            std::cout << RESET << std::string(BOX_INNER - 1 - line.size(), ' ') << BOLD << border << VT << RESET << "\n";
        }
        std::cout << "  " << BOLD << border << BL << repeat(HZ, BOX_INNER) << BR << RESET << "\n";
    }

    // Top of every screen: brand, tagline and dashboard status bar
    static void printHeader(const HabitTracker& t) {
        int totalPoints = 0;
        for (Habit* h : t.habits()) totalPoints += h->calculatePoints();

        std::cout << "\n  " << BOLD << BGREEN << "StreakForge" << RESET
                  << "   " << ITALIC << GRAY << "Forge streaks. Earn real rewards." << RESET << "\n\n";

        std::cout << "  " << BOLD << WHITE << t.user().getName() << RESET;
        statItem("Day", std::to_string(t.today()));
        statItem("Habits", std::to_string(t.habits().size()));
        statItem("Freezes", std::to_string(t.freezesLeft()));
        statItem("Points", std::to_string(totalPoints));
        statItem("Coupons", std::to_string(t.coupons().size()));
        std::cout << "\n  " << DIM << GRAY << repeat(HZ, 66) << RESET << "\n";

        const auto& hist = t.history();
        size_t start = hist.size() > 2 ? hist.size() - 2 : 0;
        for (size_t i = start; i < hist.size(); i++) printLog(hist[i]);
    }

    static void statItem(const std::string& label, const std::string& value) {
        std::cout << "  " << DIM << GRAY << VT << RESET << "  " << DIM << label << " " << RESET
                  << BOLD << BYELLOW << value << RESET;
    }

    // Log line: "> Day 2: Next day started", colored by what happened
    static void printLog(const std::string& text) {
        size_t colon = text.find(':');
        std::string tag = (colon == std::string::npos) ? "" : text.substr(0, colon);
        std::string body = (colon == std::string::npos) ? text : text.substr(colon + 1);

        const char* color = WHITE;
        if (body.find("Reminder") != std::string::npos) color = BMAGENTA;
        else if (body.find("Next day") != std::string::npos) color = BBLUE;
        else if (body.find("Coupon") != std::string::npos) color = BYELLOW;
        else if (body.find("Freeze") != std::string::npos) color = BCYAN;
        else if (body.find("broken") != std::string::npos) color = RED;
        else if (body.find("done") != std::string::npos) color = BGREEN;
        else if (body.find("Deleted") != std::string::npos) color = YELLOW;

        std::cout << "  " << BOLD << GRAY << ">" << RESET << " " << BOLD << BBLUE << tag << RESET
                  << BOLD << color << ":" << body << RESET << "\n";
    }

    static void printReminders(const HabitTracker& t) {
        std::vector<ReminderItem> items = t.todaysReminders();
        if (items.empty()) return;
        heading("Reminders for today");
        for (const ReminderItem& r : items) {
            std::cout << "  " << BOLD << BYELLOW << "!" << RESET << " " << BOLD << WHITE << r.habit
                      << RESET << "  " << r.message << "\n";
            std::cout << "    " << ITALIC << GRAY << motivationFor(r.category, t.today()) << RESET << "\n";
        }
    }

    // Two-column menu row: bold blue numbers, bold white text (high contrast)
    static void menuRow(const std::string& numL, const std::string& textL,
                        const std::string& numR, const std::string& textR) {
        std::cout << "  " << BOLD << BBLUE << numL << RESET << "  " << BOLD << WHITE << padRight(textL, 28) << RESET
                  << BOLD << BBLUE << numR << RESET << "  " << BOLD << WHITE << textR << RESET << "\n";
    }

    static void printMenu() {
        heading("What are you doing today?");
        menuRow(" 1", "Add a Daily habit",          " 8", "Delete a habit");
        menuRow(" 2", "Add a Weekly habit",         " 9", "Weekly Rank Report");
        menuRow(" 3", "Add a Smart habit",          "10", "My coupons");
        menuRow(" 4", "See all habits",             "11", "Habits by category");
        menuRow(" 5", "Mark a habit done",          "12", "Add reminder for tomorrow");
        menuRow(" 6", "Freeze check",               "13", "Next day (check misses)");
        menuRow(" 7", "Search habits",              "14", "Save & exit");
        std::cout << "\n";
    }

    static void pause(const std::string& message) {
        std::cout << "\n  " << BOLD << BCYAN << message << RESET;
        std::string dummy;
        if (!std::getline(std::cin, dummy)) std::exit(0);
    }

    static int readInt(const std::string& prompt) {
        int x;
        std::cout << "  " << BOLD << prompt << RESET;
        while (!(std::cin >> x)) {
            if (std::cin.eof()) std::exit(0);
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "  " << RED << "Numbers only, please." << RESET << "\n  " << BOLD << prompt << RESET;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return x;
    }

    static std::string readLine(const std::string& prompt) {
        std::string s;
        std::cout << "  " << BOLD << prompt << RESET;
        if (!std::getline(std::cin, s)) std::exit(0);
        return s;
    }

    static std::string chooseCategory() {
        heading("Pick your vibe (category)");
        info("1. Health     (gym, sleep, water)");
        info("2. Study      (coding, reading)");
        info("3. Spiritual  (prayer, Quran)");
        info("4. Sports     (running, cricket)");
        info("5. Other");
        int c = readInt("Type a number (1-5): ");
        const std::string cats[] = {"Health", "Study", "Spiritual", "Sports", "Other"};
        if (c < 1 || c > 5) c = 5;
        return cats[c - 1];
    }

    // Colored badge tag: Gold = yellow, Silver = white, Bronze = orange
    static std::string badgeTag(const std::string& badge) {
        if (badge == "Gold")   return std::string(BOLD) + BYELLOW + "[Gold]" + RESET;
        if (badge == "Silver") return std::string(BOLD) + WHITE + "[Silver]" + RESET;
        if (badge == "Bronze") return std::string(BOLD) + "\033[38;5;208m" + "[Bronze]" + RESET;
        return std::string(GRAY) + "[no badge]" + RESET;
    }

    // Applies badge colors to a report string produced by showWeeklyRankReport
    static std::string colorizeBadges(std::string text) {
        const char* names[] = {"Gold", "Silver", "Bronze"};
        for (const char* n : names) {
            std::string plain = std::string("[") + n + "]";
            size_t pos = 0;
            while ((pos = text.find(plain, pos)) != std::string::npos) {
                std::string colored = badgeTag(n);
                text.replace(pos, plain.size(), colored);
                pos += colored.size();
            }
        }
        return text;
    }

    static bool hasSmartHabit(const HabitTracker& t) {
        for (Habit* h : t.habits()) if (dynamic_cast<SmartHabit*>(h)) return true;
        return false;
    }

    // One line of the habit list. shownNo is the number the user sees and types.
    static std::string habitLine(const HabitTracker& t, size_t index, size_t shownNo) {
        Habit* h = t.habits()[index];
        std::ostringstream out;
        out << "  " << BOLD << BCYAN << "#" << shownNo << RESET << " [" << h->typeName() << "] "
            << BOLD << h->getName() << RESET << " (" << h->getCategory() << ")  streak "
            << h->getStreak() << "  points " << h->calculatePoints() << "  " << badgeTag(h->getBadge());
        if (h->getLastDay() == t.today()) out << "  " << BGREEN << "<- done today" << RESET;
        out << "\n";
        if (SmartHabit* s = dynamic_cast<SmartHabit*>(h))
            out << "      " << ITALIC << GRAY << "reminder: " << s->getMessage() << RESET << "\n";
        return out.str();
    }

    static std::string habitList(const HabitTracker& t) {
        std::ostringstream out;
        for (size_t i = 0; i < t.habits().size(); i++) out << habitLine(t, i, i + 1);
        return out.str();
    }

    // Shows a numbered list and returns the REAL habit index.
    // For reminders (onlySmart) the list shows only Smart habits, numbered 1, 2, 3...
    static int pickHabit(const HabitTracker& t, const std::string& action, bool onlySmart = false) {
        if (t.habits().empty())
            throw std::invalid_argument("No habits added yet. Try option 1, 2 or 3 to add one.");
        if (onlySmart && !hasSmartHabit(t))
            throw std::invalid_argument("No Smart habits yet. Add one with option 3 to set reminders.");

        std::vector<size_t> realIndex;
        for (size_t i = 0; i < t.habits().size(); i++)
            if (!onlySmart || dynamic_cast<SmartHabit*>(t.habits()[i])) realIndex.push_back(i);

        heading(onlySmart ? "Your Smart habits (reminder list)" : "Your habits");
        for (size_t k = 0; k < realIndex.size(); k++) std::cout << habitLine(t, realIndex[k], k + 1);

        int choice = readInt("Type the number to " + action + ": ");
        if (choice < 1 || choice > (int)realIndex.size())
            throw std::out_of_range("Pick a number from the list shown above.");
        return (int)realIndex[choice - 1] + 1;   // convert to the tracker's 1-based number
    }

    static std::string captureReport(const HabitTracker& t) {
        std::ostringstream buf;
        std::streambuf* old = std::cout.rdbuf(buf.rdbuf());
        try {
            showWeeklyRankReport(t);
        } catch (...) {
            std::cout.rdbuf(old);
            throw;
        }
        std::cout.rdbuf(old);
        return colorizeBadges(buf.str());
    }

    static std::string couponsDetail(const HabitTracker& t) {
        std::ostringstream o;
        o << "\n  " << BOLD << BMAGENTA << "My coupons" << RESET << "\n";
        if (t.coupons().empty())
            o << "  No coupons yet. Your first one is closer than you think.\n";
        for (Coupon* c : t.coupons())
            o << "  " << BOLD << BYELLOW << c->getCode() << RESET << "  |  " << c->getStore() << "  |  "
              << c->getCategory() << "  |  " << BOLD << c->getDiscount() << "% off" << RESET << "\n";
        o << "\n  " << BOLD << BMAGENTA << "How close you are to the next coupon" << RESET << "\n";
        if (t.habits().empty()) o << "  Add a habit to start earning coupons.\n";
        for (const std::string& hint : t.couponHints()) o << "  " << hint << "\n";
        return o.str();
    }

    static Outcome handle(HabitTracker& t, int choice) {
        Outcome o;
        switch (choice) {
        case 1: {
            std::string n = readLine("Habit name (example: Gym): ");
            std::string c = chooseCategory();
            o.notice = Notice{"ok", t.addHabit(n, c, HabitType::Daily)};
            return o;
        }
        case 2: {
            std::string n = readLine("Habit name (example: Quran Recitation): ");
            std::string c = chooseCategory();
            o.notice = Notice{"ok", t.addHabit(n, c, HabitType::Weekly)};
            return o;
        }
        case 3: {
            std::string n = readLine("Habit name (example: Namaz): ");
            std::string c = chooseCategory();
            std::string m = readLine("Reminder text (example: Read 10 pages after Fajr): ");
            o.notice = Notice{"ok", t.addHabit(n, c, HabitType::Smart, m)};
            return o;
        }
        case 4:
            if (t.habits().empty()) {
                o.detail = "\n  No habits yet. Add your first one from option 1, 2 or 3.\n";
            } else {
                o.detail = "\n  " + std::string(BOLD) + BMAGENTA + "All your habits" + RESET + "\n" + habitList(t);
            }
            return o;
        case 5: {
            int n = pickHabit(t, "mark as done");
            o.notice = Notice{"ok", t.markHabitDone(n)};
            return o;
        }
        case 6:
            o.notice = Notice{"ok", "Freezes left: " + std::to_string(t.freezesLeft())
                + (t.freezeAllowed() ? ". You can use one now (1 per 7 days)."
                                     : ". Next freeze on day " + std::to_string(t.nextFreezeDay()) + ".")};
            return o;
        case 7: {
            heading("Search by");
            info("1. Habit name");
            info("2. Minimum streak");
            int how = readInt("Type 1 or 2: ");
            std::vector<int> found;
            if (how == 1) found = t.searchByName(readLine("Part of the name: "));
            else if (how == 2) found = t.searchByStreak(readInt("Minimum streak: "));
            else throw std::invalid_argument("Type 1 or 2 only.");
            if (found.empty()) { o.detail = "\n  No match. Try another search.\n"; return o; }
            std::ostringstream out;
            out << "\n  " << BOLD << BMAGENTA << "Search results" << RESET << "\n";
            for (int n : found) {
                Habit* h = t.habits()[n - 1];
                out << "  " << BOLD << BCYAN << n << RESET << ". " << h->getName() << "  streak "
                    << h->getStreak() << "  points " << h->calculatePoints() << "\n";
            }
            o.detail = out.str();
            return o;
        }
        case 8: {
            int n = pickHabit(t, "delete");
            o.notice = Notice{"warn", t.deleteHabit(n)};
            return o;
        }
        case 9:
            o.detail = "\n" + captureReport(t);
            return o;
        case 10:
            o.detail = couponsDetail(t);
            return o;
        case 11: {
            std::ostringstream out;
            out << "\n  " << BOLD << BMAGENTA << "Habits per category" << RESET << "\n";
            for (const auto& pair : t.categoryCounts())
                out << "  " << BOLD << pair.first << RESET << ": " << pair.second << " habit(s)\n";
            if (t.categoryCounts().empty()) out << "  No habits yet.\n";
            o.detail = out.str();
            return o;
        }
        case 12: {
            int n = pickHabit(t, "set a reminder for tomorrow", true);
            std::string m = readLine("Reminder for tomorrow: ");
            o.notice = Notice{"ok", t.setReminderForTomorrow(n, m)};
            return o;
        }
        case 13: {
            std::vector<int> missed = t.nextDay();
            std::vector<std::string> lines;
            lines.push_back("Day " + std::to_string(t.today()) + " is here. Fresh start, no cap.");
            if (missed.empty()) lines.push_back("No misses yesterday. Clean streak, bestie.");
            for (int n : missed) {
                Habit* h = t.habits()[n - 1];
                heading("You missed yesterday: " + h->getName());
                if (!t.freezeAllowed())
                    warning("Freeze not available (1 per 7 days). Next one: day " + std::to_string(t.nextFreezeDay()));
                info("1 = use a freeze (streak stays, freezes left: " + std::to_string(t.freezesLeft()) + ")");
                info("2 = let the streak drop to 0");
                int use = readInt("Your call (1 or 2): ");
                try {
                    lines.push_back(use == 1 ? t.checkStreakFreeze(n) : t.breakStreak(n));
                } catch (const std::exception& e) {
                    lines.push_back(e.what());
                    lines.push_back(t.breakStreak(n));
                }
            }
            std::string text;
            for (const std::string& l : lines) text += l + "\n";
            o.notice = Notice{missed.empty() ? "ok" : "warn", text};
            return o;
        }
        default:
            throw std::invalid_argument("Pick a number from 1 to 14.");
        }
    }

    static void onboarding(HabitTracker& t) {
        heading("Heyy! Welcome to StreakForge");
        std::string name = readLine("What's your good name? ");
        t.user().setName(name.empty() ? "Bestie" : name);
        heading("Which shop coupons are your thing?");
        info("1. Beauty and Makeup    2. Sports and Fitness    3. Books and Stationery");
        info("4. Tech Gadgets         5. Food and Cafes");
        int c = readInt("Type a number (1-5): ");
        const std::string cats[] = {"Beauty and Makeup", "Sports and Fitness",
                                    "Books and Stationery", "Tech Gadgets", "Food and Cafes"};
        if (c < 1 || c > 5) c = 1;
        t.user().setRewardCategory(cats[c - 1]);
    }

    static void printRecap(const HabitTracker& t) {
        heading("TODAY'S RECAP  (Day " + std::to_string(t.today()) + ")");
        if (t.habits().empty()) {
            info("No habits yet. Add one next time and start your streak.");
            return;
        }
        int doneToday = 0, totalPoints = 0;
        std::vector<std::string> doneCategories;
        for (Habit* h : t.habits()) {
            bool done = (h->getLastDay() == t.today());
            if (done) { doneToday++; doneCategories.push_back(h->getCategory()); }
            totalPoints += h->calculatePoints();
            std::cout << "  " << BOLD << (done ? BGREEN : BYELLOW) << (done ? "[DONE]" : "[ -- ]") << RESET
                      << "  " << BOLD << h->getName() << RESET << "  |  streak " << h->getStreak()
                      << "  |  points " << h->calculatePoints() << "  |  " << h->getBadge() << "\n";
        }
        heading("Score");
        info("Done today: " + std::to_string(doneToday) + " of " + std::to_string(t.habits().size()));
        info("Total points: " + std::to_string(totalPoints));
        info("Freezes left: " + std::to_string(t.freezesLeft()));

        heading("Motivation for you");
        std::vector<std::string> shown;
        for (const std::string& cat : doneCategories) {
            bool already = false;
            for (const std::string& s : shown) if (s == cat) already = true;
            if (already) continue;
            shown.push_back(cat);
            info(BOLD + cat + RESET + ": " + ITALIC + motivationFor(cat, t.today()) + RESET);
        }
        if (doneToday == 0)
            info(std::string("Nothing done today. Tomorrow is a new chance: ") + ITALIC + motivationFor("", t.today()) + RESET);
        std::cout << "\n";
    }
};

#endif
