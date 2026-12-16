#include "Gui.h"

static const char* FONT_FILES[3] = {
    "assets/GrenzeGotisch-Bold.ttf", "assets/AlegreyaSans-Medium.ttf", "assets/AlegreyaSans-ExtraBold.ttf"
};

static Color shade(Color c, float amount) { return ColorBrightness(c, amount); }

Ui::Ui() : fontCount(0), scale(1), offsetX(0), offsetY(0), mouse(), active(true), clipping(false), clip(),
dragging(nullptr), focus(nullptr), focusSeen(false), previousField(nullptr), focusNext(false), tabUsed(false), wantHand(false), wantBeam(false) {
}

void Ui::freeFonts() {
    for (int i = 0; i < fontCount; i++) UnloadFont(fonts[i].font);
    fontCount = 0;
}

void Ui::unload() { freeFonts(); }

// Letters are loaded at the exact size they appear on screen, so they stay sharp
const Font& Ui::fontFor(Face face, float size) {
    int pixels = max(8, (int)(size * 1.14f * scale + 0.5f));
    for (int i = 0; i < fontCount; i++) {
        if (fonts[i].face == face && fonts[i].pixels == pixels) return fonts[i].font;
    }
    if (fontCount == MAX_FONTS) return fonts[MAX_FONTS - 1].font;
    int slot = fontCount++;
    fonts[slot].font = LoadFontEx(FONT_FILES[face], pixels, nullptr, 0);
    fonts[slot].font.glyphs[GetGlyphIndex(fonts[slot].font, ' ')].advanceX = (int)(pixels * 0.23f + 0.5f); // clearer gaps between words
    SetTextureFilter(fonts[slot].font.texture, TEXTURE_FILTER_BILINEAR);
    fonts[slot].face = face;
    fonts[slot].pixels = pixels;
    return fonts[slot].font;
}

void Ui::beginFrame() {
    float sw = (float)GetScreenWidth(), sh = (float)GetScreenHeight();
    float newScale = min(sw / W, sh / H);
    if (newScale <= 0) newScale = 1;
    if (newScale != scale) {
        freeFonts();
        scale = newScale;
    }
    offsetX = (float)(int)((sw - W * scale) / 2);
    offsetY = (float)(int)((sh - H * scale) / 2);
    Vector2 m = GetMousePosition();
    mouse.x = (m.x - offsetX) / scale;
    mouse.y = (m.y - offsetY) / scale;

    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) dragging = nullptr;
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) focus = nullptr; // a field sets it again if it was clicked
    active = true;
    wantHand = wantBeam = false;
    focusSeen = tabUsed = false;
    previousField = nullptr;

    BeginDrawing();
    ClearBackground(INK);
    Camera2D camera = {};
    camera.offset.x = offsetX;
    camera.offset.y = offsetY;
    camera.zoom = scale;
    BeginMode2D(camera);
}

