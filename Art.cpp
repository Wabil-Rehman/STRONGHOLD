#include "Gui.h"
#include <cmath>

// All pictures in the game are drawn here from simple shapes, so there are no image files.

// Heraldic colours: gules (red), azure (blue), vert (green), purpure (purple)
Color playerColor(int playerId) {
    static const Color colors[4] = { { 212, 68, 52, 255 }, { 62, 136, 222, 255 }, { 58, 166, 96, 255 }, { 160, 92, 200, 255 } };
    return colors[playerId & 3];
}

static Vector2 pt(float x, float y) { return Vector2{ x, y }; }

// raylib only shows triangles whose corners run counter-clockwise, so put them in order first
void drawTriangle(Vector2 a, Vector2 b, Vector2 c, Color color) {
    float turn = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (turn > 0) DrawTriangle(a, c, b, color);
    else DrawTriangle(a, b, c, color);
}

void drawQuad(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color color) {
    drawTriangle(a, b, c, color);
    drawTriangle(a, c, d, color);
}

// ============================== Shields ==============================

// Half the width of a shield at height v (v runs from -1 at the top to 1.2 at the point)
static float shieldHalfWidth(float v) {
    if (v <= 0) return 1;
    float t = v / 1.2f;
    return sqrtf(max(0.0f, 1 - t * t * (0.35f + 0.65f * t)));
}

static void shieldShape(float cx, float cy, float u, Color c) {
    const int STEPS = 22;
    for (int i = 0; i < STEPS; i++) {
        float v1 = -1 + 2.2f * i / STEPS, v2 = -1 + 2.2f * (i + 1) / STEPS;
        float w1 = shieldHalfWidth(v1) * u, w2 = shieldHalfWidth(v2) * u;
        drawQuad(pt(cx - w1, cy + v1 * u), pt(cx + w1, cy + v1 * u), pt(cx + w2, cy + v2 * u), pt(cx - w2, cy + v2 * u), c);
    }
}

// Each player has a colour and a pattern, so shields can be told apart without colour
void drawShield(float cx, float cy, float size, int playerId) {
    float u = size / 2.2f;
    cy -= u * 0.1f;
    shieldShape(cx, cy, u * 1.16f, TEXT);
    shieldShape(cx, cy, u, playerColor(playerId));
    Color metal = playerId % 2 == 0 ? Color{ 244, 203, 104, 255 } : TEXT;
    switch (playerId) {
    case 0: // chevron
        drawQuad(pt(cx, cy - u * 0.5f), pt(cx + u, cy + u * 0.25f), pt(cx + u * 0.9f, cy + u * 0.62f), pt(cx, cy - u * 0.05f), metal);
        drawQuad(pt(cx, cy - u * 0.5f), pt(cx - u, cy + u * 0.25f), pt(cx - u * 0.9f, cy + u * 0.62f), pt(cx, cy - u * 0.05f), metal);
        break;
    case 1: // cross
        drawQuad(pt(cx - u * 0.2f, cy - u), pt(cx + u * 0.2f, cy - u), pt(cx + u * 0.2f, cy + u * 1.12f), pt(cx - u * 0.2f, cy + u * 1.12f), metal);
        drawQuad(pt(cx - u, cy - u * 0.35f), pt(cx + u, cy - u * 0.35f), pt(cx + u, cy + u * 0.05f), pt(cx - u, cy + u * 0.05f), metal);
        break;
    case 2: // three roundels
        DrawCircleV(pt(cx - u * 0.45f, cy - u * 0.42f), u * 0.27f, metal);
        DrawCircleV(pt(cx + u * 0.45f, cy - u * 0.42f), u * 0.27f, metal);
        DrawCircleV(pt(cx, cy + u * 0.42f), u * 0.27f, metal);
        break;
    default: // bend
        drawQuad(pt(cx - u, cy - u), pt(cx - u * 0.5f, cy - u), pt(cx + u * 0.86f, cy + u * 0.5f), pt(cx + u * 0.55f, cy + u * 0.86f), metal);
        drawTriangle(pt(cx - u, cy - u), pt(cx - u, cy - u * 0.5f), pt(cx + u * 0.55f, cy + u * 0.86f), metal);
        break;
    }
}

