#include "Gui.h"
#include <cmath>

static Vector2 pt(float x, float y) { return Vector2{ x, y }; }

static float waveOf(float t) { return (sinf(t) + 1) / 2; }

MapView::MapView(float cx, float top, float tw) : centerX(cx), topY(top), tileW(tw), tileH(tw / 2) {}

// The grid is shown from a corner: rows run down to the left, columns down to the right
Vector2 MapView::tileCenter(int row, int col) const {
    return pt(centerX + (col - row) * tileW / 2, topY + (row + col + 1) * tileH / 2);
}

bool MapView::tileAt(Vector2 p, int& row, int& col) const {
    float a = (p.x - centerX) / tileW, b = (p.y - topY) / tileH;
    float c = b + a, r = b - a;
    if (c < 0 || r < 0 || c >= Map::MAP_SIZE || r >= Map::MAP_SIZE) return false;
    row = (int)r;
    col = (int)c;
    return true;
}

// Castles are taller than their tile, so a click on the towers counts too. Returns -1 for none.
int MapView::castleAt(Vector2 p, Map& map, int numPlayers) const {
    int found = -1;
    float s = tileW / 130, lowest = -1;
    for (int i = 0; i < numPlayers; i++) {
        if (map.getPlayerX(i) < 0) continue;
        Vector2 m = tileCenter(map.getPlayerX(i), map.getPlayerY(i));
        Rectangle body = { m.x - 36 * s, m.y - 56 * s, 72 * s, 70 * s };
        if (CheckCollisionPointRec(p, body) && m.y > lowest) { found = i; lowest = m.y; }
    }
    return found;
}

static void diamond(Vector2 c, float w, float h, Color color) {
    drawQuad(pt(c.x, c.y - h / 2), pt(c.x + w / 2, c.y), pt(c.x, c.y + h / 2), pt(c.x - w / 2, c.y), color);
}

static void diamondOutline(Vector2 c, float w, float h, float thick, Color color) {
    Vector2 p[4] = { pt(c.x, c.y - h / 2), pt(c.x + w / 2, c.y), pt(c.x, c.y + h / 2), pt(c.x - w / 2, c.y) };
    Vector2 q[4] = { pt(c.x, c.y - h / 2 + thick), pt(c.x + w / 2 - thick * 2, c.y), pt(c.x, c.y + h / 2 - thick), pt(c.x - w / 2 + thick * 2, c.y) };
    for (int i = 0; i < 4; i++) drawQuad(p[i], p[(i + 1) % 4], q[(i + 1) % 4], q[i], color);
}

void MapView::drawSea(Rectangle area, float time) const {
    Color deep = { 32, 84, 112, 255 }, shallow = { 46, 112, 134, 255 };
    DrawRectangleGradientV((int)area.x, (int)area.y, (int)area.width, (int)area.height, shallow, deep);
    for (int i = 0; i < 46; i++) { // small waves
        float x = area.x + (float)((i * 197) % (int)area.width), y = area.y + (float)((i * 131 + 40) % (int)area.height);
        float shift = sinf(time * 0.6f + i) * 8;
        Color c = { 150, 206, 214, (unsigned char)(30 + 60 * waveOf(time * 0.9f + i * 1.7f)) };
        DrawLineEx(pt(x + shift, y), pt(x + shift + 9, y - 3), 1.6f, c);
        DrawLineEx(pt(x + shift + 9, y - 3), pt(x + shift + 18, y), 1.6f, c);
    }
    // surf around the island
    float size = (float)Map::MAP_SIZE, breathe = 6 * waveOf(time * 1.1f);
    Vector2 mid = pt(centerX, topY + size * tileH / 2 + tileW * 0.17f);
    diamond(mid, size * tileW + 74 + breathe * 2, size * tileH + 37 + breathe, Color{ 110, 190, 196, 50 });
    diamond(mid, size * tileW + 34 + breathe, size * tileH + 17 + breathe / 2, Color{ 176, 226, 220, 90 });
}

void MapView::drawTile(int row, int col, int owner, float) const {
    Vector2 c = tileCenter(row, col);
    Color grass = (row + col) % 2 == 0 ? Color{ 126, 178, 92, 255 } : Color{ 114, 168, 86, 255 };
    diamond(c, tileW + 0.6f, tileH + 0.6f, grass);
    if (owner >= 0) {
        Color tint = playerColor(owner);
        diamond(c, tileW - 6, tileH - 3, Fade(tint, 0.34f));
        diamondOutline(c, tileW - 6, tileH - 3, 3.5f, tint);
    }
}

