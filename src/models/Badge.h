#ifndef MODELS_BADGE_H
#define MODELS_BADGE_H

#include <string>

// Badge rules in one place. 0 = none, 1 = Bronze, 2 = Silver, 3 = Gold
inline int badgeLevel(int points) {
    if (points >= 300) return 3;
    if (points >= 150) return 2;
    if (points >= 50)  return 1;
    return 0;
}

inline int pointsNeededFor(int level) {
    if (level == 1) return 50;
    if (level == 2) return 150;
    return 300;
}

inline std::string badgeName(int level) {
    if (level == 1) return "Bronze";
    if (level == 2) return "Silver";
    if (level == 3) return "Gold";
    return "None";
}

inline int discountFor(int level) {
    if (level == 1) return 20;
    if (level == 2) return 50;
    return 60;
}

inline std::string badgeLetter(int level) {
    if (level == 1) return "B";
    if (level == 2) return "S";
    return "G";
}

#endif