// ============================== Castles ==============================

static const Color STONE = { 206, 203, 194, 255 };
static const Color STONE_DARK = { 156, 156, 160, 255 };
static const Color DOOR = { 62, 48, 46, 255 };

static void battlements(float x, float y, float w, float s, Color c) {
    int teeth = max(2, (int)(w / (5 * s)));
    float tooth = w / (teeth * 2 - 1);
    for (int i = 0; i < teeth; i++) {
        DrawRectangleRec(Rectangle{ x + i * 2 * tooth, y - 3.5f * s, tooth, 4 * s }, c);
    }
}

static void tower(float cx, float base, float w, float h, float s, Color roof, bool withRoof) {
    float x = cx - w / 2;
    DrawEllipse((int)cx, (int)base, w / 2, w / 5, STONE_DARK);
    DrawRectangleRec(Rectangle{ x, base - h, w, h }, STONE);
    DrawRectangleRec(Rectangle{ cx + w * 0.12f, base - h, w * 0.38f, h }, STONE_DARK);
    DrawRectangleRec(Rectangle{ x - s, base - h - 2 * s, w + 2 * s, 4 * s }, STONE);
    DrawRectangleRec(Rectangle{ cx + w * 0.12f, base - h - 2 * s, w * 0.38f + s, 4 * s }, STONE_DARK);
    battlements(x - s, base - h - 2 * s, w + 2 * s, s, STONE);
    if (withRoof) {
        Vector2 tip = pt(cx, base - h - w * 1.35f), left = pt(x - 2 * s, base - h - 2 * s), right = pt(x + w + 2 * s, base - h - 2 * s);
        Vector2 middle = pt(cx + w * 0.14f, base - h - 2 * s);
        drawTriangle(tip, left, middle, roof);
        drawTriangle(tip, middle, right, ColorBrightness(roof, -0.28f));
    }
    DrawRectangleRec(Rectangle{ cx - s, base - h * 0.68f, 2 * s, 6 * s }, DOOR);
}

static void flag(float x, float y, float s, Color c, float time) {
    DrawRectangleRec(Rectangle{ x - 0.6f * s, y - 16 * s, 1.2f * s, 16 * s }, DOOR);
    const int PARTS = 6;
    for (int i = 0; i < PARTS; i++) {
        float x1 = x + i * 2.2f * s, x2 = x + (i + 1) * 2.2f * s;
        float w1 = sinf(time * 5 - i * 0.9f) * s * i * 0.22f, w2 = sinf(time * 5 - (i + 1) * 0.9f) * s * (i + 1) * 0.22f;
        drawQuad(pt(x1, y - 16 * s + w1), pt(x2, y - 16 * s + w2), pt(x2, y - 8 * s + w2), pt(x1, y - 8 * s + w1), ColorBrightness(c, i % 2 ? 0.0f : 0.1f));
    }
}

