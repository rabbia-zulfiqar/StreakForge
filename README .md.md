# StreakForge

StreakForge is a simple console application written in C++. It tracks daily and weekly habits (such as prayer, gym, or coding). The more days in a row you do a habit, the more points and streak you earn. Good consistency also unlocks discount coupons.

This project is made for the Object-Oriented Programming Lab, BSE-2 (Special), Bahria University H11 Campus Islamabad, Fall 2026.

## Team
1. Rabbia Zulfiqar (09-131252-070)
2. Mahad Saeed (09-131252-050)

## Features
1. Add Daily, Weekly and Smart habits (Smart habits have a reminder message)
2. View, search and delete habits
3. Mark a habit as done for today. Streak and points increase.
4. Streak Freeze: when a day is missed, the user chooses whether to use one freeze to keep the streak. Each user starts with 2 freezes. If no freeze is used or none is left, the streak becomes 0.
5. Weekly Rank Report: habits ranked by points, with Bronze, Silver or Gold badges
6. Reward coupons: one coupon for each new badge level (Bronze 20%, Silver 50%, Gold 60%)
7. Habit count per category
8. Saves all data to a file, so records remain after the program is closed

## How days work
Use option "Next day" to move to the next day. The program lists the habits that were not done the day before. For each one, choose 1 to use a Streak Freeze, or 2 to let the streak break. If no freeze is left, the streak becomes 0.

## Project structure
1. `src` folder: source code files (.h and .cpp)
2. `data` folder: data file (streakforge_data.txt)
3. `docs` folder: project proposal PDF and class diagram
4. `README.md`: this file
5. `.gitignore`: files that GitHub should not upload

## How to compile and run
1. Install a C++ compiler (g++ version 11 or newer).
2. Open the project folder in a terminal and run:
   `g++ -std=c++17 src/*.cpp -o streakforge`
3. Start the program with:
   `./streakforge`
   (On Windows: `streakforge.exe`)

The program reads and writes `data/streakforge_data.txt`, so run it from the StreakForge folder.

## Status
1. Proposal submitted
2. Habit classes (inheritance, polymorphism, operator overloading, template): done
3. HabitTracker, menu, file handling and exception handling: done
4. Coupon system and Streak Freeze: done
5. Testing and final report: in progress