static void pine(float x, float y, float s) {
    DrawEllipse((int)(x + 3 * s), (int)y, 8 * s, 3 * s, Color{ 30, 60, 40, 70 });
    DrawRectangleRec(Rectangle{ x - 1.5f * s, y - 5 * s, 3 * s, 5 * s }, Color{ 104, 74, 52, 255 });
    for (int i = 0; i < 3; i++) {
        float w = (9.0f - i * 2) * s, base = y - (4 + i * 7) * s;
        drawTriangle(pt(x, base - 12 * s), pt(x - w, base), pt(x + w * 0.15f, base), Color{ 58, 122, 74, 255 });
        drawTriangle(pt(x, base - 12 * s), pt(x + w * 0.15f, base), pt(x + w, base), Color{ 42, 96, 62, 255 });
    }
}

static void oak(float x, float y, float s) {
    DrawEllipse((int)(x + 3 * s), (int)y, 9 * s, 3 * s, Color{ 30, 60, 40, 70 });
    DrawRectangleRec(Rectangle{ x - 1.5f * s, y - 8 * s, 3 * s, 8 * s }, Color{ 104, 74, 52, 255 });
    DrawCircleV(pt(x + 2 * s, y - 13 * s), 8 * s, Color{ 62, 126, 62, 255 });
    DrawCircleV(pt(x - 2 * s, y - 15 * s), 7 * s, Color{ 86, 152, 74, 255 });
}

static void mountain(float x, float y, float w, float h) {
    Vector2 tip = pt(x, y - h);
    drawTriangle(tip, pt(x - w, y), pt(x + w * 0.25f, y + w * 0.16f), Color{ 170, 172, 176, 255 });
    drawTriangle(tip, pt(x + w * 0.25f, y + w * 0.16f), pt(x + w, y), Color{ 122, 128, 144, 255 });
    drawTriangle(tip, pt(x - w * 0.34f, y - h * 0.66f), pt(x + w * 0.085f, y - h * 0.6f), Color{ 246, 246, 244, 255 });
    drawTriangle(tip, pt(x + w * 0.085f, y - h * 0.6f), pt(x + w * 0.34f, y - h * 0.66f), Color{ 214, 220, 230, 255 });
}

void MapView::drawScenery(int row, int col, float time) const {
    Vector2 c = tileCenter(row, col);
    float s = tileW / 140;
    switch (Map::getTerrain(row, col)) {
    case MOUNTAINS:
        mountain(c.x - 16 * s, c.y - 4 * s, 24 * s, 42 * s);
        mountain(c.x + 16 * s, c.y + 4 * s, 28 * s, 50 * s);
        break;
    case PINES:
        pine(c.x - 8 * s, c.y - 12 * s, s); pine(c.x + 22 * s, c.y - 6 * s, s * 0.9f); pine(c.x - 32 * s, c.y + 2 * s, s * 0.9f);
        pine(c.x + 2 * s, c.y + 8 * s, s * 1.1f); pine(c.x - 12 * s, c.y + 20 * s, s * 0.9f); pine(c.x + 26 * s, c.y + 14 * s, s * 0.8f);
        break;
    case OAKS:
        oak(c.x + 12 * s, c.y - 8 * s, s); oak(c.x - 26 * s, c.y + 3 * s, s * 1.1f); oak(c.x + 4 * s, c.y + 18 * s, s);
        break;
    case FIELDS:
        for (int i = -3; i <= 3; i++) {
            Vector2 m = pt(c.x - i * 7.5f * s, c.y + i * 3.75f * s); // middle of this strip
            Color crop = i % 2 == 0 ? Color{ 236, 202, 106, 255 } : Color{ 212, 172, 78, 255 };
            drawQuad(pt(m.x - 22 * s, m.y - 13 * s), pt(m.x + 30 * s, m.y + 13 * s), pt(m.x + 22.5f * s, m.y + 16.75f * s), pt(m.x - 29.5f * s, m.y - 9.25f * s), crop);
        }
        break;
    case LAKE:
        DrawEllipse((int)c.x, (int)c.y, 36 * s, 16 * s, Color{ 206, 196, 142, 255 });
        DrawEllipse((int)c.x, (int)c.y, 32 * s, 13 * s, Color{ 70, 146, 172, 255 });
        DrawLineEx(pt(c.x - 12 * s + 3 * sinf(time), c.y - 2 * s), pt(c.x + 2 * s + 3 * sinf(time), c.y - 2 * s), 1.6f, Color{ 190, 226, 226, 200 });
        DrawLineEx(pt(c.x + 2 * s - 3 * sinf(time), c.y + 4 * s), pt(c.x + 14 * s - 3 * sinf(time), c.y + 4 * s), 1.6f, Color{ 190, 226, 226, 200 });
        break;
    case VILLAGE:
        for (int i = 0; i < 3; i++) {
            float x = c.x + (i * 24 - 26) * s, y = c.y + (i == 1 ? 12 : -2) * s;
            DrawRectangleRec(Rectangle{ x - 7 * s, y - 9 * s, 14 * s, 9 * s }, Color{ 236, 222, 192, 255 });
            drawTriangle(pt(x, y - 19 * s), pt(x - 10 * s, y - 8 * s), pt(x + 10 * s, y - 8 * s), Color{ 160, 96, 66, 255 });
            DrawRectangleRec(Rectangle{ x - 2 * s, y - 6 * s, 4 * s, 6 * s }, Color{ 92, 66, 52, 255 });
        }
        break;
    default: // meadow
        for (int i = 0; i < 6; i++) {
            float x = c.x + (float)((i * 37 + row * 11) % 64 - 32) * s, y = c.y + (float)((i * 23 + col * 7) % 26 - 13) * s;
            DrawLineEx(pt(x, y), pt(x - 2 * s, y - 5 * s), 1.4f, Color{ 82, 136, 66, 255 });
            DrawLineEx(pt(x, y), pt(x + 2 * s, y - 5 * s), 1.4f, Color{ 82, 136, 66, 255 });
            DrawLineEx(pt(x, y), pt(x, y - 7 * s), 1.4f, Color{ 82, 136, 66, 255 });
            if (i % 2 == 0) DrawCircleV(pt(x + 7 * s, y - 2 * s), 1.6f * s, Color{ 248, 236, 170, 255 });
        }
    }
}