// (x, y) is the middle of the castle's base; s = 1 makes it about 70 wide.
// Higher levels add towers: 2 the front pair, 3 the back pair, 4 taller ones with flags.
void drawCastle(float x, float y, float s, Color roof, float time, int level) {
    DrawEllipse((int)(x + 4 * s), (int)(y + 4 * s), (level >= 2 ? 40 : 32) * s, 13 * s, Color{ 20, 40, 30, 70 });
    flag(x, y - 66 * s, s, roof, time);
    if (level >= 3) {
        float h = level >= 4 ? 44 * s : 34 * s;
        tower(x - 18 * s, y - 8 * s, 11 * s, h, s, roof, true);
        tower(x + 18 * s, y - 8 * s, 11 * s, h, s, roof, true);
    }
    // keep
    DrawRectangleRec(Rectangle{ x - 13 * s, y - 50 * s, 26 * s, 44 * s }, STONE);
    DrawRectangleRec(Rectangle{ x + 3 * s, y - 50 * s, 10 * s, 44 * s }, STONE_DARK);
    battlements(x - 13 * s, y - 50 * s, 26 * s, s, STONE);
    drawTriangle(pt(x, y - 68 * s), pt(x - 11 * s, y - 50 * s), pt(x + 3 * s, y - 50 * s), roof);
    drawTriangle(pt(x, y - 68 * s), pt(x + 3 * s, y - 50 * s), pt(x + 11 * s, y - 50 * s), ColorBrightness(roof, -0.28f));
    DrawRectangleRec(Rectangle{ x - 7 * s, y - 42 * s, 2.5f * s, 7 * s }, DOOR);
    DrawRectangleRec(Rectangle{ x + 4 * s, y - 42 * s, 2.5f * s, 7 * s }, DOOR);
    // front wall and gate
    DrawRectangleRec(Rectangle{ x - 28 * s, y - 18 * s, 56 * s, 22 * s }, STONE);
    battlements(x - 28 * s, y - 18 * s, 56 * s, s, STONE);
    DrawRectangleRec(Rectangle{ x - 28 * s, y - 12 * s, 56 * s, 1.5f * s }, STONE_DARK);
    DrawCircleV(pt(x, y - 6 * s), 6 * s, DOOR);
    DrawRectangleRec(Rectangle{ x - 6 * s, y - 6 * s, 12 * s, 10 * s }, DOOR);
    if (level >= 2) {
        if (level >= 4) {
            flag(x - 29 * s, y - 44 * s, s * 0.8f, OR_GOLD, time + 1);
            flag(x + 29 * s, y - 44 * s, s * 0.8f, OR_GOLD, time + 2);
        }
        tower(x - 29 * s, y + 4 * s, 14 * s, 30 * s, s, roof, true);
        tower(x + 29 * s, y + 4 * s, 14 * s, 30 * s, s, roof, true);
    }
}

// ============================== Icons ==============================

