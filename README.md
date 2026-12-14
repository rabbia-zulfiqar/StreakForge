# StreakForge

StreakForge is a gamified habit-tracking application written in C++ featuring both a **Console UI** (`ConsoleUI`) and a **2D raylib GUI** (`GuiApp`). It tracks **Daily**, **Weekly**, and **Smart** habits (such as prayer, gym or coding), awards points and streak badges (**Bronze 20%**, **Silver 50%**, **Gold 60%**), unlocks discount coupons, protects streaks with **Streak Freezes**, and saves progress to `data/streakforge_data.txt`.

This project is made for the **Object-Oriented Programming Lab**, **BSE-0 (Special)**, **Bahria University H-11 Campus, Islamabad**, **Fall 2026**.

## Team
1. **Rabbia Zulfiqar** (`09-131252-070`)
2. **Mahad Saeed** (`09-131252-050`)

## Features (14 Options)
1. **Add Daily Habit** (10 points per streak day)
2. **Add Weekly Habit** (50 points per streak day)
3. **Add Smart Habit** (10 points/day + reminder support + **+20 bonus** at 7+ day streak)
4. **See All Habits** (view type, category, streak, points, badge, and reminder)
5. **Mark Habit Done** (increments streak & points; unlocks coupon on new badge level)
6. **Freeze Check** (view remaining freezes—starts with 2—and 7-day cooldown status)
7. **Search Habits** (search by habit name or minimum streak)
8. **Delete Habit** (removes habit and frees heap memory)
9. **Weekly Rank Report** (ranks habits by points using overloaded `<`, template `getMax`, and friend `showWeeklyRankReport`)
10. **My Coupons** (view earned coupon codes, stores, discounts, copy code in GUI, and next-badge hints)
11. **Habits by Category** (groups and counts habits per category using `std::map`)
12. **Reminder for Tomorrow** (sets pending reminder text for a Smart habit to go live next day)
13. **Next Day** (advances day, activates pending reminders, and handles missed habits via Freeze or streak reset)
14. **Save & Exit** (shows summary/recap and saves state to `data/streakforge_data.txt`)

## How Days & Streak Freeze Work
- Moving to **Next Day** increments the day counter and applies pending reminders for Smart habits.
- Habits missed on the previous day are listed so you can either **use a Streak Freeze** (keeps the streak; **1 freeze allowed per 7 days**, starting with **2 freezes**) or **let the streak drop to 0**.
- If no freeze is available or none is left, the streak resets to `0`.

## How to Run
- Right-click the project folder and open/run it in **Visual Studio**.
- Keep the project folder structure intact so `data/streakforge_data.txt` reads and saves properly[cite: 3, 4].

## Status
1. Proposal submitted — **Done**
2. Habit hierarchy, polymorphism, operator overloading, template & STL — **Done**
3. `HabitTracker`, `RewardService`, `FileStorage` & exception handling — **Done**
4. Coupon system, Streak Freeze, Console UI & raylib GUI — **Done**
5. Testing, final report & presentation — **Done**
