#ifndef UNICODE
#define UNICODE
#endif
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <algorithm>
#include <cwchar>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "Games.h"

static std::vector<Entry> g_games = gameList();

// =====================================================================
//  LOOK & FEEL: neon "space" theme (every colour and size is in this block)
//  Dark navy sky with stars, cyan neon lines, blue X, red O.
// =====================================================================
constexpr COLORREF SKY_TOP   = RGB(  7,  11,  38);   // background gradient, top
constexpr COLORREF SKY_BOT   = RGB( 30,  18,  68);   // background gradient, bottom
constexpr COLORREF NAVY      = RGB(  8,  22,  52);   // button / pill base colour
constexpr COLORREF CYAN      = RGB(  0, 222, 238);   // main neon colour
constexpr COLORREF WHITE_N   = RGB(235, 245, 255);
constexpr COLORREF GREEN_N   = RGB(  0, 205, 125);
constexpr COLORREF GOLD      = RGB(255, 205,  60);
constexpr COLORREF BLUE_X    = RGB( 46, 150, 255);   // X marks / player 1
constexpr COLORREF RED_O     = RGB(236,  48,  58);   // O marks / player 2
constexpr COLORREF O_INNER   = RGB( 96, 108, 126);   // grey centre of an O
constexpr COLORREF PANEL     = RGB(  6,  14,  40);   // board backing
constexpr COLORREF CELL_EMPTY= RGB( 14,  30,  66);
constexpr COLORREF CELL_FULL = RGB( 54,  94, 120);   // a cell that has a mark
constexpr COLORREF CELL_HOVER= RGB( 24,  60, 104);
constexpr COLORREF CELL_EDGE = RGB(  0, 190, 216);
constexpr COLORREF TEXT_SOFT = RGB(150, 205, 235);   // secondary text
constexpr COLORREF TEXT_LIGHT= RGB(200, 235, 255);   // letters / numbers in cells
// the four button accents, in the same order as the reference image
constexpr COLORREF ACCENT[4] = { CYAN, WHITE_N, GREEN_N, GOLD };

constexpr int TOP    = 80;     // height of the top bar in game view
constexpr int MARGIN = 22;
constexpr int PAD    = 12;

// ---------- Window state ----------
static std::unique_ptr<IGame> g_game;      // null = we are in the menu
static std::vector<HWND> g_menu;           // everything that belongs to the menu
static HWND g_p1, g_p2, g_back, g_e1, g_e2;   // g_e1/g_e2 = the two name boxes
static HBRUSH g_editBrush;
static int g_type[2] = { 0, 0 };           // 0 = Human, 1 = Random, 2 = Smart AI
static const wchar_t* TYPE_NAME[3] = { L"Human", L"Random", L"Smart AI" };
static wchar_t g_key = 0;
static int g_hoverR = -1, g_hoverC = -1;
static bool g_tracking = false;
constexpr int ID_BACK = 1, ID_P1 = 2, ID_P2 = 3, ID_E1 = 4 /* 4 and 5 */, ID_GAME = 100;
constexpr UINT_PTR AI_TIMER = 1;

// ---------- Fonts ----------
static wchar_t g_face[LF_FACESIZE] = L"Segoe UI";
static HFONT g_fTitle, g_fSub, g_fUI, g_fSmall;
static HFONT g_cellFont;
static int g_cellFontH = 0;

