#include "app.hpp"
#include <cstdio>

int main() {
    std::printf("\033[?25l"); // Hide cursor
    digilentui::App app;
    auto ui = app.createUI();
    app.screen().Loop(ui);
    std::printf("\033[?25h"); // Restore cursor
    return 0;
}