bool MapView::draw(Ui& ui, Rectangle area, Map& map, Player* players, int numPlayers, Game* game, int self, int& row, int& col) {
    const int N = Map::MAP_SIZE;
    float time = (float)GetTime();
    drawSea(area, time);

    // cliffs on the two sides that face us
    float cliff = tileW * 0.17f;
    Vector2 left = pt(centerX - N * tileW / 2, topY + N * tileH / 2), right = pt(centerX + N * tileW / 2, left.y), front = pt(centerX, topY + N * tileH);
    drawQuad(left, front, pt(front.x, front.y + cliff), pt(left.x, left.y + cliff), Color{ 150, 116, 82, 255 });
    drawQuad(front, right, pt(right.x, right.y + cliff), pt(front.x, front.y + cliff), Color{ 114, 86, 66, 255 });
    drawQuad(left, front, pt(front.x, front.y + 6), pt(left.x, left.y + 6), Color{ 98, 148, 74, 255 });
    drawQuad(front, right, pt(right.x, right.y + 6), pt(front.x, front.y + 6), Color{ 80, 126, 64, 255 });

    row = col = -1;
    if (game != nullptr && ui.hover(area)) {
        tileAt(ui.getMouse(), row, col);
        int castle = castleAt(ui.getMouse(), map, numPlayers);
        if (castle >= 0) {
            row = map.getPlayerX(castle);
            col = map.getPlayerY(castle);
        }
    }

    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) drawTile(r, c, map.getOwner(r, c), time);
    }
    if (self >= 0) { // where this player can go
        for (int r = 0; r < N; r++) {
            for (int c = 0; c < N; c++) {
                if (!game->canMove(self, r, c)) continue;
                Vector2 m = tileCenter(r, c);
                diamond(m, tileW - 8, tileH - 4, Fade(TEXT, r == row && c == col ? 0.45f : 0.12f + 0.12f * waveOf(time * 2.4f)));
                diamondOutline(m, tileW - 8, tileH - 4, 2.5f, TEXT);
            }
        }
    }

    // back to front, so nearer things cover farther ones
    for (int sum = 0; sum <= 2 * (N - 1); sum++) {
        for (int r = max(0, sum - N + 1); r <= min(N - 1, sum); r++) {
            int c = sum - r, castle = map.playerAt(r, c);
            if (castle >= 0 && castle < numPlayers) {
                Vector2 m = tileCenter(r, c);
                int level = players[castle].castle != nullptr ? players[castle].castle->getLevel() : 4 - castle;
                drawCastle(m.x, m.y + tileH * 0.12f, tileW / 130, playerColor(castle), time + castle, level);
            }
            else drawScenery(r, c, time);
        }
    }

    // name plates, drawn last so nothing hides them
    for (int i = 0; i < numPlayers; i++) {
        if (players[i].name.empty() || map.getPlayerX(i) < 0) continue;
        Vector2 m = tileCenter(map.getPlayerX(i), map.getPlayerY(i));
        bool canAttack = self >= 0 && game->canAttack(self, i);
        float w = ui.textWidth(players[i].name, 16, Ui::BOLD) + (canAttack ? 60 : 40), y = m.y + tileH * 0.24f;
        Rectangle plate = { m.x - w / 2, y, w, 24 };
        ui.box(plate, canAttack ? GULES : INK, 12);
        if (i == self) ui.frame(plate, OR_GOLD, 12, 2);
        drawShield(plate.x + 15, plate.y + 12, 17, i);
        ui.text(players[i].name, plate.x + 28, plate.y + 3, 16, TEXT, Ui::BOLD);
        if (canAttack) drawIcon(ICON_SWORD, plate.x + w - 17, plate.y + 12, 17, TEXT);
    }

    if (self < 0 || row < 0) return false;
    int there = map.playerAt(row, col);
    bool useful = game->canMove(self, row, col) || (there >= 0 && there != self);
    return useful && ui.clicked(area);
}