static int CALLBACK foundFont(const LOGFONTW*, const TEXTMETRICW*, DWORD, LPARAM p) {
    *(bool*)p = true;
    return 0;
}
static bool hasFont(const wchar_t* name) {          // is this font installed?
    HDC dc = GetDC(nullptr);
    LOGFONTW lf = {};
    lf.lfCharSet = DEFAULT_CHARSET;
    wcsncpy(lf.lfFaceName, name, LF_FACESIZE - 1);
    bool found = false;
    EnumFontFamiliesExW(dc, &lf, foundFont, (LPARAM)&found, 0);
    ReleaseDC(nullptr, dc);
    return found;
}
static HFONT makeFont(int px, int weight) {
    return CreateFontW(-px, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                       CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, g_face);
}
static void createFonts() {
    // first installed font wins: techy ones first, safe ones last
    for (const wchar_t* f : { L"Orbitron", L"Bahnschrift", L"Segoe UI", L"Tahoma", L"Arial" })
        if (hasFont(f)) { wcsncpy(g_face, f, LF_FACESIZE - 1); break; }
    g_fTitle = makeFont(30, FW_BOLD);
    g_fSub   = makeFont(15, FW_NORMAL);
    g_fUI    = makeFont(18, FW_BOLD);
    g_fSmall = makeFont(13, FW_BOLD);
}

// ---------- Drawing helpers ----------
// Blend two colours: t = 0 gives a, t = 1 gives b
static COLORREF mix(COLORREF a, COLORREF b, double t) {
    auto m = [t](int x, int y) { return (int)(x + (y - x) * t); };
    return RGB(m(GetRValue(a), GetRValue(b)), m(GetGValue(a), GetGValue(b)), m(GetBValue(a), GetBValue(b)));
}
static COLORREF glowOf(COLORREF c) { return mix(c, SKY_BOT, 0.72); }   // dim copy used as "glow"

// Pen with round caps and joins (so X strokes and hexagon corners look soft)
static HPEN roundPen(COLORREF c, int w) {
    LOGBRUSH lb{ BS_SOLID, c, 0 };
    return ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_ROUND | PS_JOIN_ROUND,
                        std::max(1, w), &lb, 0, nullptr);
}

// Rounded rectangle. fill == CLR_INVALID means "no fill". lineW = 0 means no border.
static void roundBox(HDC dc, RECT r, int radius, COLORREF fill, COLORREF line, int lineW) {
    HBRUSH br = fill == CLR_INVALID ? (HBRUSH)GetStockObject(NULL_BRUSH) : CreateSolidBrush(fill);
    HPEN pen = lineW ? CreatePen(PS_INSIDEFRAME, lineW, line) : (HPEN)GetStockObject(NULL_PEN);
    HGDIOBJ ob = SelectObject(dc, br), op = SelectObject(dc, pen);
    int extra = lineW ? 0 : 1;
    RoundRect(dc, r.left, r.top, r.right + extra, r.bottom + extra, radius * 2, radius * 2);
    SelectObject(dc, ob);
    SelectObject(dc, op);
    if (fill != CLR_INVALID) DeleteObject(br);
    if (lineW) DeleteObject(pen);
}

// Rounded box with a neon glow: wide dim line first, thin bright line on top
static void neonBox(HDC dc, RECT r, int radius, COLORREF fill, COLORREF edge) {
    roundBox(dc, r, radius, fill, glowOf(edge), 5);
    RECT in = r; InflateRect(&in, -1, -1);
    roundBox(dc, in, radius, CLR_INVALID, edge, 2);
}

// Hexagon with pointed left and right ends (the button shape in the reference)
static void hexagon(HDC dc, RECT r, COLORREF fill, COLORREF edge) {
    InflateRect(&r, -4, -4);                                  // room for the glow
    int k = std::min(18, (int)(r.bottom - r.top) / 2), mid = (r.top + r.bottom) / 2;
    POINT p[6] = { { r.left + k, r.top }, { r.right - k, r.top }, { r.right, mid },
                   { r.right - k, r.bottom }, { r.left + k, r.bottom }, { r.left, mid } };
    HBRUSH br = CreateSolidBrush(fill);
    HPEN glow = roundPen(glowOf(edge), 6), line = roundPen(edge, 2);
    HGDIOBJ ob = SelectObject(dc, br), op = SelectObject(dc, glow);
    Polygon(dc, p, 6);                                         // fill + wide dim outline
    SelectObject(dc, GetStockObject(NULL_BRUSH));
    SelectObject(dc, line);
    Polygon(dc, p, 6);                                         // thin bright outline
    SelectObject(dc, ob);
    SelectObject(dc, op);
    DeleteObject(br); DeleteObject(glow); DeleteObject(line);
}

