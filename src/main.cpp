#define NOMINMAX
#include <windows.h>
#include <windowsx.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

constexpr int kBoardCols = 10;
constexpr int kBoardRows = 20;
constexpr int kCellSize = 28;
constexpr int kBoardX = 48;
constexpr int kBoardY = 74;
constexpr int kWindowWidth = 720;
constexpr int kWindowHeight = 720;

constexpr COLORREF kBackground = RGB(20, 21, 22);
constexpr COLORREF kPanel = RGB(33, 35, 36);
constexpr COLORREF kPanelLight = RGB(45, 48, 49);
constexpr COLORREF kText = RGB(239, 241, 235);
constexpr COLORREF kMutedText = RGB(166, 169, 160);
constexpr COLORREF kBorder = RGB(88, 92, 88);
constexpr COLORREF kAccent = RGB(235, 185, 65);

enum class Screen {
    Menu,
    Playing,
    Paused,
    HighScores,
    GameOver
};

struct Point {
    int x;
    int y;
};

struct Piece {
    int type = 0;
    int rotation = 0;
    int x = 3;
    int y = 0;
};

struct HighScore {
    std::string name;
    int score = 0;
    int lines = 0;
    int level = 1;
};

struct Button {
    RECT rect{};
    std::string label;
    int action = 0;
};

using Board = std::array<std::array<int, kBoardCols>, kBoardRows>;
using Shape = std::array<Point, 4>;
using Rotations = std::array<Shape, 4>;

const std::array<Rotations, 7> kShapes = {{
    // I
    Rotations{{
        Shape{{Point{0, 1}, Point{1, 1}, Point{2, 1}, Point{3, 1}}},
        Shape{{Point{2, 0}, Point{2, 1}, Point{2, 2}, Point{2, 3}}},
        Shape{{Point{0, 2}, Point{1, 2}, Point{2, 2}, Point{3, 2}}},
        Shape{{Point{1, 0}, Point{1, 1}, Point{1, 2}, Point{1, 3}}}
    }},
    // O
    Rotations{{
        Shape{{Point{1, 0}, Point{2, 0}, Point{1, 1}, Point{2, 1}}},
        Shape{{Point{1, 0}, Point{2, 0}, Point{1, 1}, Point{2, 1}}},
        Shape{{Point{1, 0}, Point{2, 0}, Point{1, 1}, Point{2, 1}}},
        Shape{{Point{1, 0}, Point{2, 0}, Point{1, 1}, Point{2, 1}}}
    }},
    // L
    Rotations{{
        Shape{{Point{2, 0}, Point{0, 1}, Point{1, 1}, Point{2, 1}}},
        Shape{{Point{1, 0}, Point{1, 1}, Point{1, 2}, Point{2, 2}}},
        Shape{{Point{0, 1}, Point{1, 1}, Point{2, 1}, Point{0, 2}}},
        Shape{{Point{0, 0}, Point{1, 0}, Point{1, 1}, Point{1, 2}}}
    }},
    // J
    Rotations{{
        Shape{{Point{0, 0}, Point{0, 1}, Point{1, 1}, Point{2, 1}}},
        Shape{{Point{1, 0}, Point{2, 0}, Point{1, 1}, Point{1, 2}}},
        Shape{{Point{0, 1}, Point{1, 1}, Point{2, 1}, Point{2, 2}}},
        Shape{{Point{1, 0}, Point{1, 1}, Point{0, 2}, Point{1, 2}}}
    }},
    // S
    Rotations{{
        Shape{{Point{1, 0}, Point{2, 0}, Point{0, 1}, Point{1, 1}}},
        Shape{{Point{1, 0}, Point{1, 1}, Point{2, 1}, Point{2, 2}}},
        Shape{{Point{1, 1}, Point{2, 1}, Point{0, 2}, Point{1, 2}}},
        Shape{{Point{0, 0}, Point{0, 1}, Point{1, 1}, Point{1, 2}}}
    }},
    // Z
    Rotations{{
        Shape{{Point{0, 0}, Point{1, 0}, Point{1, 1}, Point{2, 1}}},
        Shape{{Point{2, 0}, Point{1, 1}, Point{2, 1}, Point{1, 2}}},
        Shape{{Point{0, 1}, Point{1, 1}, Point{1, 2}, Point{2, 2}}},
        Shape{{Point{1, 0}, Point{0, 1}, Point{1, 1}, Point{0, 2}}}
    }},
    // T
    Rotations{{
        Shape{{Point{1, 0}, Point{0, 1}, Point{1, 1}, Point{2, 1}}},
        Shape{{Point{1, 0}, Point{1, 1}, Point{2, 1}, Point{1, 2}}},
        Shape{{Point{0, 1}, Point{1, 1}, Point{2, 1}, Point{1, 2}}},
        Shape{{Point{1, 0}, Point{0, 1}, Point{1, 1}, Point{1, 2}}}
    }}
}};