void Ui::endFrame() {
    EndMode2D();
    EndDrawing();
    if (!focusSeen) focus = nullptr;
    SetMouseCursor(wantBeam ? MOUSE_CURSOR_IBEAM : wantHand ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
}

bool Ui::hover(Rectangle r) const {
    if (!active || (clipping && !CheckCollisionPointRec(mouse, clip))) return false;
    return CheckCollisionPointRec(mouse, r);
}

bool Ui::clicked(Rectangle r) {
    if (!hover(r)) return false;
    wantHand = true;
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void Ui::beginClip(Rectangle r) {
    clipping = true;
    clip = r;
    BeginScissorMode((int)(r.x * scale + offsetX), (int)(r.y * scale + offsetY), (int)(r.width * scale), (int)(r.height * scale));
}

void Ui::endClip() {
    clipping = false;
    EndScissorMode();
}

// ------------------------------ Text ------------------------------

float Ui::textWidth(const string& s, float size, Face face) {
    const Font& f = fontFor(face, size);
    return MeasureTextEx(f, s.c_str(), (float)f.baseSize, 0).x / scale;
}

void Ui::text(const string& s, float x, float y, float size, Color c, Face face) {
    const Font& f = fontFor(face, size);
    Vector2 at = { (float)(int)(x * scale + 0.5f) / scale, (float)(int)((y - size * 0.07f) * scale + 0.5f) / scale };
    DrawTextEx(f, s.c_str(), at, f.baseSize / scale, 0, c);
}

void Ui::textCenter(const string& s, float cx, float y, float size, Color c, Face face) {
    text(s, cx - textWidth(s, size, face) / 2, y, size, c, face);
}

void Ui::textRight(const string& s, float right, float y, float size, Color c, Face face) {
    text(s, right - textWidth(s, size, face), y, size, c, face);
}

// Breaks text into lines that fit the width. Very long words are cut.
float Ui::paragraph(const string& s, float x, float y, float width, float size, Color c, bool draw) {
    float lineHeight = size * 1.25f, top = y;
    string line;
    size_t i = 0;
    while (i <= s.length()) {
        size_t end = i;
        while (end < s.length() && s[end] != ' ' && s[end] != '\n') end++;
        string word = s.substr(i, end - i);
        string longer = line.empty() ? word : line + " " + word;
        if (textWidth(longer, size) > width && !line.empty()) {
            if (draw) text(line, x, y, size, c);
            y += lineHeight;
            longer = word;
        }
        while (textWidth(longer, size) > width && longer.length() > 1) {
            size_t fit = 1;
            while (fit < longer.length() && textWidth(longer.substr(0, fit + 1), size) <= width) fit++;
            if (draw) text(longer.substr(0, fit), x, y, size, c);
            y += lineHeight;
            longer = longer.substr(fit);
        }
        line = longer;
        if (end >= s.length() || s[end] == '\n') {
            if (draw) text(line, x, y, size, c);
            y += lineHeight;
            line = "";
        }
        i = end + 1;
    }
    return y - top;
}

// ------------------------------ Boxes and controls ------------------------------

void Ui::box(Rectangle r, Color c, float radius) {
    DrawRectangleRounded(r, 2 * radius / min(r.width, r.height), 8, c);
}

void Ui::frame(Rectangle r, Color c, float radius, float thick) {
    DrawRectangleRoundedLinesEx(r, 2 * radius / min(r.width, r.height), 8, thick, c);
}

bool Ui::button(Rectangle r, const string& label, Style style, bool enabled) {
    Color back = style == PRIMARY ? OR_GOLD : style == DANGER ? GULES : RAISED;
    Color fore = style == PRIMARY ? INK : TEXT;
    bool over = enabled && hover(r);
    bool hit = enabled && clicked(r);
    if (!enabled) {
        back = Color{ 36, 49, 78, 255 };
        fore = Color{ 128, 141, 170, 255 };
    }
    else if (over) back = shade(back, IsMouseButtonDown(MOUSE_BUTTON_LEFT) ? -0.12f : 0.14f);
    box(r, back);
    if (style == NORMAL && enabled) frame(r, over ? MUTED : EDGE);
    float size = min(19.0f, r.height * 0.5f);
    textCenter(label, r.x + r.width / 2, r.y + (r.height - size) / 2 - 1, size, fore, BOLD);
    return hit;
}

bool Ui::choice(Rectangle r, const string labels[], int n, int& selected) {
    bool changed = false;
    float w = r.width / n;
    box(r, INK);
    frame(r, EDGE);
    for (int i = 0; i < n; i++) {
        Rectangle cell = { r.x + i * w + 3, r.y + 3, w - 6, r.height - 6 };
        if (i == selected) box(cell, TEXT, 4);
        else if (hover(cell)) box(cell, RAISED, 4);
        if (clicked(cell) && i != selected) { selected = i; changed = true; }
        textCenter(labels[i], cell.x + cell.width / 2, cell.y + (cell.height - 17) / 2 - 1, 17, i == selected ? INK : MUTED, BOLD);
    }
    return changed;
}

bool Ui::toggle(float x, float y, const string& label, bool& value) {
    Rectangle hit = { x, y, 56 + textWidth(label, 18), 26 };
    bool changed = clicked(hit);
    if (changed) value = !value;
    Rectangle track = { x, y + 1, 44, 24 };
    box(track, value ? OR_GOLD : INK, 12);
    frame(track, value ? OR_GOLD : EDGE, 12);
    DrawCircleV(Vector2{ value ? x + 32 : x + 12, y + 13 }, 8, value ? INK : MUTED);
    text(label, x + 56, y + 3, 18);
    return changed;
}

void Ui::slider(float x, float y, float w, const string& label, int& value, int lo, int hi, int step, const string& unit) {
    if (hi < lo) hi = lo;
    value = max(lo, min(hi, value));
    text(label, x, y, 17, MUTED);
    textRight(to_string(value) + unit, x + w, y - 2, 20, TEXT, BOLD);

    Rectangle minus = { x, y + 23, 26, 26 }, plus = { x + w - 26, y + 23, 26, 26 };
    float trackX = x + 42, trackW = w - 84, midY = y + 36;
    Rectangle grab = { trackX - 8, y + 22, trackW + 16, 28 };
    if (clicked(minus)) value = max(lo, value - step);
    if (clicked(plus)) value = min(hi, value + step);
    if (clicked(grab)) dragging = &value;
    if (dragging == &value && hi > lo) {
        float t = max(0.0f, min(1.0f, (mouse.x - trackX) / trackW));
        int raw = lo + (int)(t * (hi - lo) + 0.5f);
        value = t >= 1 ? hi : min(hi, lo + (raw - lo + step / 2) / step * step);
        wantHand = true;
    }
    box(minus, hover(minus) ? EDGE : RAISED, 5);
    box(plus, hover(plus) ? EDGE : RAISED, 5);
    DrawRectangleRec(Rectangle{ minus.x + 7, midY - 1, 12, 2 }, TEXT);
    DrawRectangleRec(Rectangle{ plus.x + 7, midY - 1, 12, 2 }, TEXT);
    DrawRectangleRec(Rectangle{ plus.x + 12, midY - 6, 2, 12 }, TEXT);

    float t = hi > lo ? (float)(value - lo) / (hi - lo) : 0;
    box(Rectangle{ trackX, midY - 3, trackW, 6 }, INK, 3);
    if (t > 0.02f) box(Rectangle{ trackX, midY - 3, trackW * t, 6 }, OR_GOLD, 3);
    DrawCircleV(Vector2{ trackX + trackW * t, midY }, dragging == &value || hover(grab) ? 10.0f : 8.0f, TEXT);
}

void Ui::field(Rectangle r, string& value, int maxLength, const string& hint, bool multiline) {
    if (hover(r)) {
        wantBeam = true;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) focus = &value;
    }
    if (focusNext && active) { focus = &value; focusNext = false; }
    bool focused = focus == &value && active;
    if (focused) {
        focusSeen = true;
        for (int ch = GetCharPressed(); ch > 0; ch = GetCharPressed()) {
            if (ch >= 32 && ch < 127 && (int)value.length() < maxLength) value += (char)ch;
        }
        if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !value.empty()) value.pop_back();
        if (IsKeyPressed(KEY_TAB) && !tabUsed) {
            tabUsed = true;
            if (IsKeyDown(KEY_LEFT_SHIFT)) { if (previousField) focus = previousField; }
            else focusNext = true;
        }
    }
    previousField = &value;
    box(r, INK);
    frame(r, focused ? OR_GOLD : EDGE);
    bool caret = focused && (int)(GetTime() * 2) % 2 == 0;
    float y = multiline ? r.y + 9 : r.y + (r.height - 18) / 2 - 1;
    if (value.empty()) text(hint, r.x + 12, y, 18, Color{ 134, 148, 180, 255 });
    if (multiline) {
        // a space in place of the caret keeps the line breaks still while it blinks
        if (!value.empty() || caret) paragraph(value + (caret ? "|" : ""), r.x + 12, y, r.width - 24, 18);
    }
    else {
        text(value, r.x + 12, y, 18);
        if (caret) DrawRectangleRec(Rectangle{ r.x + 13 + textWidth(value, 18), y, 2, 19 }, OR_GOLD);
    }
}