// X made of two thick round-capped strokes
static void drawX(HDC dc, int cx, int cy, int half, int th, COLORREF col) {
    for (int pass = 0; pass < 2; ++pass) {                     // pass 0 = glow, pass 1 = colour
        HPEN pen = roundPen(pass ? col : glowOf(col), pass ? th : th + 6);
        HGDIOBJ op = SelectObject(dc, pen);
        MoveToEx(dc, cx - half, cy - half, nullptr); LineTo(dc, cx + half, cy + half);
        MoveToEx(dc, cx - half, cy + half, nullptr); LineTo(dc, cx + half, cy - half);
        SelectObject(dc, op);
        DeleteObject(pen);
    }
}

// O = coloured ring with a grey centre (inner = CLR_INVALID leaves the centre empty)
static void drawO(HDC dc, int cx, int cy, int r, int th, COLORREF col, COLORREF inner) {
    int rr = std::max(1, r - th / 2);                          // radius of the ring's centre line
    HBRUSH in = inner == CLR_INVALID ? (HBRUSH)GetStockObject(NULL_BRUSH) : CreateSolidBrush(inner);
    HPEN glow = roundPen(glowOf(col), th + 6), ring = roundPen(col, th);
    HGDIOBJ ob = SelectObject(dc, GetStockObject(NULL_BRUSH)), op = SelectObject(dc, glow);
    Ellipse(dc, cx - rr, cy - rr, cx + rr, cy + rr);           // glow
    SelectObject(dc, in);
    SelectObject(dc, ring);
    Ellipse(dc, cx - rr, cy - rr, cx + rr, cy + rr);           // ring + centre
    SelectObject(dc, ob);
    SelectObject(dc, op);
    DeleteObject(glow); DeleteObject(ring);
    if (inner != CLR_INVALID) DeleteObject(in);
}

static void drawText(HDC dc, const std::wstring& s, RECT r, HFONT f, COLORREF col, UINT fmt) {
    HGDIOBJ old = SelectObject(dc, f);
    SetTextColor(dc, col);
    DrawTextW(dc, s.c_str(), -1, &r, fmt | DT_SINGLELINE);
    SelectObject(dc, old);
}

// Night sky: vertical gradient + stars. The star positions come from a fixed
// seed, so they are in the same place on every repaint (and behind every button).
static void drawBackdrop(HDC dc, int W, int H) {
    HGDIOBJ brush = GetStockObject(DC_BRUSH);
    SelectObject(dc, brush);
    for (int y = 0; y < H; y += 4) {                           // gradient in 4-pixel strips
        SetDCBrushColor(dc, mix(SKY_TOP, SKY_BOT, (double)y / std::max(1, H)));
        RECT strip{ 0, y, W, std::min(H, y + 4) };
        FillRect(dc, &strip, (HBRUSH)brush);
    }
    unsigned seed = 20241215;
    auto next = [&seed](unsigned mod) { seed = seed * 1103515245u + 12345u; return (seed >> 8) % mod; };
    for (int i = 0; i < 90; ++i) {
        int x = next(std::max(1, W)), y = next(std::max(1, H));
        if (i % 14 == 0) {                                     // a few big glowing "bubbles"
            int r = 5 + i % 3 * 2;
            HPEN pen = CreatePen(PS_SOLID, 1, mix(CYAN, SKY_BOT, 0.55));
            HGDIOBJ ob = SelectObject(dc, GetStockObject(NULL_BRUSH)), op = SelectObject(dc, pen);
            Ellipse(dc, x - r, y - r, x + r, y + r);
            SelectObject(dc, ob); SelectObject(dc, op);
            DeleteObject(pen);
        } else {                                               // plain stars
            int sz = (i % 5 == 0) ? 3 : 2;
            SetDCBrushColor(dc, i % 3 == 0 ? RGB(110, 225, 255) : RGB(190, 200, 245));
            RECT st{ x, y, x + sz, y + sz };
            FillRect(dc, &st, (HBRUSH)brush);
        }
    }
}