const std::array<COLORREF, 7> kPieceColors = {{
    RGB(35, 187, 220),
    RGB(238, 207, 71),
    RGB(239, 142, 60),
    RGB(71, 126, 230),
    RGB(87, 196, 102),
    RGB(226, 82, 86),
    RGB(174, 98, 219)
}};

struct Game {
    Board board{};
    Piece current;
    Piece next;
    Screen screen = Screen::Menu;
    int menuSelection = 0;
    int score = 0;
    int lines = 0;
    int level = 1;
    bool softDropHeld = false;
    bool scoreSaved = false;
    std::string pendingName;
    std::vector<HighScore> highScores;
    unsigned long long lastDropTime = 0;
    std::mt19937 rng{std::random_device{}()};
};

Game g_game;

std::string GetHighScorePath()
{
    char path[MAX_PATH]{};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string result(path);
    const size_t slash = result.find_last_of("\\/");
    if (slash == std::string::npos) {
        return "highscores.txt";
    }
    return result.substr(0, slash + 1) + "highscores.txt";
}

std::string TrimName(std::string name)
{
    while (!name.empty() && std::isspace(static_cast<unsigned char>(name.front()))) {
        name.erase(name.begin());
    }
    while (!name.empty() && std::isspace(static_cast<unsigned char>(name.back()))) {
        name.pop_back();
    }
    if (name.empty()) {
        return "Player";
    }
    return name;
}

std::vector<HighScore> LoadHighScores()
{
    std::vector<HighScore> scores;
    std::ifstream file(GetHighScorePath());
    std::string line;

    while (std::getline(file, line)) {
        std::stringstream stream(line);
        std::string scoreText;
        std::string linesText;
        std::string levelText;
        HighScore entry;

        if (!std::getline(stream, entry.name, '|')) {
            continue;
        }
        if (!std::getline(stream, scoreText, '|')) {
            continue;
        }
        if (!std::getline(stream, linesText, '|')) {
            continue;
        }
        if (!std::getline(stream, levelText, '|')) {
            continue;
        }

        try {
            entry.score = std::stoi(scoreText);
            entry.lines = std::stoi(linesText);
            entry.level = std::stoi(levelText);
            scores.push_back(entry);
        } catch (...) {
            // Ignore damaged rows instead of failing to load the whole file.
        }
    }

    std::sort(scores.begin(), scores.end(), [](const HighScore& a, const HighScore& b) {
        return a.score > b.score;
    });
    if (scores.size() > 10) {
        scores.resize(10);
    }
    return scores;
}

void SaveHighScores(const std::vector<HighScore>& scores)
{
    std::ofstream file(GetHighScorePath(), std::ios::trunc);
    for (const HighScore& entry : scores) {
        file << entry.name << '|'
             << entry.score << '|'
             << entry.lines << '|'
             << entry.level << '\n';
    }
}

int RandomPieceType()
{
    std::uniform_int_distribution<int> distribution(0, 6);
    return distribution(g_game.rng);
}

Piece MakePiece(int type)
{
    Piece piece;
    piece.type = type;
    piece.rotation = 0;
    piece.x = 3;
    piece.y = 0;
    return piece;
}

const Shape& ShapeCells(const Piece& piece)
{
    return kShapes[piece.type][piece.rotation % 4];
}

bool Collides(const Piece& piece)
{
    for (const Point& cell : ShapeCells(piece)) {
        const int x = piece.x + cell.x;
        const int y = piece.y + cell.y;

        if (x < 0 || x >= kBoardCols || y >= kBoardRows) {
            return true;
        }
        if (y >= 0 && g_game.board[y][x] != 0) {
            return true;
        }
    }
    return false;
}

bool MovePiece(int dx, int dy)
{
    Piece moved = g_game.current;
    moved.x += dx;
    moved.y += dy;
    if (Collides(moved)) {
        return false;
    }
    g_game.current = moved;
    return true;
}

