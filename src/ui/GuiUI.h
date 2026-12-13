#ifndef UI_GUI_UI_H
#define UI_GUI_UI_H

// 2D GUI (raylib). Presentation layer only: it calls HabitTracker for every decision.
// Every tracker call is wrapped in try/catch, so a bad action shows a message and never crashes.

#include <algorithm>
#include <cmath>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include "raylib.h"
#include "../services/HabitTracker.h"
#include "../storage/FileStorage.h"

namespace gui {

const int W = 1000;
const int H = 640;
const char* DATA_FILE = "data/streakforge_data.txt";

// ---------- palette ----------
constexpr Color rgb(unsigned int c) {
    return Color{(unsigned char)((c >> 16) & 0xFF), (unsigned char)((c >> 8) & 0xFF),
                 (unsigned char)(c & 0xFF), 255};
}
const Color INDIGO = rgb(0x1E163A), PLUM = rgb(0x7A2E5D), AMBER = rgb(0xF59E1B);
const Color GOLD_A = rgb(0xFFD54F), GOLD_B = rgb(0xFF8F00), COCOA = rgb(0x4A1C0A);
const Color CREAM = rgb(0xFFF8E7), ESPRESSO = rgb(0x2B1105), IVORY = rgb(0xFFFDF7);
const Color MINT = rgb(0x26C6DA), LEAF = rgb(0x66BB6A), CORAL = rgb(0xFF5A36);
const Color EMERALD = rgb(0x2ECC71), SAND = rgb(0xE8A317), SAND_D = rgb(0xC97A10);
const Color SKY = rgb(0xBBDEFB), LILAC = rgb(0xE1BEE7), PEACH = rgb(0xFFCCBC), BUTTER = rgb(0xFFF59D);

// ---------- fonts and sprites (safe fallbacks, never crashes) ----------
struct Sprite {
    Texture2D tex{};
    bool has = false;
};

inline Sprite loadSprite(const char* path) {
    Sprite sp;
    if (FileExists(path)) {
        sp.tex = LoadTexture(path);
        sp.has = IsTextureValid(sp.tex);
    }
    return sp;
}

inline void unloadSprite(Sprite& sp) {
    if (sp.has) UnloadTexture(sp.tex);
    sp.has = false;
}

struct Assets {
    Font title{};
    Font body{};
    bool customFont = false;
    Sprite welcome;     // assets/sprites/mascot_welcome.png
    Sprite menu;        // assets/sprites/mascot_menu.png
    Sprite summary;     // assets/sprites/mascot_summary.png
};

// Tries an optional project font, then Windows system fonts, then raylib's default font.
// Loaded at a large size so text scales down/up crisply.
inline void loadAssets(Assets& a) {
    a.title = GetFontDefault();
    a.body = a.title;
    a.customFont = false;
    const char* candidates[] = {"assets/fonts/Fredoka-Regular.ttf",
                                "C:\\Windows\\Fonts\\segoeuib.ttf",
                                "C:\\Windows\\Fonts\\arialbd.ttf"};
    for (const char* path : candidates) {
        if (FileExists(path)) {
            Font f = LoadFontEx(path, 64, nullptr, 0);
            if (f.texture.id != 0) {
                SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
                a.title = f;
                a.body = f;
                a.customFont = true;
                break;
            }
        }
    }
    a.welcome = loadSprite("assets/sprites/mascot_welcome.png");
    a.menu = loadSprite("assets/sprites/mascot_menu.png");
    a.summary = loadSprite("assets/sprites/mascot_summary.png");
}

inline void unloadAssets(Assets& a) {
    if (a.customFont) UnloadFont(a.title);
    unloadSprite(a.welcome);
    unloadSprite(a.menu);
    unloadSprite(a.summary);
}

// ---------- drawing helpers ----------
inline Color brighten(Color c, int amount) {
    auto up = [amount](unsigned char v) { return (unsigned char)std::min(255, (int)v + amount); };
    return Color{up(c.r), up(c.g), up(c.b), c.a};
}

inline void drawTextAt(const Assets& a, bool title, const std::string& s, Vector2 pos, float size, Color c) {
    DrawTextEx(title ? a.title : a.body, s.c_str(), pos, size, 1.0f, c);
}

inline float textWidth(const Assets& a, bool title, const std::string& s, float size) {
    return MeasureTextEx(title ? a.title : a.body, s.c_str(), size, 1.0f).x;
}

inline void drawCentered(const Assets& a, bool title, const std::string& s, Rectangle box, float size, Color c) {
    float w = textWidth(a, title, s, size);
    Vector2 pos{box.x + (box.width - w) / 2.0f, box.y + (box.height - size) / 2.0f - 2.0f};
    drawTextAt(a, title, s, pos, size, c);
}

// Splits text into lines that fit maxW (prevents text going outside the box)
inline std::vector<std::string> wrapText(const Assets& a, const std::string& text, float size, float maxW) {
    std::vector<std::string> lines;
    std::istringstream words(text);
    std::string word, cur;
    while (words >> word) {
        std::string trial = cur.empty() ? word : cur + " " + word;
        if (!cur.empty() && textWidth(a, false, trial, size) > maxW) {
            lines.push_back(cur);
            cur = word;
        } else {
            cur = trial;
        }
    }
    if (!cur.empty()) lines.push_back(cur);
    return lines;
}

inline void drawCard(Rectangle r, Color fill) {
    DrawRectangleRounded(Rectangle{r.x, r.y + 5, r.width, r.height}, 0.18f, 10, COCOA);
    DrawRectangleRounded(r, 0.18f, 10, fill);
    DrawRectangleRoundedLinesEx(r, 0.18f, 10, 3.0f, COCOA);
}

// Chunky button with hover lift. Returns true when clicked this frame.
inline bool button(const Assets& a, Rectangle r, const std::string& label, Color fill, Color text, float size) {
    bool hover = CheckCollisionPointRec(GetMousePosition(), r);
    Rectangle face = hover ? Rectangle{r.x - 2, r.y - 2, r.width + 4, r.height + 4} : r;
    DrawRectangleRounded(Rectangle{r.x, r.y + 5, r.width, r.height}, 0.35f, 10, rgb(0x7A2E0A));
    DrawRectangleRounded(face, 0.35f, 10, hover ? brighten(fill, 18) : fill);
    DrawRectangleRoundedLinesEx(face, 0.35f, 10, 3.0f, COCOA);
    drawCentered(a, true, label, face, size, text);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

inline bool clicked(Rectangle r) {
    return CheckCollisionPointRec(GetMousePosition(), r) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// Sunset sky + floating bubbles + golden ground
inline void drawBackground(float t) {
    DrawRectangleGradientV(0, 0, W, (int)(H * 0.55f), INDIGO, PLUM);
    DrawRectangleGradientV(0, (int)(H * 0.55f), W, H - (int)(H * 0.55f), PLUM, AMBER);
    for (int i = 0; i < 9; i++) {
        float y = std::fmod(H - (t * 22.0f + i * 75.0f), (float)H);
        float x = 60.0f + i * 110.0f;
        DrawCircleV(Vector2{x, y}, 14.0f + (i % 3) * 8.0f, Color{255, 255, 255, 40});
    }
    DrawRectangle(0, H - 70, W, 70, SAND);
    DrawRectangle(0, H - 70, W, 6, SAND_D);
}

enum class Pose { Wave, Clipboard, Trophy };

// Four-point sparkle star
inline void drawStar(float cx, float cy, float r, Color c) {
    DrawLineEx(Vector2{cx - r, cy}, Vector2{cx + r, cy}, 2.0f, c);
    DrawLineEx(Vector2{cx, cy - r}, Vector2{cx, cy + r}, 2.0f, c);
    DrawCircleV(Vector2{cx, cy}, r * 0.25f, c);
}

// Party popper with confetti (replaces the party emoji)
inline void drawPartyIcon(float cx, float cy, float s) {
    Vector2 tip{cx - 18 * s, cy + 20 * s};
    DrawLineEx(tip, Vector2{cx + 14 * s, cy - 6 * s}, 9 * s, COCOA);
    DrawLineEx(tip, Vector2{cx + 14 * s, cy - 6 * s}, 5 * s, GOLD_A);
    DrawLineEx(Vector2{cx + 6 * s, cy + 6 * s}, Vector2{cx + 14 * s, cy - 6 * s}, 3 * s, CORAL);
    DrawCircleV(Vector2{cx + 20 * s, cy - 18 * s}, 4 * s, MINT);
    DrawCircleV(Vector2{cx + 30 * s, cy - 6 * s}, 3.5f * s, GOLD_B);
    DrawCircleV(Vector2{cx + 8 * s, cy - 28 * s}, 3.5f * s, CORAL);
    DrawCircleV(Vector2{cx + 36 * s, cy + 8 * s}, 3 * s, LEAF);
    drawStar(cx + 26 * s, cy - 26 * s, 6 * s, rgb(0xFF8FB1));
    drawStar(cx + 42 * s, cy - 16 * s, 4 * s, GOLD_B);
}

// Procedural fox (used when the PNG is missing)
inline void drawFox(float cx, float cy, float s, Pose pose) {
    const Color EAR_IN = rgb(0xFFB3A7);
    const Color MUZZLE = rgb(0xFFF1D6);
    const Color BLUSH = Color{255, 120, 130, 150};

    // tail behind the body (only for the wave pose)
    if (pose == Pose::Wave) DrawCircleV(Vector2{cx - 50 * s, cy + 30 * s}, 14 * s, COCOA);

    // ears: dark outline, pink inside
    for (int side = -1; side <= 1; side += 2) {
        DrawCircleV(Vector2{cx + side * 28 * s, cy - 44 * s}, 16 * s, COCOA);
        DrawCircleV(Vector2{cx + side * 28 * s, cy - 44 * s}, 10 * s, EAR_IN);
    }
    // head: outline then golden fill
    DrawCircleV(Vector2{cx, cy}, 44 * s, COCOA);
    DrawCircleV(Vector2{cx, cy}, 41 * s, GOLD_B);
    // cream muzzle
    DrawCircleV(Vector2{cx, cy + 12 * s}, 22 * s, MUZZLE);

    // big expressive eyes with highlights
    for (int side = -1; side <= 1; side += 2) {
        DrawCircleV(Vector2{cx + side * 14 * s, cy - 6 * s}, 8.5f * s, IVORY);
        DrawCircleV(Vector2{cx + side * 14 * s, cy - 6 * s}, 5.5f * s, ESPRESSO);
        DrawCircleV(Vector2{cx + side * 12 * s, cy - 8.5f * s}, 2.0f * s, IVORY);
        DrawCircleV(Vector2{cx + side * 26 * s, cy + 8 * s}, 6 * s, BLUSH);   // blush
    }
    // nose and a happy smile
    DrawCircleV(Vector2{cx, cy + 7 * s}, 6 * s, COCOA);
    DrawLineEx(Vector2{cx - 9 * s, cy + 16 * s}, Vector2{cx, cy + 21 * s}, 3 * s, COCOA);
    DrawLineEx(Vector2{cx, cy + 21 * s}, Vector2{cx + 9 * s, cy + 16 * s}, 3 * s, COCOA);

    // scarf and little paws at the bottom
    DrawCircleV(Vector2{cx, cy + 40 * s}, 16 * s, CORAL);
    DrawCircleV(Vector2{cx - 22 * s, cy + 54 * s}, 9 * s, COCOA);
    DrawCircleV(Vector2{cx + 22 * s, cy + 54 * s}, 9 * s, COCOA);
    DrawCircleV(Vector2{cx - 22 * s, cy + 54 * s}, 6 * s, MUZZLE);
    DrawCircleV(Vector2{cx + 22 * s, cy + 54 * s}, 6 * s, MUZZLE);

    if (pose == Pose::Wave) {
        // waving arm with a paw and motion marks
        DrawLineEx(Vector2{cx + 36 * s, cy + 16 * s}, Vector2{cx + 66 * s, cy - 24 * s}, 10 * s, COCOA);
        DrawLineEx(Vector2{cx + 36 * s, cy + 16 * s}, Vector2{cx + 66 * s, cy - 24 * s}, 5 * s, GOLD_B);
        DrawCircleV(Vector2{cx + 70 * s, cy - 30 * s}, 11 * s, COCOA);
        DrawCircleV(Vector2{cx + 70 * s, cy - 30 * s}, 8 * s, MUZZLE);
        DrawLineEx(Vector2{cx + 84 * s, cy - 36 * s}, Vector2{cx + 92 * s, cy - 44 * s}, 3 * s, COCOA);
        DrawLineEx(Vector2{cx + 84 * s, cy - 24 * s}, Vector2{cx + 96 * s, cy - 24 * s}, 3 * s, COCOA);
    } else if (pose == Pose::Clipboard) {
        // clipboard with three green checkmarks
        Rectangle board{cx + 30 * s, cy + 6 * s, 50 * s, 62 * s};
        DrawRectangleRounded(board, 0.2f, 8, IVORY);
        DrawRectangleRoundedLinesEx(board, 0.2f, 8, 3.0f, COCOA);
        DrawRectangleRec(Rectangle{board.x + 16 * s, board.y - 4 * s, 18 * s, 8 * s}, COCOA);   // clip
        for (int i = 0; i < 3; i++) {
            float y = board.y + (16 + i * 16) * s;
            DrawLineEx(Vector2{board.x + 8 * s, y}, Vector2{board.x + 13 * s, y + 5 * s}, 3 * s, LEAF);
            DrawLineEx(Vector2{board.x + 13 * s, y + 5 * s}, Vector2{board.x + 21 * s, y - 3 * s}, 3 * s, LEAF);
            DrawRectangleRec(Rectangle{board.x + 26 * s, y, 18 * s, 4 * s}, rgb(0xB0BEC5));
        }
    } else {
        // golden trophy with handles and a crown
        DrawRectangleRounded(Rectangle{cx + 34 * s, cy - 10 * s, 44 * s, 42 * s}, 0.3f, 8, GOLD_A);
        DrawRectangleRoundedLinesEx(Rectangle{cx + 34 * s, cy - 10 * s, 44 * s, 42 * s}, 0.3f, 8, 3.0f, COCOA);
        DrawCircleV(Vector2{cx + 32 * s, cy + 2 * s}, 8 * s, GOLD_B);
        DrawCircleV(Vector2{cx + 80 * s, cy + 2 * s}, 8 * s, GOLD_B);
        DrawRectangleRec(Rectangle{cx + 50 * s, cy + 32 * s, 12 * s, 12 * s}, GOLD_A);
        DrawRectangleRounded(Rectangle{cx + 40 * s, cy + 44 * s, 32 * s, 9 * s}, 0.4f, 6, GOLD_B);
        // crown on the fox's head
        DrawRectangleRec(Rectangle{cx - 14 * s, cy - 62 * s, 28 * s, 10 * s}, GOLD_A);
        DrawCircleV(Vector2{cx - 14 * s, cy - 66 * s}, 5 * s, GOLD_A);
        DrawCircleV(Vector2{cx, cy - 70 * s}, 5 * s, GOLD_A);
        DrawCircleV(Vector2{cx + 14 * s, cy - 66 * s}, 5 * s, GOLD_A);
    }
}

// Draws the PNG mascot if it loaded, otherwise the procedural fox
inline void drawMascot(const Assets& a, const Sprite& sp, Pose pose, float cx, float cy, float s) {
    (void)a;
    if (sp.has) {
        float w = (float)sp.tex.width * s, h = (float)sp.tex.height * s;
        DrawTexturePro(sp.tex, Rectangle{0, 0, (float)sp.tex.width, (float)sp.tex.height},
                       Rectangle{cx - w / 2, cy - h / 2, w, h}, Vector2{0, 0}, 0.0f, WHITE);
        return;
    }
    drawFox(cx, cy, s, pose);
}

// Text input box. Returns true if this box is the active one.
struct TextField {
    std::string text;
    size_t maxLen = 20;
};

inline void typeInto(TextField& f, bool active) {
    if (!active) return;
    int c = GetCharPressed();
    while (c > 0) {
        if (c >= 32 && c <= 126 && f.text.size() < f.maxLen) f.text += (char)c;
        c = GetCharPressed();
    }
    if (IsKeyPressed(KEY_BACKSPACE) && !f.text.empty()) f.text.pop_back();
}

inline void drawField(const Assets& a, Rectangle r, const TextField& f, bool active, const std::string& hint) {
    drawCard(r, IVORY);
    if (active) DrawRectangleRoundedLinesEx(r, 0.18f, 10, 4.0f, MINT);
    std::string shown = f.text.empty() ? hint : f.text;
    Color c = f.text.empty() ? rgb(0x9E8A7A) : ESPRESSO;
    if (active && (int)(GetTime() * 2) % 2 == 0 && !f.text.empty()) shown += "|";
    drawTextAt(a, false, shown, Vector2{r.x + 14, r.y + 12}, 24, c);
}

// ---------- app ----------
enum class Screen { Splash, Hub, Add, List, Search, Reminder, Report, Coupons, Info, Missed, Summary };

class GuiApp {
public:
    GuiApp() : tracker_() {}

    int run() {
        InitWindow(W, H, "StreakForge");
        SetTargetFPS(60);
        loadAssets(assets_);
        std::vector<std::string> warnings;
        try {
            warnings = FileStorage::load(tracker_, DATA_FILE);
        } catch (...) {
            warnings.push_back("Data file could not be read. Starting fresh.");
        }
        claimed_ = tracker_.coupons().size();   // older coupons are not shown again
        if (tracker_.user().getName() != "Guest") nameField_.text = tracker_.user().getName();
        for (const std::string& w : warnings) setBanner("warn", w);

        while (!WindowShouldClose() && running_) {
            float t = GetTime();
            BeginDrawing();
            drawBackground((float)t);
            switch (screen_) {
            case Screen::Splash:   drawSplash(); break;
            case Screen::Hub:      drawHub(); break;
            case Screen::Add:      drawAdd(); break;
            case Screen::List:     drawList(false); break;
            case Screen::Search:   drawList(true); break;
            case Screen::Reminder: drawReminder(); break;
            case Screen::Report:   drawReport(); break;
            case Screen::Coupons:  drawCoupons(); break;
            case Screen::Info:     drawInfo(); break;
            case Screen::Missed:   drawMissed(); break;
            case Screen::Summary:  drawSummary(); break;
            }
            EndDrawing();
        }
        saveQuietly();
        unloadAssets(assets_);
        CloseWindow();
        return 0;
    }

private:
    HabitTracker tracker_;
    Assets assets_;
    Screen screen_ = Screen::Splash;
    bool running_ = true;

    TextField nameField_, habitField_, reminderField_, searchField_;
    int activeField_ = 0;               // which text box has focus
    int shop_ = 0;                      // selected coupon shop (0..4)
    bool shopOpen_ = false;
    int addType_ = 0;                   // 0 daily, 1 weekly, 2 smart
    int selectedHabit_ = 0;             // 1-based habit number for reminders
    std::vector<int> missed_;
    size_t missedPos_ = 0;
    std::string missedResult_;          // consequence shown after Use Freeze / Let it drop
    std::string banner_ = "Type your good name and press Play to start.";
    std::string bannerKind_ = "ok";
    size_t claimed_ = 0;                // coupons already claimed in this session
    std::string reminderMsg_;           // error shown on the Reminder screen itself
    bool reminderOpen_ = false;         // reminder alert shown on the hub
    int copiedRow_ = -1;                // My Coupons row that was just copied
    double copiedUntil_ = 0.0;          // "Copied!" feedback visible until this time

    static const char* shopName(int i) {
        static const char* names[] = {"Beauty and Makeup", "Sports and Fitness", "Books and Stationery",
                                      "Tech Gadgets", "Food and Cafes"};
        return names[i];
    }
    static const char* shopShort(int i) {
        static const char* names[] = {"Beauty", "Sports", "Books", "Tech", "Food"};
        return names[i];
    }

    void setBanner(const std::string& kind, const std::string& text) {
        bannerKind_ = kind;
        banner_ = text;
    }

    void saveQuietly() {
        try {
            FileStorage::save(tracker_, DATA_FILE);
        } catch (...) {
            // a failed save must never crash the window
        }
    }

    // Runs a tracker action safely. Returns true if it worked.
    template <typename F>
    bool safe(F action) {
        try {
            action();
            return true;
        } catch (const std::exception& e) {
            setBanner("err", e.what());
        } catch (...) {
            setBanner("err", "Something went wrong. Please try again.");
        }
        return false;
    }

    void goTo(Screen s) { screen_ = s; }

    // ---------- Screen 1: welcome and setup ----------
    void drawSplash() {
        drawCentered(assets_, true, "StreakForge", Rectangle{0, 40, W, 90}, 84, IVORY);
        drawCentered(assets_, false, "Forge streak. Earn real rewards", Rectangle{0, 130, W, 40}, 28, BUTTER);
        drawMascot(assets_, assets_.welcome, Pose::Wave, 130, 490, 0.9f);

        Rectangle card{300, 180, 400, 330};
        drawCard(card, CREAM);
        drawTextAt(assets_, false, "What's your good name?", Vector2{card.x + 20, card.y + 14}, 22, ESPRESSO);
        Rectangle nameBox{card.x + 20, card.y + 46, card.width - 40, 52};
        if (clicked(nameBox)) activeField_ = 0;
        typeInto(nameField_, activeField_ == 0);
        drawField(assets_, nameBox, nameField_, activeField_ == 0, "e.g. Zoya");

        drawTextAt(assets_, false, "Which shop coupons are your thing?", Vector2{card.x + 20, card.y + 116}, 20, ESPRESSO);
        Rectangle shopBtn{card.x + 20, card.y + 146, card.width - 40, 46};
        if (clicked(shopBtn)) shopOpen_ = !shopOpen_;
        drawCard(shopBtn, GOLD_A);
        drawTextAt(assets_, false, std::string(shopShort(shop_)) + "  (tap to change)",
                   Vector2{shopBtn.x + 14, shopBtn.y + 10}, 22, ESPRESSO);
        if (shopOpen_) {
            for (int i = 0; i < 5; i++) {
                Rectangle chip{card.x + 20 + (i % 3) * 124.0f, card.y + 200 + (i / 3) * 44.0f, 116, 36};
                if (clicked(chip)) { shop_ = i; shopOpen_ = false; }
                drawCard(chip, i == shop_ ? MINT : LILAC);
                drawCentered(assets_, false, shopShort(i), chip, 18, ESPRESSO);
            }
        }

        if (button(assets_, Rectangle{300, 530, 400, 64}, "Play! Start Forging", GOLD_A, ESPRESSO, 28)) {
            std::string name = nameField_.text;
            if (name.empty()) {
                setBanner("warn", "Type your good name first, then press Play.");
            } else {
                tracker_.user().setName(name);
                tracker_.user().setRewardCategory(shopName(shop_));
                setBanner("ok", "Nice, welcome " + name + "! Let's forge your streak today.");
                goTo(Screen::Hub);
                openReminderIfAny();
            }
        }
        drawBanner(Rectangle{0, 0, 0, 0}, false);
    }

    // Banner shown at the top of the hub (or as a toast on other screens)
    void drawBanner(Rectangle r, bool show) {
        if (!show || banner_.empty()) return;
        Color fill = bannerKind_ == "err" ? rgb(0xFFE0D6) : bannerKind_ == "warn" ? BUTTER : rgb(0xDFF7E8);
        Color edge = bannerKind_ == "err" ? CORAL : bannerKind_ == "warn" ? GOLD_B : EMERALD;
        drawCard(r, fill);
        DrawRectangleRoundedLinesEx(r, 0.18f, 10, 3.0f, edge);
        auto lines = wrapText(assets_, banner_, 22, r.width - 40);
        float y = r.y + (r.height - (float)lines.size() * 26) / 2.0f;
        for (const std::string& line : lines) {
            drawTextAt(assets_, false, line, Vector2{r.x + 20, y}, 22, ESPRESSO);
            y += 26;
        }
    }

    // ---------- Screen 2: 14-box menu hub ----------
    void drawHub() {
        drawBanner(Rectangle{36, 26, 800, 96}, true);
        drawMascot(assets_, assets_.menu, Pose::Clipboard, 896, 74, 0.8f);

        struct Box { const char* label; Color color; };
        const Box boxes[14] = {
            {"1. Add Daily Habit", GOLD_A}, {"2. Add Weekly Habit", SKY}, {"3. Add Smart Habit", LEAF},
            {"4. See Habits", PEACH}, {"5. Mark Done", LEAF}, {"6. Freeze Check", SKY},
            {"7. Search", LILAC}, {"8. Delete", PEACH}, {"9. Weekly Rank", BUTTER},
            {"10. My Coupons", LILAC}, {"11. Categories", SKY}, {"12. Reminder", LILAC},
            {"13. Next Day", BUTTER}, {"14. Save & Exit", PEACH}};

        const float bw = 176, bh = 80, gap = 14;
        for (int i = 0; i < 14; i++) {
            int row = i / 5, col = i % 5;
            int inRow = (row == 2) ? 4 : 5;
            float rowW = inRow * bw + (inRow - 1) * gap;
            float x = (W - rowW) / 2.0f + (col * (bw + gap));
            if (row == 2) x = (W - rowW) / 2.0f + ((i % 5) * (bw + gap));
            float y = 186 + row * (bh + gap);
            Rectangle r{x, y, bw, bh};
            float labelSize = (i < 3) ? 18.0f : 20.0f;   // long labels get a smaller size so they fit
            if (!reminderOpen_ && button(assets_, r, boxes[i].label, boxes[i].color, ESPRESSO, labelSize)) openOption(i + 1);
        }

        if (pendingRewards() > 0) {
            const std::string code = tracker_.coupons().back()->getCode();
            drawBadgeTop(Rectangle{36, 132, 800, 46}, code);
            drawTicket(Rectangle{200, 472, 360, 108}, code);
            drawPartyIcon(604, 526, 1.1f);
            if (!reminderOpen_ && button(assets_, Rectangle{690, 488, 240, 64}, "Claim Rewards", rgb(0xF39C12), ESPRESSO, 22))
                claimRewards();
        }
        drawTextAt(assets_, false, "Habits: " + std::to_string(tracker_.habits().size())
                   + "   Points: " + std::to_string(totalPoints())
                   + "   Freezes: " + std::to_string(tracker_.freezesLeft()),
                   Vector2{36, 605}, 20, rgb(0x1F1610));
        if (reminderOpen_) drawReminderAlert();   // drawn last, on top of the hub
    }

    // Reminders for habits not done today. Shown on the hub when the day starts.
    void openReminderIfAny() {
        reminderOpen_ = !tracker_.todaysReminders().empty();
    }

    void drawReminderAlert() {
        std::vector<ReminderItem> items = tracker_.todaysReminders();
        if (items.empty()) {
            reminderOpen_ = false;          // all reminders done (or none set): alert clears itself
            return;
        }
        DrawRectangle(0, 0, W, H, Color{20, 10, 30, 170});
        const size_t shownCount = std::min<size_t>(items.size(), 4);
        float cardH = 110 + (float)shownCount * 64 + (items.size() > 4 ? 24 : 0);
        Rectangle card{(W - 640) / 2.0f, (H - cardH) / 2.0f - 20, 640, cardH};
        drawCard(card, CREAM);
        drawCentered(assets_, true, "Reminders for today", Rectangle{card.x, card.y + 14, card.width, 40}, 32, COCOA);
        float y = card.y + 70;
        for (size_t i = 0; i < shownCount; i++) {
            Rectangle row{card.x + 24, y, card.width - 48, 54};
            drawCard(row, BUTTER);
            std::string line = "[" + items[i].habit + "]  " + items[i].message;
            auto lines = wrapText(assets_, line, 18, row.width - 24);
            float ty = row.y + (row.height - (float)std::min<size_t>(lines.size(), 2) * 22) / 2.0f;
            for (size_t k = 0; k < lines.size() && k < 2; k++) {
                drawTextAt(assets_, false, lines[k], Vector2{row.x + 12, ty}, 18, ESPRESSO);
                ty += 22;
            }
            y += 64;
        }
        if (items.size() > 4)
            drawTextAt(assets_, false, "+" + std::to_string(items.size() - 4) + " more (see option 4)",
                       Vector2{card.x + 24, y}, 16, COCOA);
        if (button(assets_, Rectangle{card.x + (card.width - 200) / 2, card.y + cardH - 72, 200, 52},
                   "Got it", GOLD_A, ESPRESSO, 22))
            reminderOpen_ = false;
    }

    void drawTicket(Rectangle r, const std::string& code) {
        drawCard(r, GOLD_A);
        DrawRectangleRoundedLinesEx(r, 0.18f, 10, 4.0f, GOLD_B);
        drawCentered(assets_, true, "COUPON EARNED", Rectangle{r.x, r.y + 4, r.width, 28}, 24, COCOA);
        drawCentered(assets_, true, code, Rectangle{r.x, r.y + 32, r.width, 36}, 28, rgb(0xB35A00));
        drawCentered(assets_, false, "Use this code at checkout", Rectangle{r.x, r.y + 68, r.width, 22}, 16, ESPRESSO);
        // inner thin frame and sparkles (size and border thickness unchanged)
        DrawRectangleRoundedLinesEx(Rectangle{r.x + 8, r.y + 8, r.width - 16, r.height - 16}, 0.2f, 8, 1.5f, GOLD_B);
        drawStar(r.x + 22, r.y + 22, 6, IVORY);
        drawStar(r.x + r.width - 22, r.y + r.height - 22, 6, IVORY);
    }

    // Pending rewards = coupons that were earned but not claimed yet
    size_t pendingRewards() const {
        size_t total = tracker_.coupons().size();
        return total > claimed_ ? total - claimed_ : 0;
    }

    // Badge box on TOP (below the banner): pink, party icon, one line of text
    void drawBadgeTop(Rectangle r, const std::string& code) {
        drawCard(r, rgb(0xFF8FB1));
        drawPartyIcon(r.x + 34, r.y + r.height / 2, 0.5f);
        std::string text = "Congratulations! Badge unlocked! Your coupon code is " + code + "!";
        auto lines = wrapText(assets_, text, 18, r.width - 90);
        float y = r.y + (r.height - (float)lines.size() * 22) / 2.0f;
        for (const std::string& line : lines) {
            drawTextAt(assets_, false, line, Vector2{r.x + 70, y}, 18, ESPRESSO);
            y += 22;
        }
    }

    int totalPoints() const {
        int total = 0;
        for (Habit* h : tracker_.habits()) total += h->calculatePoints();
        return total;
    }

    // Opens the screen for one of the 14 options
    void openOption(int n) {
        switch (n) {
        case 1: addType_ = 0; habitField_.text.clear(); reminderField_.text.clear(); activeField_ = 1; goTo(Screen::Add); break;
        case 2: addType_ = 1; habitField_.text.clear(); activeField_ = 1; goTo(Screen::Add); break;
        case 3: addType_ = 2; habitField_.text.clear(); reminderField_.text.clear(); activeField_ = 1; goTo(Screen::Add); break;
        case 4: activeField_ = 0; goTo(Screen::List); break;
        case 5: activeField_ = 0; goTo(Screen::List); break;
        case 6: goTo(Screen::Info); break;
        case 7: searchField_.text.clear(); activeField_ = 3; goTo(Screen::Search); break;
        case 8: activeField_ = 0; goTo(Screen::List); break;
        case 9: goTo(Screen::Report); break;
        case 10: goTo(Screen::Coupons); break;
        case 11: goTo(Screen::Info); break;
        case 12: activeField_ = 0; goTo(Screen::List); break;
        case 13: nextDay(); break;
        case 14: saveQuietly(); goTo(Screen::Summary); break;
        }
        mode_ = n;
    }

    int mode_ = 0;   // which hub option opened the list / info screen

    // ---------- Add habit (options 1, 2, 3) ----------
    void drawAdd() {
        const char* typeName = addType_ == 0 ? "Add New Daily Habit" : addType_ == 1 ? "Add New Weekly Habit" : "Add New Smart Habit";
        drawCentered(assets_, true, typeName, Rectangle{0, 26, W, 50}, 40, IVORY);

        Rectangle card{160, 96, 680, 150};
        drawCard(card, CREAM);
        drawTextAt(assets_, false, "Enter habit name", Vector2{card.x + 20, card.y + 12}, 22, ESPRESSO);
        Rectangle nameBox{card.x + 20, card.y + 44, card.width - 40, 48};
        if (clicked(nameBox)) activeField_ = 1;
        typeInto(habitField_, activeField_ == 1);
        drawField(assets_, nameBox, habitField_, activeField_ == 1, "e.g. gym");

        if (addType_ == 2) {
            Rectangle note{160, 262, 680, 52};
            drawCard(note, BUTTER);
            drawCentered(assets_, false, "To add a reminder, go to box 12 (Reminder) after this habit is made.",
                         note, 18, ESPRESSO);
        }

        drawCentered(assets_, true, "Pick your vibe!", Rectangle{0, 330, W, 40}, 32, IVORY);
        struct Vibe { const char* name; const char* sub; Color color; int shop; };
        const Vibe vibes[4] = {
            {"Beast Mode", "Intense / everyday", CORAL, 1},
            {"Chill & Easy", "Relaxed pacing", LEAF, 0},
            {"Daily Grind", "Routine / study", SKY, 2},
            {"Consistency King", "Long streaks", LILAC, 3}};
        for (int i = 0; i < 4; i++) {
            Rectangle r{160 + i * 175.0f, 380, 165, 120};
            bool hover = CheckCollisionPointRec(GetMousePosition(), r);
            drawCard(hover ? Rectangle{r.x - 2, r.y - 2, r.width + 4, r.height + 4} : r,
                     hover ? brighten(vibes[i].color, 12) : vibes[i].color);
            drawCentered(assets_, true, vibes[i].name, Rectangle{r.x, r.y + 22, r.width, 34}, 22, ESPRESSO);
            drawCentered(assets_, false, vibes[i].sub, Rectangle{r.x, r.y + 62, r.width, 26}, 17, ESPRESSO);
            if (clicked(r)) createHabit(vibes[i].shop);
        }

        if (button(assets_, Rectangle{60, 578, 200, 52}, "Back", CREAM, ESPRESSO, 22)) {
            goTo(Screen::Hub);
        }
        drawMascot(assets_, assets_.welcome, Pose::Wave, 880, 540, 0.6f);
    }

    void createHabit(int vibeShop) {
        std::string name = habitField_.text;
        if (name.empty()) { setBanner("err", "Type a habit name first (example: gym)."); activeField_ = 1; return; }
        std::string category = shopName(vibeShop);
        // vibe maps to a habit category (Health, Sports, Study, Spiritual)
        const char* cats[] = {"Health", "Sports", "Study", "Spiritual"};
        std::string habitCat = cats[vibeShop % 4];
        std::string msg;
        bool ok = safe([&] {
            if (addType_ == 0) msg = tracker_.addHabit(name, habitCat, HabitType::Daily);
            else if (addType_ == 1) msg = tracker_.addHabit(name, habitCat, HabitType::Weekly);
            else {
                msg = tracker_.addHabit(name, habitCat, HabitType::Smart, "");   // reminder comes from box 12
            }
        });
        (void)category;
        if (ok) {
            setBanner("ok", "Nice! '" + name + "' is live. " + msg);
            goTo(Screen::Hub);
        }
    }

    // ---------- Lists: See habits (4), Mark done (5), Delete (8), Reminder pick (12), Search (7) ----------
    std::vector<int> visibleHabits(bool search) const {
        std::vector<int> out;
        for (size_t i = 0; i < tracker_.habits().size(); i++) {
            if (search && searchField_.text.size() > 0 &&
                tracker_.habits()[i]->getName().find(searchField_.text) == std::string::npos)
                continue;
            out.push_back((int)i + 1);
        }
        return out;
    }

    void drawList(bool searchMode) {
        std::string title = mode_ == 5 ? "Tap a habit to mark it done" : mode_ == 8 ? "Tap a habit to delete it"
                          : mode_ == 12 ? "Tap a Smart habit to set a reminder" : "Your habits";
        if (searchMode) title = "Search your habits";
        drawCentered(assets_, true, title, Rectangle{0, 22, W, 46}, 36, IVORY);

        int top = 96;
        if (searchMode) {
            Rectangle sbox{160, 84, 680, 48};
            if (clicked(sbox)) activeField_ = 3;
            typeInto(searchField_, activeField_ == 3);
            drawField(assets_, sbox, searchField_, activeField_ == 3, "type part of the name");
            top = 146;
        }

        std::vector<int> shown = visibleHabits(searchMode);
        if (tracker_.habits().empty()) {
            drawCard(Rectangle{160, 200, 680, 120}, CREAM);
            drawCentered(assets_, false, "No habits yet. Go back and press Add.", Rectangle{160, 240, 680, 40}, 24, ESPRESSO);
        } else if (shown.empty()) {
            drawCard(Rectangle{160, 200, 680, 120}, CREAM);
            drawCentered(assets_, false, "No habit matches your search.", Rectangle{160, 240, 680, 40}, 24, ESPRESSO);
        }

        size_t maxRows = std::min<size_t>(shown.size(), 8);
        for (size_t k = 0; k < maxRows; k++) {
            Habit* h = tracker_.habits()[shown[k] - 1];
            Rectangle r{120, top + (float)k * 56, 760, 46};
            bool hover = CheckCollisionPointRec(GetMousePosition(), r);
            bool doneToday = (h->getLastDay() == tracker_.today());
            Color rowFill = doneToday ? rgb(0xC8F7C5) : (hover ? brighten(LEAF, 20) : IVORY);
            Color rowEdge = doneToday ? rgb(0x1B5E20) : COCOA;
            DrawRectangleRounded(Rectangle{r.x, r.y + 5, r.width, r.height}, 0.18f, 10, COCOA);
            DrawRectangleRounded(r, 0.18f, 10, rowFill);
            DrawRectangleRoundedLinesEx(r, 0.18f, 10, doneToday ? 4.0f : 3.0f, rowEdge);
            std::string line = "#" + std::to_string(shown[k]) + "  " + h->getName() + "  (" + h->getCategory() + ")";
            std::string stats = "streak " + std::to_string(h->getStreak()) + "   " +
                                std::to_string(h->calculatePoints()) + " pts   " + h->getBadge();
            drawTextAt(assets_, false, line, Vector2{r.x + 14, r.y + 10}, 21, ESPRESSO);
            drawTextAt(assets_, false, stats, Vector2{r.x + 360, r.y + 12}, 18, COCOA);
            if (doneToday) {
                Rectangle badge{r.x + r.width - 124, r.y + 8, 112, 30};
                DrawRectangleRounded(badge, 0.5f, 8, rgb(0x1B5E20));
                DrawLineEx(Vector2{badge.x + 10, badge.y + 16}, Vector2{badge.x + 15, badge.y + 21}, 3.0f, IVORY);
                DrawLineEx(Vector2{badge.x + 15, badge.y + 21}, Vector2{badge.x + 24, badge.y + 10}, 3.0f, IVORY);
                drawTextAt(assets_, false, "[DONE]", Vector2{badge.x + 32, badge.y + 4}, 18, IVORY);
            }
            if (clicked(r)) tapHabit(shown[k]);
        }
        if (shown.size() > 8)
            drawTextAt(assets_, false, "Showing 8 of " + std::to_string(shown.size()) + " habits.",
                       Vector2{120, (float)(top + 8 * 56)}, 18, IVORY);

        if (button(assets_, Rectangle{60, 578, 200, 52}, "Back", CREAM, ESPRESSO, 22)) goTo(Screen::Hub);
    }

    void tapHabit(int number) {
        if (mode_ == 5) {
            std::string msg;
            if (safe([&] { msg = tracker_.markHabitDone(number); })) {
                setBanner("ok", stripBadge(msg));
                goTo(Screen::Hub);
            }
        } else if (mode_ == 8) {
            std::string msg;
            if (safe([&] { msg = tracker_.deleteHabit(number); })) {
                setBanner("warn", msg);
                goTo(Screen::Hub);
            }
        } else if (mode_ == 12) {
            selectedHabit_ = number;
            reminderField_.text.clear();
            reminderMsg_.clear();
            activeField_ = 4;
            goTo(Screen::Reminder);
        }
    }

    // The badge line is shown in its own box, so the top banner keeps only the main message
    static std::string stripBadge(const std::string& msg) {
        size_t p = msg.find("\nBadge unlocked");
        return p == std::string::npos ? msg : msg.substr(0, p);
    }

    // ---------- Reminder for tomorrow (option 12) ----------
    void drawReminder() {
        drawCentered(assets_, true, "Reminder for tomorrow", Rectangle{0, 40, W, 50}, 40, IVORY);
        Rectangle card{160, 130, 680, 200};
        drawCard(card, CREAM);
        std::string habitName = (selectedHabit_ >= 1 && selectedHabit_ <= (int)tracker_.habits().size())
                              ? tracker_.habits()[selectedHabit_ - 1]->getName() : "habit";
        drawTextAt(assets_, false, "For: " + habitName, Vector2{card.x + 20, card.y + 16}, 26, ESPRESSO);
        Rectangle box{card.x + 20, card.y + 70, card.width - 40, 52};
        if (clicked(box)) activeField_ = 4;
        typeInto(reminderField_, activeField_ == 4);
        drawField(assets_, box, reminderField_, activeField_ == 4, "e.g. Read 10 pages after Fajr");
        drawTextAt(assets_, false, "Goes live tomorrow. Only Smart habits take reminders.",
                   Vector2{card.x + 20, card.y + 140}, 18, COCOA);

        // Error stays on this screen, so the user can fix the text right away
        if (!reminderMsg_.empty()) {
            Rectangle err{160, 344, 680, 52};
            drawCard(err, rgb(0xFFE0D6));
            DrawRectangleRoundedLinesEx(err, 0.18f, 10, 3.0f, CORAL);
            drawCentered(assets_, false, reminderMsg_, err, 20, ESPRESSO);
        }

        if (button(assets_, Rectangle{300, 412, 400, 60}, "Save reminder", GOLD_A, ESPRESSO, 26)) {
            if (reminderField_.text.empty()) {
                reminderMsg_ = "Please type the reminder text first (example: Read 10 pages after Fajr).";
                activeField_ = 4;
            } else {
                std::string msg;
                if (safe([&] { msg = tracker_.setReminderForTomorrow(selectedHabit_, reminderField_.text); })) {
                    reminderMsg_.clear();
                    setBanner("ok", msg);
                    goTo(Screen::Hub);
                } else {
                    // e.g. a Daily habit was picked: show the reason here, stay on this screen
                    reminderMsg_ = banner_;
                }
            }
        }
        if (button(assets_, Rectangle{60, 578, 200, 52}, "Back", CREAM, ESPRESSO, 22)) goTo(Screen::Hub);
    }

    // ---------- Weekly rank (option 9) ----------
    void drawReport() {
        drawCentered(assets_, true, "Weekly Rank Report", Rectangle{0, 26, W, 50}, 40, IVORY);
        std::vector<Habit*> ranked = tracker_.habits();
        std::sort(ranked.begin(), ranked.end(), [](Habit* a, Habit* b) { return *b < *a; });
        Rectangle panel{80, 100, 560, 430};
        drawCard(panel, CREAM);
        if (ranked.empty()) {
            drawCentered(assets_, false, "No habits to rank yet. Add one from the hub.", panel, 24, ESPRESSO);
        }
        for (size_t i = 0; i < ranked.size() && i < 6; i++) {
            Rectangle r{panel.x + 20, panel.y + 20 + i * 66.0f, panel.width - 40, 54};
            drawCard(r, i == 0 ? GOLD_A : i == 1 ? SKY : i == 2 ? PEACH : IVORY);
            std::string rank = "#" + std::to_string(i + 1);
            drawTextAt(assets_, true, rank, Vector2{r.x + 14, r.y + 10}, 28, COCOA);
            drawTextAt(assets_, false, ranked[i]->getName(), Vector2{r.x + 90, r.y + 8}, 22, ESPRESSO);
            drawTextAt(assets_, false, std::to_string(ranked[i]->calculatePoints()) + " pts  " + ranked[i]->getBadge(),
                       Vector2{r.x + 90, r.y + 30}, 16, COCOA);
        }
        drawMascot(assets_, assets_.summary, Pose::Trophy, 770, 300, 1.1f);
        int top = ranked.empty() ? 0 : ranked[0]->calculatePoints();
        drawCentered(assets_, false, "Top points: " + std::to_string(top), Rectangle{620, 372, 300, 30}, 22, IVORY);
        if (button(assets_, Rectangle{60, 578, 200, 52}, "Back", CREAM, ESPRESSO, 22)) goTo(Screen::Hub);
    }

    // ---------- My coupons (option 10) ----------
    void drawCoupons() {
        drawCentered(assets_, true, "My Coupons", Rectangle{0, 26, W, 50}, 40, IVORY);
        Rectangle panel{80, 100, 840, 300};
        drawCard(panel, CREAM);
        const auto& coupons = tracker_.coupons();
        if (coupons.empty()) {
            drawCentered(assets_, false, "No coupons yet. Unlock Bronze at 50 points to get your first one.",
                         panel, 24, ESPRESSO);
        }
        for (size_t i = 0; i < coupons.size() && i < 6; i++) {
            Rectangle r{panel.x + 20, panel.y + 20 + i * 44.0f, panel.width - 40, 36};
            drawCard(r, GOLD_A);
            std::string line = coupons[i]->getCode() + "   " + coupons[i]->getStore() + "   " +
                               std::to_string(coupons[i]->getDiscount()) + "% off";
            drawTextAt(assets_, false, line, Vector2{r.x + 14, r.y + 6}, 20, ESPRESSO);

            // Copy button: copies only the coupon code to the clipboard
            Rectangle copyBtn{r.x + r.width - 96, r.y + 4, 84, 28};
            bool hover = CheckCollisionPointRec(GetMousePosition(), copyBtn);
            drawCard(copyBtn, hover ? brighten(MINT, 20) : MINT);
            drawCentered(assets_, false, "Copy", copyBtn, 16, ESPRESSO);
            if (clicked(copyBtn)) {
                SetClipboardText(coupons[i]->getCode().c_str());
                copiedRow_ = (int)i;
                copiedUntil_ = GetTime() + 2.0;
            }
            if (copiedRow_ == (int)i && GetTime() < copiedUntil_)
                drawTextAt(assets_, false, "Copied!", Vector2{copyBtn.x - 86, r.y + 8}, 18, rgb(0x1B5E20));
        }
        Rectangle hints{80, 420, 840, 120};
        drawCard(hints, LILAC);
        drawTextAt(assets_, false, "How close you are to the next coupon:", Vector2{hints.x + 16, hints.y + 10}, 20, ESPRESSO);
        float y = hints.y + 40;
        for (const std::string& h : tracker_.couponHints()) {
            if (y > hints.y + 100) break;
            drawTextAt(assets_, false, h, Vector2{hints.x + 16, y}, 18, ESPRESSO);
            y += 24;
        }
        if (button(assets_, Rectangle{60, 578, 200, 52}, "Back", CREAM, ESPRESSO, 22)) goTo(Screen::Hub);
    }

    // ---------- Freeze check (6) and Categories (11) ----------
    void drawInfo() {
        bool freezeScreen = (mode_ == 6);
        drawCentered(assets_, true, freezeScreen ? "Streak Freeze" : "Habits by category",
                     Rectangle{0, 40, W, 50}, 40, IVORY);
        Rectangle panel{160, 130, 680, 300};
        drawCard(panel, CREAM);
        if (freezeScreen) {
            std::string l1 = "Freezes left: " + std::to_string(tracker_.freezesLeft());
            std::string l2 = tracker_.freezeAllowed()
                ? "You can use one now (1 per 7 days)."
                : "Next freeze is on day " + std::to_string(tracker_.nextFreezeDay()) + ".";
            drawTextAt(assets_, true, l1, Vector2{panel.x + 30, panel.y + 40}, 34, ESPRESSO);
            drawTextAt(assets_, false, l2, Vector2{panel.x + 30, panel.y + 100}, 22, ESPRESSO);
            drawTextAt(assets_, false, "A freeze is used when a day is missed (option 13, Next Day).",
                       Vector2{panel.x + 30, panel.y + 150}, 19, COCOA);
        } else {
            float y = panel.y + 30;
            if (tracker_.habits().empty()) drawTextAt(assets_, false, "No habits yet.", Vector2{panel.x + 30, y}, 24, ESPRESSO);
            for (const auto& pair : tracker_.categoryCounts()) {
                drawTextAt(assets_, false, pair.first + ":  " + std::to_string(pair.second) + " habit(s)",
                           Vector2{panel.x + 30, y}, 24, ESPRESSO);
                y += 40;
            }
        }
        if (button(assets_, Rectangle{60, 578, 200, 52}, "Back", CREAM, ESPRESSO, 22)) goTo(Screen::Hub);
    }

    // ---------- Next day (13) and missed habits ----------
    void nextDay() {
        std::vector<int> missed;
        if (!safe([&] { missed = tracker_.nextDay(); })) return;
        if (missed.empty()) {
            setBanner("ok", "Day " + std::to_string(tracker_.today()) + " is here. Fresh start, no cap.");
            goTo(Screen::Hub);
            openReminderIfAny();
            return;
        }
        missed_ = missed;
        missedPos_ = 0;
        missedResult_.clear();
        setBanner("warn", "Day " + std::to_string(tracker_.today()) + ". Some habits were missed yesterday.");
        goTo(Screen::Missed);
    }

    void drawMissed() {
        if (missedPos_ >= missed_.size()) {
            goTo(Screen::Hub);
            return;
        }
        int n = missed_[missedPos_];
        std::string name = (n >= 1 && n <= (int)tracker_.habits().size())
                           ? tracker_.habits()[n - 1]->getName() : "habit";
        drawCentered(assets_, true, "You missed yesterday: " + name, Rectangle{0, 60, W, 50}, 36, IVORY);
        drawBanner(Rectangle{160, 130, 680, 70}, true);

        Rectangle card{160, 220, 680, 250};
        drawCard(card, CREAM);

        if (missedResult_.empty()) {
            // Step 1: the user decides
            drawTextAt(assets_, false, "Use a Streak Freeze to keep the streak, or let it drop to 0.",
                       Vector2{card.x + 30, card.y + 26}, 22, ESPRESSO);
            drawTextAt(assets_, false, "Freezes left: " + std::to_string(tracker_.freezesLeft()),
                       Vector2{card.x + 30, card.y + 66}, 22, COCOA);
            if (!tracker_.freezeAllowed())
                drawTextAt(assets_, false, "Freeze not available (1 per 7 days). Next one: day " +
                           std::to_string(tracker_.nextFreezeDay()),
                           Vector2{card.x + 30, card.y + 100}, 19, CORAL);

            if (button(assets_, Rectangle{190, 380, 300, 74}, "Use Freeze", MINT, ESPRESSO, 26)) {
                std::string msg;
                if (safe([&] { msg = tracker_.checkStreakFreeze(n); })) {
                    missedResult_ = msg;
                } else {
                    // no freeze possible: the streak breaks, and the reason is shown
                    std::string reason = banner_;
                    std::string dropMsg;
                    safe([&] { dropMsg = tracker_.breakStreak(n); });
                    missedResult_ = reason + "\n" + dropMsg;
                }
                setBanner(missedResult_.find("Freeze used") != std::string::npos ? "ok" : "warn", missedResult_);
            }
            if (button(assets_, Rectangle{510, 380, 300, 74}, "Let it drop", CORAL, IVORY, 26)) {
                std::string msg;
                if (safe([&] { msg = tracker_.breakStreak(n); })) missedResult_ = msg;
                setBanner("warn", msg);
            }
        } else {
            // Step 2: the consequence is shown on this same screen, then Continue
            drawTextAt(assets_, true, "Result", Vector2{card.x + 30, card.y + 24}, 30, COCOA);
            auto lines = wrapText(assets_, missedResult_, 22, card.width - 60);
            float y = card.y + 72;
            for (const std::string& line : lines) {
                drawTextAt(assets_, false, line, Vector2{card.x + 30, y}, 22, ESPRESSO);
                y += 30;
            }
            if (button(assets_, Rectangle{300, 380, 360, 74}, "Continue", GOLD_A, ESPRESSO, 26)) {
                missedPos_++;
                missedResult_.clear();
                if (missedPos_ >= missed_.size()) {
                    setBanner("ok", "All missed habits handled. Keep going, bestie!");
                    goTo(Screen::Hub);
                    openReminderIfAny();
                }
            }
        }
    }

    // ---------- Claim: used by the hub and by the summary ----------
    void claimRewards() {
        size_t total = tracker_.coupons().size();
        if (total == 0) {
            setBanner("warn", "No reward yet. Earn a Bronze badge (50 points) to unlock a coupon.");
            return;
        }
        if (total <= claimed_) {
            setBanner("ok", "All your rewards are already claimed.");
            return;
        }
        claimed_ = total;   // coupons stay in the tracker and in the data file
        setBanner("ok", "Rewards Claimed! Your coupons and points are saved!");
    }

    // ---------- Summary (14) ----------
    void drawSummary() {
        drawCentered(assets_, true, "Final Summary", Rectangle{0, 18, W, 50}, 44, IVORY);
        drawBanner(Rectangle{120, 78, 760, 56}, true);

        Rectangle card{120, 150, 760, 340};
        drawCard(card, CREAM);
        drawMascot(assets_, assets_.summary, Pose::Trophy, 250, 320, 1.0f);

        float x = 400, y = 180;
        auto row = [&](const std::string& label, const std::string& value) {
            drawTextAt(assets_, false, label, Vector2{x, y}, 24, ESPRESSO);
            drawTextAt(assets_, true, value, Vector2{x + 220, y - 2}, 26, COCOA);
            y += 44;
        };
        row("Name:", tracker_.user().getName());
        row("Day:", std::to_string(tracker_.today()));
        row("Habits:", std::to_string(tracker_.habits().size()));
        row("Total points:", std::to_string(totalPoints()));
        row("Coupons:", std::to_string(tracker_.coupons().size()));
        row("Freezes left:", std::to_string(tracker_.freezesLeft()));

        if (button(assets_, Rectangle{120, 508, 240, 58}, "Claim Rewards", rgb(0xF39C12), ESPRESSO, 24)) claimRewards();
        if (button(assets_, Rectangle{380, 508, 240, 58}, "Back to Hub", rgb(0x2ECC71), ESPRESSO, 24)) goTo(Screen::Hub);
        if (button(assets_, Rectangle{640, 508, 240, 58}, "Save & Exit", rgb(0xE74C3C), IVORY, 24)) {
            saveQuietly();
            running_ = false;
        }
    }
};

inline int runGui() {
    GuiApp app;
    return app.run();
}

}  // namespace gui

#endif