// ---------- Menu ----------
static void showMenu(HWND w, bool show) {
    for (HWND h : g_menu) ShowWindow(h, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_back, show ? SW_HIDE : SW_SHOW);
    g_hoverR = g_hoverC = -1;
    InvalidateRect(w, nullptr, TRUE);
}

static HWND makeCtl(HWND w, const wchar_t* text, int id) {
    HWND h = CreateWindowW(L"BUTTON", text, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 10, 10,
                           w, (HMENU)(INT_PTR)id, GetModuleHandleW(nullptr), nullptr);
    SendMessageW(h, WM_SETFONT, (WPARAM)g_fUI, TRUE);
    return h;
}

static void createControls(HWND w) {
    createFonts();
    // Player type buttons: each click cycles Human -> Random -> Smart AI
    g_p1 = makeCtl(w, TYPE_NAME[0], ID_P1);
    g_p2 = makeCtl(w, TYPE_NAME[0], ID_P2);
    g_menu.push_back(g_p1);
    g_menu.push_back(g_p2);
    // Name boxes (plain EDIT controls; colours come from WM_CTLCOLOREDIT)
    g_editBrush = CreateSolidBrush(CELL_EMPTY);
    HWND* edits[2] = { &g_e1, &g_e2 };
    for (int i = 0; i < 2; ++i) {
        *edits[i] = CreateWindowW(L"EDIT", i ? L"Player 2" : L"Player 1",
                                  WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 10, 10, w,
                                  (HMENU)(INT_PTR)(ID_E1 + i), GetModuleHandleW(nullptr), nullptr);
        SendMessageW(*edits[i], WM_SETFONT, (WPARAM)g_fUI, TRUE);
        SendMessageW(*edits[i], EM_LIMITTEXT, 16, 0);          // short names fit the status bar
        g_menu.push_back(*edits[i]);
    }
    for (int i = 0; i < (int)g_games.size(); ++i)
        g_menu.push_back(makeCtl(w, g_games[i].name, ID_GAME + i));
    g_back = makeCtl(w, L"Menu", ID_BACK);
    ShowWindow(g_back, SW_HIDE);
}

// Menu y positions (drawMenuArt uses the same numbers)
constexpr int PLAYER_LABEL_Y = 186, PLAYER_Y = 206, PLAYER_H = 46;
constexpr int NAME_Y = 260, NAME_H = 38;                      // the two name boxes
constexpr int BTN_Y = 316, BTN_H = 52, BTN_GAP = 10;

static void placeControls(HWND w) {
    RECT rc; GetClientRect(w, &rc);
    int cw = std::min((int)rc.right - 40, 500);
    int x = (rc.right - cw) / 2, gap = 14, col = (cw - gap) / 2;
    MoveWindow(g_p1, x, PLAYER_Y, col, PLAYER_H, TRUE);
    MoveWindow(g_p2, x + col + gap, PLAYER_Y, col, PLAYER_H, TRUE);
    MoveWindow(g_e1, x + 14, NAME_Y + 7, col - 28, 24, TRUE);            // inside the neon frames
    MoveWindow(g_e2, x + col + gap + 14, NAME_Y + 7, col - 28, 24, TRUE);
    for (int i = 0; i < (int)g_games.size(); ++i)
        MoveWindow(GetDlgItem(w, ID_GAME + i), x + (i % 2) * (col + gap),
                   BTN_Y + (i / 2) * (BTN_H + BTN_GAP), col, BTN_H, TRUE);
    MoveWindow(g_back, 12, 12, 104, 52, TRUE);                 // game view: Menu button
}