bool RotatePiece()
{
    Piece rotated = g_game.current;
    rotated.rotation = (rotated.rotation + 1) % 4;

    const std::array<Point, 7> kicks = {{
        Point{0, 0}, Point{-1, 0}, Point{1, 0}, Point{-2, 0},
        Point{2, 0}, Point{0, -1}, Point{0, 1}
    }};

    for (const Point& kick : kicks) {
        Piece tested = rotated;
        tested.x += kick.x;
        tested.y += kick.y;
        if (!Collides(tested)) {
            g_game.current = tested;
            return true;
        }
    }
    return false;
}

int ClearCompletedLines()
{
    int cleared = 0;

    for (int row = kBoardRows - 1; row >= 0; --row) {
        bool full = true;
        for (int col = 0; col < kBoardCols; ++col) {
            if (g_game.board[row][col] == 0) {
                full = false;
                break;
            }
        }

        if (full) {
            ++cleared;
            for (int moveRow = row; moveRow > 0; --moveRow) {
                g_game.board[moveRow] = g_game.board[moveRow - 1];
            }
            g_game.board[0].fill(0);
            ++row;
        }
    }

    return cleared;
}

int DropIntervalMs()
{
    return std::max(85, 650 - (g_game.level - 1) * 55);
}

void SaveGameOverScore()
{
    if (g_game.scoreSaved) {
        return;
    }

    HighScore entry;
    entry.name = TrimName(g_game.pendingName);
    entry.score = g_game.score;
    entry.lines = g_game.lines;
    entry.level = g_game.level;

    g_game.highScores = LoadHighScores();
    g_game.highScores.push_back(entry);
    std::sort(g_game.highScores.begin(), g_game.highScores.end(), [](const HighScore& a, const HighScore& b) {
        return a.score > b.score;
    });
    if (g_game.highScores.size() > 10) {
        g_game.highScores.resize(10);
    }
    SaveHighScores(g_game.highScores);
    g_game.scoreSaved = true;
}

void SpawnNextPiece()
{
    g_game.current = g_game.next;
    g_game.current.x = 3;
    g_game.current.y = 0;
    g_game.current.rotation = 0;
    g_game.next = MakePiece(RandomPieceType());

    if (Collides(g_game.current)) {
        g_game.screen = Screen::GameOver;
        g_game.scoreSaved = false;
        g_game.pendingName.clear();
    }
}

void LockCurrentPiece()
{
    for (const Point& cell : ShapeCells(g_game.current)) {
        const int x = g_game.current.x + cell.x;
        const int y = g_game.current.y + cell.y;
        if (x >= 0 && x < kBoardCols && y >= 0 && y < kBoardRows) {
            g_game.board[y][x] = g_game.current.type + 1;
        }
    }

    const int cleared = ClearCompletedLines();
    if (cleared > 0) {
        const std::array<int, 5> lineScores = {{0, 10, 30, 60, 100}};
        g_game.score += lineScores[cleared] * g_game.level;
        g_game.lines += cleared;
        g_game.level = (g_game.lines / 5) + 1;
    }

    SpawnNextPiece();
}

void StepDown(bool awardSoftDropPoint)
{
    if (MovePiece(0, 1)) {
        if (awardSoftDropPoint) {
            ++g_game.score;
        }
        return;
    }
    LockCurrentPiece();
}

void HardDrop()
{
    int distance = 0;
    while (MovePiece(0, 1)) {
        ++distance;
    }
    g_game.score += distance * 2;
    LockCurrentPiece();
}

void StartGame()
{
    for (auto& row : g_game.board) {
        row.fill(0);
    }
    g_game.score = 0;
    g_game.lines = 0;
    g_game.level = 1;
    g_game.softDropHeld = false;
    g_game.scoreSaved = false;
    g_game.pendingName.clear();
    g_game.current = MakePiece(RandomPieceType());
    g_game.next = MakePiece(RandomPieceType());
    g_game.lastDropTime = GetTickCount64();
    g_game.screen = Screen::Playing;
}

void UpdateGame()
{
    if (g_game.screen != Screen::Playing) {
        return;
    }

    const unsigned long long now = GetTickCount64();
    const int interval = g_game.softDropHeld ? 45 : DropIntervalMs();
    if (now - g_game.lastDropTime >= static_cast<unsigned long long>(interval)) {
        StepDown(g_game.softDropHeld);
        g_game.lastDropTime = now;
    }
}

RECT MakeRect(int left, int top, int right, int bottom)
{
    RECT rect{left, top, right, bottom};
    return rect;
}