void Ui::meter(float x, float y, float w, const string& label, int value, int maximum, Color c) {
    text(label, x, y, 17, MUTED);
    textRight(to_string(value), x + w, y - 2, 20, TEXT, BOLD);
    box(Rectangle{ x, y + 24, w, 8 }, INK, 4);
    float t = max(0.0f, min(1.0f, (float)value / maximum));
    if (t > 0) box(Rectangle{ x, y + 24, max(8.0f, w * t), 8 }, c, 4);
}

// Buttons with the shield and name of every other player who is still in the game
void Ui::playerPicker(float x, float y, Game& game, int self, int& selected) {
    int others = 0;
    for (int i = 0; i < game.getNumPlayers(); i++) {
        if (i != self && game.getPlayer(i).alive) others++;
    }
    if (selected >= 0 && (selected == self || !game.getPlayer(selected).alive)) selected = -1;
    float w = 448.0f / max(2, others);
    for (int i = 0; i < game.getNumPlayers(); i++) {
        if (i == self || !game.getPlayer(i).alive) continue;
        if (selected < 0) selected = i;
        Rectangle r = { x, y, w - 8, 42 };
        if (clicked(r)) selected = i;
        box(r, i == selected ? RAISED : INK);
        frame(r, i == selected ? TEXT : EDGE, 6, i == selected ? 2.0f : 1.5f);
        drawShield(r.x + 22, r.y + 21, 24, i);
        string name = game.getPlayer(i).name;
        while (textWidth(name, 17, BOLD) > r.width - 48 && name.length() > 1) name.pop_back();
        text(name, r.x + 41, r.y + 12, 17, i == selected ? TEXT : MUTED, BOLD);
        x += w;
    }
}

void Ui::scrollBar(Rectangle view, float contentHeight, float& scroll) {
    float hidden = max(0.0f, contentHeight - view.height);
    if (hover(view)) scroll -= GetMouseWheelMove() * 40;
    scroll = max(0.0f, min(hidden, scroll));
    if (hidden <= 0) return;
    float h = max(24.0f, view.height * view.height / contentHeight);
    Rectangle bar = { view.x + view.width + 6, view.y + (view.height - h) * scroll / hidden, 6, h };
    Rectangle lane = { bar.x - 5, view.y, 16, view.height };
    if (clicked(lane)) dragging = &scroll;
    if (dragging == &scroll) scroll = max(0.0f, min(hidden, (mouse.y - view.y - h / 2) / (view.height - h) * hidden));
    box(bar, hover(lane) || dragging == &scroll ? MUTED : EDGE, 3);
}