// ---------- Board geometry ----------
static void layout(HWND w, int& s, int& x0, int& y0) {
    RECT rc; GetClientRect(w, &rc);
    int availW = rc.right - 2 * (MARGIN + PAD);
    int availH = rc.bottom - TOP - MARGIN - 2 * PAD;
    s = std::max(1, std::min(availW / g_game->cols(), availH / g_game->rows()));
    x0 = (rc.right - s * g_game->cols()) / 2;
    y0 = TOP + PAD + (availH - s * g_game->rows()) / 2;
}

static bool hitCell(HWND w, int px, int py, int& r, int& c) {
    int s, x0, y0; layout(w, s, x0, y0);
    int mx = px - x0, my = py - y0;
    if (mx < 0 || my < 0) return false;
    r = my / s; c = mx / s;
    return r < g_game->rows() && c < g_game->cols() && g_game->active(r, c);
}

// Colour of a letter / number inside a cell (X and O are drawn as shapes instead)
static COLORREF inkFor(const std::wstring& t) {
    if (t.size() != 1) return TEXT_LIGHT;
    wchar_t ch = t[0];
    if (g_game->needsKey())                                    // Numerical: odd / even player
        return (ch >= L'0' && ch <= L'9') ? (((ch - L'0') % 2) ? BLUE_X : RED_O) : TEXT_LIGHT;
    if (ch == L'S') return BLUE_X;
    if (ch == L'U') return RED_O;
    return TEXT_LIGHT;
}

// ---------- Painting ----------
static void drawMenuArt(HDC dc, const RECT& rc) {
    int cx = rc.right / 2;
    drawX(dc, cx, 88, 24, 12, BLUE_X);                         // logo: X with an O on top
    drawO(dc, cx, 46, 25, 10, RED_O, CLR_INVALID);
    drawText(dc, L"BOARD GAMES", { 0, 122, rc.right, 156 }, g_fTitle, WHITE_N, DT_CENTER | DT_VCENTER);
    drawText(dc, L"choose the players, then pick a game", { 0, 156, rc.right, 178 },
             g_fSub, TEXT_SOFT, DT_CENTER | DT_VCENTER);
    int cw = std::min((int)rc.right - 40, 500), x = (rc.right - cw) / 2, gap = 14, col = (cw - gap) / 2;
    drawText(dc, L"PLAYER 1", { x + 6, PLAYER_LABEL_Y, x + col, PLAYER_Y }, g_fSmall, BLUE_X, DT_LEFT | DT_VCENTER);
    drawText(dc, L"PLAYER 2", { x + col + gap + 6, PLAYER_LABEL_Y, x + cw, PLAYER_Y }, g_fSmall, RED_O, DT_LEFT | DT_VCENTER);
    neonBox(dc, RECT{ x, NAME_Y, x + col, NAME_Y + NAME_H }, 12, CELL_EMPTY, BLUE_X);               // frames behind the name boxes
    neonBox(dc, RECT{ x + col + gap, NAME_Y, x + cw, NAME_Y + NAME_H }, 12, CELL_EMPTY, RED_O);
}