bool ContainsPoint(const RECT& rect, int x, int y)
{
    return x >= rect.left && x <= rect.right && y >= rect.top && y <= rect.bottom;
}

std::vector<Button> MenuButtons()
{
    return {
        Button{MakeRect(250, 302, 470, 352), "Play", 0},
        Button{MakeRect(250, 366, 470, 416), "High Scores", 1},
        Button{MakeRect(250, 430, 470, 480), "Exit", 2}
    };
}

std::vector<Button> PauseButtons()
{
    return {
        Button{MakeRect(250, 332, 470, 382), "Resume", 0},
        Button{MakeRect(250, 396, 470, 446), "Main Menu", 1}
    };
}

std::vector<Button> GameOverButtons()
{
    return {
        Button{MakeRect(220, 452, 500, 500), "Save Score", 0},
        Button{MakeRect(220, 512, 500, 560), "Play Again", 1},
        Button{MakeRect(220, 572, 500, 620), "Main Menu", 2}
    };
}

Button HighScoreBackButton()
{
    return Button{MakeRect(250, 606, 470, 656), "Main Menu", 0};
}

void Fill(HDC dc, const RECT& rect, COLORREF color)
{
    HBRUSH brush = CreateSolidBrush(color);
    FillRect(dc, &rect, brush);
    DeleteObject(brush);
}

void DrawFrame(HDC dc, const RECT& rect, COLORREF color)
{
    HBRUSH brush = CreateSolidBrush(color);
    FrameRect(dc, &rect, brush);
    DeleteObject(brush);
}