void drawIcon(Icon icon, float cx, float cy, float size, Color c) {
    float u = size / 24; // icons are designed on a 24 x 24 square
    float x = cx - 12 * u, y = cy - 12 * u;
    Color dark = ColorBrightness(c, -0.35f);
    #define P(a, b) pt(x + (a) * u, y + (b) * u)
    #define R(a, b, w, h) Rectangle{ x + (a) * u, y + (b) * u, (w) * u, (h) * u }
    switch (icon) {
    case ICON_CROWN:
        drawQuad(P(3, 8), P(8, 13), P(8, 18), P(4, 18), c);
        drawQuad(P(21, 8), P(16, 13), P(16, 18), P(20, 18), c);
        drawTriangle(P(12, 5), P(6.5f, 18), P(17.5f, 18), c);
        DrawRectangleRec(R(4, 19, 16, 2), c);
        DrawCircleV(P(3, 7), 1.8f * u, c); DrawCircleV(P(21, 7), 1.8f * u, c); DrawCircleV(P(12, 4), 1.8f * u, c);
        break;
    case ICON_PEOPLE:
        DrawCircleV(P(17, 8), 3 * u, dark); DrawRectangleRounded(R(12, 12, 10, 8), 0.7f, 6, dark);
        DrawCircleV(P(9, 7.5f), 4 * u, c); DrawRectangleRounded(R(2.5f, 12.5f, 13, 8.5f), 0.7f, 6, c);
        break;
    case ICON_SWORD:
        drawQuad(P(20.5f, 2.5f), P(21.5f, 3.5f), P(10, 16), P(8, 14), c);
        drawTriangle(P(20.5f, 2.5f), P(17.5f, 3.5f), P(8, 14), c);
        DrawLineEx(P(5.5f, 11.5f), P(12.5f, 18.5f), 2.4f * u, c);
        DrawLineEx(P(8.5f, 15.5f), P(4, 20), 2.6f * u, c);
        DrawCircleV(P(3.8f, 20.2f), 2 * u, c);
        break;
    case ICON_STORES: // barrel
        DrawRectangleRounded(R(4, 3, 16, 18), 0.4f, 8, c);
        DrawRectangleRec(R(4, 7.5f, 16, 1.8f), PANEL); DrawRectangleRec(R(4, 14.7f, 16, 1.8f), PANEL);
        break;
    case ICON_COIN:
        DrawCircleV(P(12, 12), 9.5f * u, c); DrawRing(P(12, 12), 6.6f * u, 7.8f * u, 0, 360, 32, dark);
        DrawRectangleRec(R(11, 8.5f, 2, 7), dark);
        break;
    case ICON_LETTER:
        DrawRectangleRounded(R(2, 5, 20, 14), 0.2f, 6, c);
        DrawLineEx(P(3, 7), P(12, 13.5f), 1.8f * u, PANEL); DrawLineEx(P(12, 13.5f), P(21, 7), 1.8f * u, PANEL);
        break;
    case ICON_PACT: // sealed scroll
        DrawRectangleRounded(R(4, 2, 16, 15), 0.2f, 6, c);
        DrawRectangleRec(R(7, 5.5f, 10, 1.6f), PANEL); DrawRectangleRec(R(7, 9, 7, 1.6f), PANEL);
        drawTriangle(P(12.5f, 16), P(11.5f, 23), P(16, 20), dark); drawTriangle(P(19, 16), P(20.5f, 23), P(16, 20), dark);
        DrawCircleV(P(16, 16), 4.2f * u, PANEL); DrawCircleV(P(16, 16), 3.2f * u, c);
        break;
    case ICON_TRADE: // two arrows
        DrawRectangleRec(R(3, 6.8f, 12, 2.4f), c); drawTriangle(P(14, 3), P(14, 13), P(21, 8), c);
        DrawRectangleRec(R(9, 14.8f, 12, 2.4f), dark); drawTriangle(P(10, 11), P(10, 21), P(3, 16), dark);
        break;
    case ICON_FOOD: { // wheat
        Color wheat = { 236, 190, 92, 255 };
        DrawLineEx(P(12, 23), P(12, 6), 1.6f * u, wheat);
        for (int i = 0; i < 3; i++) {
            float gy = 7.0f + i * 4.5f;
            drawQuad(P(11.5f, gy + 4), P(6, gy + 1), P(6.5f, gy - 3), P(10.5f, gy - 0.5f), wheat);
            drawQuad(P(12.5f, gy + 4), P(18, gy + 1), P(17.5f, gy - 3), P(13.5f, gy - 0.5f), ColorBrightness(wheat, -0.15f));
        }
        drawQuad(P(12, 0.5f), P(14.2f, 4), P(12, 7.5f), P(9.8f, 4), wheat);
        break;
    }
    case ICON_WOOD: { // logs
        Color bark = { 150, 98, 62, 255 }, cut = { 226, 182, 128, 255 };
        const float spots[3][2] = { { 12, 7.5f }, { 7, 16 }, { 17, 16 } };
        for (int i = 0; i < 3; i++) {
            DrawCircleV(P(spots[i][0], spots[i][1]), 5.2f * u, bark);
            DrawCircleV(P(spots[i][0], spots[i][1]), 3.7f * u, cut);
            DrawRing(P(spots[i][0], spots[i][1]), 1.3f * u, 2.1f * u, 0, 360, 20, bark);
        }
        break;
    }
    case ICON_STONE: {
        Color light = { 196, 201, 210, 255 }, mid = { 150, 157, 172, 255 };
        drawQuad(P(2, 20), P(4, 11), P(11, 6), P(13, 20), light);
        drawTriangle(P(11, 6), P(16, 10), P(13, 20), mid); drawTriangle(P(16, 10), P(17, 20), P(13, 20), mid);
        drawQuad(P(14, 20), P(16, 14), P(20, 13), P(22.5f, 20), light);
        break;
    }
    case ICON_IRON: { // ingots
        Color face = { 136, 152, 186, 255 };
        const float at[3][2] = { { 7.5f, 4 }, { 1.5f, 13 }, { 13, 13 } };
        for (int i = 0; i < 3; i++) {
            float ix = at[i][0], iy = at[i][1];
            drawQuad(P(ix + 1.8f, iy), P(ix + 7.7f, iy), P(ix + 8.4f, iy + 2.4f), P(ix + 1.1f, iy + 2.4f), ColorBrightness(face, 0.4f));
            drawQuad(P(ix + 1.1f, iy + 2.4f), P(ix + 8.4f, iy + 2.4f), P(ix + 9.5f, iy + 7.6f), P(ix, iy + 7.6f), face);
        }
        break;
    }
    }
    #undef P
    #undef R
}