static void drawGame(HWND w, HDC dc, const RECT& rc) {
    // --- top bar: status pill with the two player badges ---
    std::wstring raw = g_game->status();
    bool over = g_game->isOver();
    int turn = over ? -1 : g_game->turn();      // 0 = first player, 1 = second
    std::wstring st = raw;
    if (g_game->needsKey() && !over)
        st += g_key ? std::wstring(L"   Typed: ") + g_key : std::wstring(L"   (type, then click)");
    RECT pill{ 128, 14, std::max(129, (int)rc.right - 16), 62 };
    neonBox(dc, pill, 24, NAVY, over ? GOLD : CYAN);
    int my = (pill.top + pill.bottom) / 2;
    int bx1 = pill.left + 30, bx2 = pill.right - 30;
    drawO(dc, bx1, my, 16, 4, BLUE_X, O_INNER);                // player 1 badge
    drawX(dc, bx1, my, 5, 3, WHITE_N);
    drawO(dc, bx2, my, 16, 4, RED_O, O_INNER);                 // player 2 badge
    drawO(dc, bx2, my, 6, 3, WHITE_N, CLR_INVALID);
    for (int i = 0; i < 2; ++i)                                // gold ring on the player whose turn it is
        if (turn == i) {
            HPEN pen = CreatePen(PS_SOLID, 2, GOLD);
            HGDIOBJ ob = SelectObject(dc, GetStockObject(NULL_BRUSH)), op = SelectObject(dc, pen);
            int bx = i ? bx2 : bx1;
            Ellipse(dc, bx - 21, my - 21, bx + 21, my + 21);
            SelectObject(dc, ob); SelectObject(dc, op);
            DeleteObject(pen);
        }
    RECT tr{ pill.left + 58, pill.top, pill.right - 58, pill.bottom };
    drawText(dc, st, tr, g_fUI, over ? GOLD : TEXT_LIGHT, DT_CENTER | DT_VCENTER | DT_END_ELLIPSIS);

    // --- board ---
    int s, x0, y0; layout(w, s, x0, y0);
    int rows = g_game->rows(), cols = g_game->cols();
    bool holes = false;                                        // Diamond / Pyramid have missing cells
    for (int r = 0; r < rows && !holes; ++r)
        for (int c = 0; c < cols; ++c)
            if (!g_game->active(r, c)) { holes = true; break; }
    if (!holes) {
        RECT panel{ x0 - PAD, y0 - PAD, x0 + s * cols + PAD, y0 + s * rows + PAD };
        neonBox(dc, panel, 14, PANEL, CYAN);
    }

    int gap = std::max(2, s / 36), radius = std::max(3, s / 14);
    int fh = std::max(10, s * 9 / 20);
    if (fh != g_cellFontH) {                                   // rebuild the font only when needed
        if (g_cellFont) DeleteObject(g_cellFont);
        g_cellFont = makeFont(fh, FW_BOLD);
        g_cellFontH = fh;
    }
    bool canHover = !over && !g_game->isAiTurn();

    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < cols; ++c) {
            if (!g_game->active(r, c)) continue;
            RECT q{ x0 + c * s + gap, y0 + r * s + gap, x0 + (c + 1) * s - gap, y0 + (r + 1) * s - gap };
            std::wstring t = g_game->cell(r, c);
            bool sel = g_game->selected(r, c);
            bool hov = canHover && r == g_hoverR && c == g_hoverC;
            COLORREF fill = !t.empty() ? CELL_FULL : hov ? CELL_HOVER : CELL_EMPTY;
            roundBox(dc, q, radius, fill, sel ? GOLD : hov ? WHITE_N : CELL_EDGE, sel ? 3 : 2);
            int cx = (q.left + q.right) / 2, cy = (q.top + q.bottom) / 2, side = q.right - q.left;
            if (t == L"X")      drawX(dc, cx, cy, side * 26 / 100, std::max(3, side / 8), BLUE_X);
            else if (t == L"O") drawO(dc, cx, cy, side * 33 / 100, std::max(3, side / 9), RED_O, O_INNER);
            else if (!t.empty()) drawText(dc, t, q, g_cellFont, inkFor(t), DT_CENTER | DT_VCENTER);
        }

    int b = g_game->blockSize();
    if (b > 0) {                                               // thick lines between sub-boards (Ultimate)
        HPEN pen = CreatePen(PS_SOLID, std::max(3, s / 14), CYAN);
        HGDIOBJ oldPen = SelectObject(dc, pen);
        for (int i = 0; i <= rows; i += b) { MoveToEx(dc, x0, y0 + i * s, nullptr); LineTo(dc, x0 + cols * s, y0 + i * s); }
        for (int i = 0; i <= cols; i += b) { MoveToEx(dc, x0 + i * s, y0, nullptr); LineTo(dc, x0 + i * s, y0 + rows * s); }
        SelectObject(dc, oldPen);
        DeleteObject(pen);
    }
}

