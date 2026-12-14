# StreakForge

**Glow up your habits.** A C++ gamified habit tracker. Build daily, weekly and smart habits, earn points and streaks, protect a streak with a freeze (1 per 7 days), and unlock coupons with Bronze, Silver and Gold badges.

Object-Oriented Programming Lab, BSE-2 (Special), Bahria University H11 Campus Islamabad, Fall 2026.

## Team
1. Rabbia Zulfiqar (09-131252-070)
2. Mahad Saeed (09-131252-050)

## Architecture (4 layers)
```
src/
├── main.cpp                     entry point only
├── ui/                          PRESENTATION LAYER
│   ├── ConsoleUI.h              menu, header, notifications, input, recap
│   └── Motivation.h             quotes per category
├── services/                    CONTROLLER LAYER
│   ├── HabitTracker.h           central coordinator: habits, coupons, user, days, freezes,
│   │                            reminders, search, weekly rank report (friend function)
│   └── RewardService.h          decides and creates coupons, shows progress to next badge
├── models/                      DOMAIN LAYER (OOP objects)
│   ├── Habit.h                  abstract Habit, Reminder, DailyHabit, WeeklyHabit, SmartHabit
│   ├── Coupon.h                 coupon with static counter
│   ├── User.h                   name, freezes, favorite reward category
│   └── Badge.h                  badge thresholds and discounts
├── storage/                     PERSISTENCE LAYER
│   └── FileStorage.h            save and load streakforge_data.txt (| separated)
└── common/
    └── Utils.h                  getMax template, line splitting
data/
└── streakforge_data.txt         your saved progress (starts empty)
```
Flow: `main` → `ConsoleUI` → `HabitTracker` → `models`. `FileStorage` reads and writes the `HabitTracker` data.

## OOP concepts
Classes and objects, encapsulation (private/protected + getters/setters with `this->`), abstraction (abstract `Habit`), constructors and destructors (`HabitTracker` frees all habits and coupons), dynamic memory (`new`/`delete` for `Habit*` and `Coupon*`), function overloading (`addHabit` ×2, `searchBy...`), function overriding (`calculatePoints`, `typeName`), runtime polymorphism, static members (`Habit::totalHabits`, `Coupon::getTotalCoupons`), friend function (`showWeeklyRankReport`), operator overloading (`<`, `+`, `<<`), single inheritance (Daily, Weekly), multiple inheritance (Smart: Habit + Reminder), exception handling (empty names, wrong input, freeze rules, file errors), file handling, templates (`getMax`), STL (`vector`, `map`, `sort`).

## Compile and run
```
g++ -std=c++17 src/main.cpp -o streakforge.exe
streakforge.exe
```
Visual Studio: create an Empty Project, add `src/main.cpp` only, set C++17, and set Working Directory to the StreakForge folder. Then press Ctrl + F5.

## Status
1. Proposal submitted : done
2. Models, controller, storage and UI: done
3. Coupons, freeze limit, reminders and recap: done
4. Testing and final report: done
