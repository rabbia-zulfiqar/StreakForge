#ifndef UI_MOTIVATION_H
#define UI_MOTIVATION_H

#include <string>

// Quotes per habit category (changes each day)
inline std::string motivationFor(const std::string& category, int day) {
    int i = day % 2;
    if (category == "Spiritual") {
        const std::string q[] = {"\"Indeed, with hardship comes ease.\" (Quran 94:6)",
                                 "\"Indeed, Allah is with the patient.\" (Quran 2:153)"};
        return q[i];
    }
    if (category == "Health" || category == "Sports") {
        const std::string q[] = {
            "\"Champions aren't made in the gyms. Champions are made from something they have deep inside them.\" - Muhammad Ali",
            "\"Talent wins games, but teamwork and intelligence win championships.\" - Michael Jordan"};
        return q[i];
    }
    if (category == "Study") {
        return "\"The beautiful thing about learning is that no one can take it away from you.\" - B.B. King";
    }
    return "\"Small steps, done every day, become big results.\"";
}

#endif