// Draw into an off-screen bitmap, then copy it in one go (no flicker)
static void paint(HWND w) {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(w, &ps);
    RECT rc; GetClientRect(w, &rc);
    if (rc.right > 0 && rc.bottom > 0) {
        HDC mem = CreateCompatibleDC(dc);
        HBITMAP bmp = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
        HGDIOBJ old = SelectObject(mem, bmp);
        drawBackdrop(mem, rc.right, rc.bottom);
        SetBkMode(mem, TRANSPARENT);
        if (g_game) drawGame(w, mem, rc);
        else        drawMenuArt(mem, rc);
        BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old);
        DeleteObject(bmp);
        DeleteDC(mem);
    }
    EndPaint(w, &ps);
}

// Windows calls this for every BS_OWNERDRAW button: we paint it ourselves
static void drawButton(const DRAWITEMSTRUCT* d) {
    HDC dc = d->hDC;
    RECT rc = d->rcItem;
    SetBkMode(dc, TRANSPARENT);

    // 1) repaint the sky behind the button so its corners blend in
    int saved = SaveDC(dc);
    IntersectClipRect(dc, rc.left, rc.top, rc.right, rc.bottom);
    POINT origin{ 0, 0 };
    HWND parent = GetParent(d->hwndItem);
    MapWindowPoints(d->hwndItem, parent, &origin, 1);          // button position inside the window
    RECT pc; GetClientRect(parent, &pc);
    SetViewportOrgEx(dc, -origin.x, -origin.y, nullptr);
    drawBackdrop(dc, pc.right, pc.bottom);
    RestoreDC(dc, saved);

    // 2) choose the accent colour for this button
    int id = d->CtlID;
    COLORREF accent = id == ID_P1 ? BLUE_X : id == ID_P2 ? RED_O
                    : id >= ID_GAME ? ACCENT[(id - ID_GAME) % 4] : CYAN;
    bool down = (d->itemState & ODS_SELECTED) != 0;
    RECT body = rc;
    if (down) OffsetRect(&body, 0, 2);                         // looks pressed
    hexagon(dc, body, mix(NAVY, accent, down ? 0.14 : 0.26), accent);

    // 3) the label
    wchar_t label[64];
    GetWindowTextW(d->hwndItem, label, 64);
    RECT tr = body;
    int my = (body.top + body.bottom) / 2;
    if (id == ID_P1 || id == ID_P2) {                          // small X or O badge on the left
        int bx = body.left + 36;
        if (id == ID_P1) drawX(dc, bx, my, 7, 4, BLUE_X);
        else             drawO(dc, bx, my, 9, 4, RED_O, CLR_INVALID);
        tr.left += 56;
    }
    drawText(dc, label, tr, g_fUI, mix(accent, WHITE_N, 0.45), DT_CENTER | DT_VCENTER | DT_END_ELLIPSIS);
}

// ---------- Player names ----------
static std::wstring defaultName(int i, int type) {             // what the box shows when nobody typed anything
    return type == 0 ? (i ? L"Player 2" : L"Player 1") : TYPE_NAME[type];
}
static std::wstring textOf(HWND h) {
    wchar_t b[64] = L"";
    GetWindowTextW(h, b, 64);
    return b;
}
// The framework keeps names as UTF-8 std::string, so Arabic and other languages work
static std::string toUtf8(const std::wstring& s) {
    if (s.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0, nullptr, nullptr);
    std::string o(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), &o[0], n, nullptr, nullptr);
    return o;
}
// Name of player i (0 or 1): trimmed, or the default if the box is empty
static std::string playerName(int i) {
    std::wstring t = textOf(i ? g_e2 : g_e1);
    size_t a = t.find_first_not_of(L' '), b = t.find_last_not_of(L' ');
    t = a == std::wstring::npos ? defaultName(i, g_type[i]) : t.substr(a, b - a + 1);
    return toUtf8(t);
}