void DrawRoundBox(HDC dc, const RECT& rect, COLORREF fillColor, COLORREF outlineColor, int radius = 8)
{
    HBRUSH brush = CreateSolidBrush(fillColor);
    HPEN pen = CreatePen(PS_SOLID, 1, outlineColor);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    RoundRect(dc, rect.left, rect.top, rect.right, rect.bottom, radius, radius);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

void DrawTextInRect(HDC dc, const std::string& text, RECT rect, int size, int weight,
                    COLORREF color, UINT format)
{
    HFONT font = CreateFontA(
        -size, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    HGDIOBJ oldFont = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    DrawTextA(dc, text.c_str(), -1, &rect, format);
    SelectObject(dc, oldFont);
    DeleteObject(font);
}

void DrawLabel(HDC dc, const std::string& text, int left, int top, int width, int height,
               int size, COLORREF color = kText, int weight = FW_NORMAL)
{
    RECT rect = MakeRect(left, top, left + width, top + height);
    DrawTextInRect(dc, text, rect, size, weight, color, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
}

void DrawCentered(HDC dc, const std::string& text, int left, int top, int width, int height,
                  int size, COLORREF color = kText, int weight = FW_NORMAL)
{
    RECT rect = MakeRect(left, top, left + width, top + height);
    DrawTextInRect(dc, text, rect, size, weight, color, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void DrawButton(HDC dc, const Button& button, bool selected)
{
    const COLORREF fillColor = selected ? RGB(67, 74, 70) : kPanel;
    const COLORREF outlineColor = selected ? kAccent : kBorder;
    DrawRoundBox(dc, button.rect, fillColor, outlineColor, 8);
    DrawTextInRect(dc, button.label, button.rect, 19, selected ? FW_SEMIBOLD : FW_NORMAL,
                   selected ? RGB(255, 232, 169) : kText,
                   DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

COLORREF CellColor(int cellValue)
{
    if (cellValue <= 0) {
        return RGB(29, 31, 32);
    }
    return kPieceColors[(cellValue - 1) % static_cast<int>(kPieceColors.size())];
}

void DrawCell(HDC dc, int col, int row, COLORREF color)
{
    RECT cell = MakeRect(
        kBoardX + col * kCellSize + 1,
        kBoardY + row * kCellSize + 1,
        kBoardX + (col + 1) * kCellSize - 1,
        kBoardY + (row + 1) * kCellSize - 1);
    DrawRoundBox(dc, cell, color, RGB(16, 17, 18), 5);

    RECT shine = MakeRect(cell.left + 4, cell.top + 3, cell.right - 4, cell.top + 6);
    Fill(dc, shine, RGB(255, 255, 255));
}

void DrawGhostCell(HDC dc, int col, int row)
{
    RECT cell = MakeRect(
        kBoardX + col * kCellSize + 4,
        kBoardY + row * kCellSize + 4,
        kBoardX + (col + 1) * kCellSize - 4,
        kBoardY + (row + 1) * kCellSize - 4);
    DrawFrame(dc, cell, RGB(88, 92, 88));
}

void DrawBoard(HDC dc, bool drawCurrent)
{
    RECT boardRect = MakeRect(
        kBoardX,
        kBoardY,
        kBoardX + kBoardCols * kCellSize,
        kBoardY + kBoardRows * kCellSize);
    Fill(dc, boardRect, RGB(25, 27, 28));

    HPEN gridPen = CreatePen(PS_SOLID, 1, RGB(42, 45, 45));
    HGDIOBJ oldPen = SelectObject(dc, gridPen);
    for (int col = 0; col <= kBoardCols; ++col) {
        const int x = kBoardX + col * kCellSize;
        MoveToEx(dc, x, kBoardY, nullptr);
        LineTo(dc, x, kBoardY + kBoardRows * kCellSize);
    }
    for (int row = 0; row <= kBoardRows; ++row) {
        const int y = kBoardY + row * kCellSize;
        MoveToEx(dc, kBoardX, y, nullptr);
        LineTo(dc, kBoardX + kBoardCols * kCellSize, y);
    }
    SelectObject(dc, oldPen);
    DeleteObject(gridPen);

    for (int row = 0; row < kBoardRows; ++row) {
        for (int col = 0; col < kBoardCols; ++col) {
            if (g_game.board[row][col] != 0) {
                DrawCell(dc, col, row, CellColor(g_game.board[row][col]));
            }
        }
    }

    if (drawCurrent) {
        Piece ghost = g_game.current;
        while (!Collides(ghost)) {
            ++ghost.y;
        }
        --ghost.y;

        if (ghost.y != g_game.current.y) {
            for (const Point& cell : ShapeCells(ghost)) {
                const int x = ghost.x + cell.x;
                const int y = ghost.y + cell.y;
                if (y >= 0) {
                    DrawGhostCell(dc, x, y);
                }
            }
        }

        for (const Point& cell : ShapeCells(g_game.current)) {
            const int x = g_game.current.x + cell.x;
            const int y = g_game.current.y + cell.y;
            if (y >= 0) {
                DrawCell(dc, x, y, CellColor(g_game.current.type + 1));
            }
        }
    }

    DrawFrame(dc, boardRect, kBorder);
}

void DrawPreview(HDC dc)
{
    RECT preview = MakeRect(418, 206, 578, 366);
    DrawRoundBox(dc, preview, RGB(25, 27, 28), kBorder, 8);

    constexpr int previewCell = 24;
    const int startX = 448;
    const int startY = 248;
    for (const Point& cell : ShapeCells(g_game.next)) {
        RECT rect = MakeRect(
            startX + cell.x * previewCell,
            startY + cell.y * previewCell,
            startX + (cell.x + 1) * previewCell - 2,
            startY + (cell.y + 1) * previewCell - 2);
        DrawRoundBox(dc, rect, CellColor(g_game.next.type + 1), RGB(16, 17, 18), 5);
    }
}

void DrawGameplay(HDC dc, bool paused)
{
    DrawLabel(dc, "The Tetris Challenge", 48, 22, 400, 36, 24, kText, FW_SEMIBOLD);
    DrawBoard(dc, !paused && g_game.screen == Screen::Playing);

    RECT sidePanel = MakeRect(378, 74, 642, 634);
    DrawRoundBox(dc, sidePanel, kPanel, kBorder, 8);

    DrawLabel(dc, "Score", 418, 112, 160, 24, 18, kMutedText, FW_NORMAL);
    DrawLabel(dc, std::to_string(g_game.score), 418, 140, 160, 34, 28, kText, FW_SEMIBOLD);

    DrawLabel(dc, "Level", 418, 386, 100, 24, 18, kMutedText, FW_NORMAL);
    DrawLabel(dc, std::to_string(g_game.level), 418, 414, 90, 34, 28, kText, FW_SEMIBOLD);

    DrawLabel(dc, "Lines", 524, 386, 100, 24, 18, kMutedText, FW_NORMAL);
    DrawLabel(dc, std::to_string(g_game.lines), 524, 414, 90, 34, 28, kText, FW_SEMIBOLD);

    DrawLabel(dc, "Next", 418, 178, 130, 26, 18, kMutedText, FW_NORMAL);
    DrawPreview(dc);

    if (paused) {
        RECT overlay = MakeRect(0, 0, kWindowWidth, kWindowHeight);
        Fill(dc, overlay, RGB(20, 21, 22));
        DrawCentered(dc, "Paused", 0, 210, kWindowWidth, 58, 42, kText, FW_BOLD);

        const auto buttons = PauseButtons();
        for (size_t i = 0; i < buttons.size(); ++i) {
            DrawButton(dc, buttons[i], static_cast<int>(i) == g_game.menuSelection);
        }
    }
}

void DrawMenu(HDC dc)
{
    DrawCentered(dc, "The Tetris Challenge", 0, 120, kWindowWidth, 62, 43, kText, FW_BOLD);
    DrawCentered(dc, "Final Semester Project", 0, 188, kWindowWidth, 34, 21, kMutedText, FW_NORMAL);

    RECT mark = MakeRect(314, 244, 406, 266);
    DrawRoundBox(dc, mark, kAccent, kAccent, 8);
    DrawCentered(dc, "TETRIS", 314, 243, 92, 22, 14, RGB(35, 31, 21), FW_BOLD);

    const auto buttons = MenuButtons();
    for (size_t i = 0; i < buttons.size(); ++i) {
        DrawButton(dc, buttons[i], static_cast<int>(i) == g_game.menuSelection);
    }

    DrawCentered(dc, "CLO 3: Design and implement algorithms", 0, 590, kWindowWidth, 30, 16, kMutedText, FW_NORMAL);
}

void DrawHighScores(HDC dc)
{
    DrawCentered(dc, "High Scores", 0, 66, kWindowWidth, 54, 42, kText, FW_BOLD);

    RECT panel = MakeRect(150, 150, 570, 570);
    DrawRoundBox(dc, panel, kPanel, kBorder, 8);

    DrawLabel(dc, "Rank", 184, 174, 70, 28, 17, kMutedText, FW_SEMIBOLD);
    DrawLabel(dc, "Name", 264, 174, 130, 28, 17, kMutedText, FW_SEMIBOLD);
    DrawLabel(dc, "Score", 410, 174, 90, 28, 17, kMutedText, FW_SEMIBOLD);

    if (g_game.highScores.empty()) {
        DrawCentered(dc, "No scores yet", 150, 330, 420, 34, 22, kMutedText, FW_NORMAL);
    } else {
        for (size_t i = 0; i < g_game.highScores.size(); ++i) {
            const int y = 214 + static_cast<int>(i) * 32;
            const HighScore& entry = g_game.highScores[i];
            DrawLabel(dc, std::to_string(i + 1), 190, y, 50, 28, 18, kText, FW_NORMAL);
            DrawLabel(dc, entry.name, 264, y, 130, 28, 18, kText, FW_NORMAL);
            DrawLabel(dc, std::to_string(entry.score), 410, y, 100, 28, 18, kText, FW_NORMAL);
        }
    }

    DrawButton(dc, HighScoreBackButton(), true);
}

void DrawGameOver(HDC dc)
{
    DrawCentered(dc, "Game Over", 0, 70, kWindowWidth, 58, 43, kText, FW_BOLD);
    DrawCentered(dc, "Score " + std::to_string(g_game.score), 0, 138, kWindowWidth, 34, 24, kAccent, FW_SEMIBOLD);

    RECT panel = MakeRect(180, 206, 540, 426);
    DrawRoundBox(dc, panel, kPanel, kBorder, 8);

    DrawCentered(dc, "Name", 180, 232, 360, 28, 18, kMutedText, FW_NORMAL);
    RECT input = MakeRect(250, 276, 470, 324);
    DrawRoundBox(dc, input, RGB(25, 27, 28), g_game.scoreSaved ? RGB(68, 130, 78) : kAccent, 8);
    const std::string visibleName = g_game.pendingName.empty() ? "Player" : g_game.pendingName;
    DrawTextInRect(dc, visibleName, input, 21, FW_SEMIBOLD,
                   g_game.pendingName.empty() ? kMutedText : kText,
                   DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    DrawCentered(dc,
                 "Lines " + std::to_string(g_game.lines) + "   Level " + std::to_string(g_game.level),
                 180, 348, 360, 30, 18, kMutedText, FW_NORMAL);
    if (g_game.scoreSaved) {
        DrawCentered(dc, "Saved", 180, 382, 360, 28, 18, RGB(114, 206, 128), FW_SEMIBOLD);
    }

    const auto buttons = GameOverButtons();
    for (const Button& button : buttons) {
        DrawButton(dc, button, false);
    }
}

void DrawScene(HDC dc)
{
    RECT background = MakeRect(0, 0, kWindowWidth, kWindowHeight);
    Fill(dc, background, kBackground);

    switch (g_game.screen) {
    case Screen::Menu:
        DrawMenu(dc);
        break;
    case Screen::Playing:
        DrawGameplay(dc, false);
        break;
    case Screen::Paused:
        DrawGameplay(dc, true);
        break;
    case Screen::HighScores:
        DrawHighScores(dc);
        break;
    case Screen::GameOver:
        DrawGameOver(dc);
        break;
    }
}

void HandleMenuAction(int action, HWND window)
{
    if (action == 0) {
        StartGame();
    } else if (action == 1) {
        g_game.highScores = LoadHighScores();
        g_game.screen = Screen::HighScores;
    } else if (action == 2) {
        PostMessage(window, WM_CLOSE, 0, 0);
    }
}

void HandlePauseAction(int action)
{
    if (action == 0) {
        g_game.screen = Screen::Playing;
        g_game.lastDropTime = GetTickCount64();
    } else if (action == 1) {
        g_game.screen = Screen::Menu;
        g_game.menuSelection = 0;
    }
}

void HandleGameOverAction(int action)
{
    if (action == 0) {
        SaveGameOverScore();
        g_game.highScores = LoadHighScores();
        g_game.screen = Screen::HighScores;
    } else if (action == 1) {
        SaveGameOverScore();
        StartGame();
    } else if (action == 2) {
        SaveGameOverScore();
        g_game.screen = Screen::Menu;
        g_game.menuSelection = 0;
    }
}

void HandleMouseClick(HWND window, int x, int y)
{
    if (g_game.screen == Screen::Menu) {
        const auto buttons = MenuButtons();
        for (const Button& button : buttons) {
            if (ContainsPoint(button.rect, x, y)) {
                HandleMenuAction(button.action, window);
                return;
            }
        }
    } else if (g_game.screen == Screen::Paused) {
        const auto buttons = PauseButtons();
        for (const Button& button : buttons) {
            if (ContainsPoint(button.rect, x, y)) {
                HandlePauseAction(button.action);
                return;
            }
        }
    } else if (g_game.screen == Screen::HighScores) {
        const Button button = HighScoreBackButton();
        if (ContainsPoint(button.rect, x, y)) {
            g_game.screen = Screen::Menu;
            g_game.menuSelection = 0;
        }
    } else if (g_game.screen == Screen::GameOver) {
        const auto buttons = GameOverButtons();
        for (const Button& button : buttons) {
            if (ContainsPoint(button.rect, x, y)) {
                HandleGameOverAction(button.action);
                return;
            }
        }
    }
}

void HandleMouseMove(int x, int y)
{
    if (g_game.screen == Screen::Menu) {
        const auto buttons = MenuButtons();
        for (size_t i = 0; i < buttons.size(); ++i) {
            if (ContainsPoint(buttons[i].rect, x, y)) {
                g_game.menuSelection = static_cast<int>(i);
                return;
            }
        }
    } else if (g_game.screen == Screen::Paused) {
        const auto buttons = PauseButtons();
        for (size_t i = 0; i < buttons.size(); ++i) {
            if (ContainsPoint(buttons[i].rect, x, y)) {
                g_game.menuSelection = static_cast<int>(i);
                return;
            }
        }
    }
}

void HandleKeyDown(HWND window, WPARAM key)
{
    if (g_game.screen == Screen::Menu) {
        if (key == VK_UP) {
            g_game.menuSelection = (g_game.menuSelection + 2) % 3;
        } else if (key == VK_DOWN) {
            g_game.menuSelection = (g_game.menuSelection + 1) % 3;
        } else if (key == VK_RETURN) {
            HandleMenuAction(g_game.menuSelection, window);
        }
        return;
    }

    if (g_game.screen == Screen::Playing) {
        if (key == VK_LEFT) {
            MovePiece(-1, 0);
        } else if (key == VK_RIGHT) {
            MovePiece(1, 0);
        } else if (key == VK_UP || key == 'Z') {
            RotatePiece();
        } else if (key == VK_DOWN) {
            if (!g_game.softDropHeld) {
                StepDown(true);
                g_game.lastDropTime = GetTickCount64();
            }
            g_game.softDropHeld = true;
        } else if (key == VK_SPACE) {
            HardDrop();
            g_game.lastDropTime = GetTickCount64();
        } else if (key == 'P' || key == VK_ESCAPE) {
            g_game.screen = Screen::Paused;
            g_game.menuSelection = 0;
        }
        return;
    }

    if (g_game.screen == Screen::Paused) {
        if (key == VK_UP || key == VK_DOWN) {
            g_game.menuSelection = 1 - g_game.menuSelection;
        } else if (key == VK_RETURN) {
            HandlePauseAction(g_game.menuSelection);
        } else if (key == 'P') {
            HandlePauseAction(0);
        } else if (key == VK_ESCAPE) {
            HandlePauseAction(1);
        }
        return;
    }

    if (g_game.screen == Screen::HighScores) {
        if (key == VK_ESCAPE || key == VK_BACK || key == VK_RETURN) {
            g_game.screen = Screen::Menu;
            g_game.menuSelection = 0;
        }
        return;
    }

    if (g_game.screen == Screen::GameOver) {
        if (key == VK_BACK && !g_game.pendingName.empty() && !g_game.scoreSaved) {
            g_game.pendingName.pop_back();
        } else if (key == VK_RETURN) {
            HandleGameOverAction(0);
        } else if (key == VK_ESCAPE) {
            HandleGameOverAction(2);
        }
    }
}

void HandleChar(WPARAM character)
{
    if (g_game.screen != Screen::GameOver || g_game.scoreSaved) {
        return;
    }

    if (character >= 32 && character <= 126 && g_game.pendingName.size() < 12) {
        const char ch = static_cast<char>(character);
        if (ch != '|') {
            g_game.pendingName.push_back(ch);
        }
    }
}

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_CREATE:
        g_game.highScores = LoadHighScores();
        SetTimer(window, 1, 16, nullptr);
        return 0;

    case WM_TIMER:
        UpdateGame();
        InvalidateRect(window, nullptr, FALSE);
        return 0;

    case WM_KEYDOWN:
        HandleKeyDown(window, wParam);
        InvalidateRect(window, nullptr, FALSE);
        return 0;

    case WM_KEYUP:
        if (wParam == VK_DOWN) {
            g_game.softDropHeld = false;
        }
        return 0;

    case WM_CHAR:
        HandleChar(wParam);
        InvalidateRect(window, nullptr, FALSE);
        return 0;

    case WM_MOUSEMOVE:
        HandleMouseMove(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        InvalidateRect(window, nullptr, FALSE);
        return 0;

    case WM_LBUTTONDOWN:
        HandleMouseClick(window, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        InvalidateRect(window, nullptr, FALSE);
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT paint;
        HDC dc = BeginPaint(window, &paint);

        HDC buffer = CreateCompatibleDC(dc);
        HBITMAP bitmap = CreateCompatibleBitmap(dc, kWindowWidth, kWindowHeight);
        HGDIOBJ oldBitmap = SelectObject(buffer, bitmap);
        DrawScene(buffer);
        BitBlt(dc, 0, 0, kWindowWidth, kWindowHeight, buffer, 0, 0, SRCCOPY);

        SelectObject(buffer, oldBitmap);
        DeleteObject(bitmap);
        DeleteDC(buffer);
        EndPaint(window, &paint);
        return 0;
    }

    case WM_DESTROY:
        KillTimer(window, 1);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(window, message, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCommand)
{
    const char* className = "TetrisChallengeWindow";

    WNDCLASSEXA windowClass{};
    windowClass.cbSize = sizeof(WNDCLASSEXA);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClass.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    windowClass.lpszClassName = className;

    if (!RegisterClassExA(&windowClass)) {
        MessageBoxA(nullptr, "Could not register the window class.", "Tetris Challenge", MB_ICONERROR);
        return 1;
    }

    RECT windowRect = MakeRect(0, 0, kWindowWidth, kWindowHeight);
    AdjustWindowRect(&windowRect, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);

    HWND window = CreateWindowExA(
        0,
        className,
        "The Tetris Challenge",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        windowRect.right - windowRect.left,
        windowRect.bottom - windowRect.top,
        nullptr,
        nullptr,
        instance,
        nullptr);

    if (!window) {
        MessageBoxA(nullptr, "Could not create the game window.", "Tetris Challenge", MB_ICONERROR);
        return 1;
    }

    ShowWindow(window, showCommand);
    UpdateWindow(window);

    MSG message{};
    while (GetMessageA(&message, nullptr, 0, 0)) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }

    return static_cast<int>(message.wParam);
}
