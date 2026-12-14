// StreakForge: entry point.
// GUI version (raylib). Layers: ui/GuiUI.h -> services/HabitTracker.h -> models/* and storage/FileStorage.h
#include "ui/GuiUI.h"

int main() {
    return gui::runGui();
}

// Console fallback (demo backup): replace the two lines above with
//   #include "ui/ConsoleUI.h"
//   int main() { ConsoleUI::run(); return 0; }