static LRESULT CALLBACK WndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CREATE: createControls(w); placeControls(w); return 0;
    case WM_GETMINMAXINFO:
        ((MINMAXINFO*)lp)->ptMinTrackSize = { 440, 700 };
        return 0;
    case WM_ERASEBKGND: return 1;                              // paint() fills the background
    case WM_CTLCOLOREDIT: {                                    // name boxes: light text on dark navy
        HDC dc = (HDC)wp;
        SetTextColor(dc, TEXT_LIGHT);
        SetBkColor(dc, CELL_EMPTY);
        return (LRESULT)g_editBrush;
    }
    case WM_DRAWITEM:
        drawButton((const DRAWITEMSTRUCT*)lp);
        return TRUE;
    case WM_COMMAND: {
        int id = LOWORD(wp);
        if (id == ID_BACK) {
            KillTimer(w, AI_TIMER);
            g_game.reset();
            showMenu(w, true);
        } else if (id == ID_P1 || id == ID_P2) {               // cycle Human -> Random -> Smart AI
            int i = id - ID_P1;
            int old = g_type[i];
            g_type[i] = (old + 1) % 3;
            SetWindowTextW(i ? g_p2 : g_p1, TYPE_NAME[g_type[i]]);
            HWND box = i ? g_e2 : g_e1;                        // keep the name in step if the user did not change it
            if (textOf(box) == defaultName(i, old)) SetWindowTextW(box, defaultName(i, g_type[i]).c_str());
            InvalidateRect(i ? g_p2 : g_p1, nullptr, TRUE);
        } else if (id >= ID_GAME && id < ID_GAME + (int)g_games.size()) {
            g_game = g_games[id - ID_GAME].make(g_type[0], g_type[1], playerName(0), playerName(1));
            g_key = 0;
            showMenu(w, false);
            SetFocus(w);                                       // so WM_CHAR reaches us
            SetTimer(w, AI_TIMER, 500, nullptr);
        }
        return 0;
    }
    case WM_CHAR:
        g_key = (wchar_t)wp;
        InvalidateRect(w, nullptr, TRUE);
        return 0;
    case WM_MOUSEMOVE: {
        if (!g_game) return 0;
        if (!g_tracking) {
            TRACKMOUSEEVENT t{ sizeof(t), TME_LEAVE, w, 0 };
            TrackMouseEvent(&t);
            g_tracking = true;
        }
        int r = -1, c = -1;
        if (!hitCell(w, GET_X_LPARAM(lp), GET_Y_LPARAM(lp), r, c)) r = c = -1;
        if (r != g_hoverR || c != g_hoverC) {
            g_hoverR = r; g_hoverC = c;
            InvalidateRect(w, nullptr, TRUE);
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        g_tracking = false;
        g_hoverR = g_hoverC = -1;
        InvalidateRect(w, nullptr, TRUE);
        return 0;
    case WM_LBUTTONDOWN: {
        if (!g_game || g_game->isOver() || g_game->isAiTurn()) return 0;
        SetFocus(w);
        int r, c;
        if (!hitCell(w, GET_X_LPARAM(lp), GET_Y_LPARAM(lp), r, c)) return 0;
        if (g_game->click(r, c, g_key)) g_key = 0;
        else MessageBeep(MB_ICONWARNING);
        InvalidateRect(w, nullptr, TRUE);
        return 0;
    }
    case WM_TIMER:                                             // one AI move per tick
        if (g_game && !g_game->isOver() && g_game->isAiTurn()) {
            g_game->aiStep();
            InvalidateRect(w, nullptr, TRUE);
        }
        return 0;
    case WM_SIZE:
        placeControls(w);
        InvalidateRect(w, nullptr, TRUE);
        return 0;
    case WM_PAINT: paint(w); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int show) {
    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;                                // we paint everything ourselves
    wc.lpszClassName = L"BoardGames";
    RegisterClassW(&wc);
    HWND w = CreateWindowW(L"BoardGames", L"Board Games", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                           CW_USEDEFAULT, CW_USEDEFAULT, 560, 740, nullptr, nullptr, inst, nullptr);
    ShowWindow(w, show);
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
