#include "Gui.h"
#include <ctime>

int main() {
    srand((unsigned int)time(0));

    // The fonts are next to the source files in Visual Studio, and next to the .exe otherwise
    if (!DirectoryExists("assets")) ChangeDirectory(GetApplicationDirectory());

    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(Ui::W, Ui::H, "Stronghold");
    SetWindowMinSize(960, 540);
    SetExitKey(KEY_NULL); // Esc opens the menu instead of closing the game
    SetTargetFPS(60);

    // Use most of the screen, but keep the 16:9 shape
    int monitor = GetCurrentMonitor();
    float fit = min(GetMonitorWidth(monitor) * 0.9f / Ui::W, GetMonitorHeight(monitor) * 0.84f / Ui::H);
    if (fit > 0.5f) {
        int w = (int)(Ui::W * fit), h = (int)(Ui::H * fit);
        SetWindowSize(w, h);
        SetWindowPosition((GetMonitorWidth(monitor) - w) / 2, (GetMonitorHeight(monitor) - h) / 2);
    }
    {
        App app;
        app.run();
    }
    CloseWindow();
    return 0;
}
