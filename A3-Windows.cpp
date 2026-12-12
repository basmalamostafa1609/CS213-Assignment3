// Unified Win32 GUI for the Assignment 3 game suite.
// Build this file instead of main.cpp or XO-Windows.cpp.
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "Misere_Game.h"
#include "SUS_Game.h"
#include "Numerical_Game.h"
#include "Memory_Game.h"

enum class GameKind { XO, MISERE, SUS, NUMERICAL, MEMORY };

enum ControlId {
    ID_GAME_COMBO = 1001,
    ID_MODE_COMBO = 1002,
    ID_START = 1003,
    ID_NUMBER_EDIT = 1004,
    ID_STATUS = 1005,
    ID_NUMBER_LABEL = 1006,
    ID_CELL_BASE = 2000
};

HWND g_gameCombo = nullptr;
HWND g_modeCombo = nullptr;
HWND g_startButton = nullptr;
HWND g_numberEdit = nullptr;
HWND g_numberLabel = nullptr;
HWND g_statusLabel = nullptr;
HWND g_cells[3][3] = {};
HFONT g_font = nullptr;

std::unique_ptr<bgf::GameEngine<char>> g_charGame;
std::unique_ptr<bgf::GameEngine<int>> g_intGame;
GameKind g_gameKind = GameKind::XO;
bool g_gameStarted = false;

static int SelectedMode() {
    const LRESULT selected = SendMessageA(g_modeCombo, CB_GETCURSEL, 0, 0);
    return selected == CB_ERR ? 0 : static_cast<int>(selected);
}

static GameKind SelectedGame() {
    const LRESULT selected = SendMessageA(g_gameCombo, CB_GETCURSEL, 0, 0);
    switch (selected) {
    case 1: return GameKind::MISERE;
    case 2: return GameKind::SUS;
    case 3: return GameKind::NUMERICAL;
    case 4: return GameKind::MEMORY;
    default: return GameKind::XO;
    }
}

static bgf::PlayerType PlayerOneType(int mode) {
    return mode == 2 ? bgf::PlayerType::AI : bgf::PlayerType::HUMAN;
}
static bgf::PlayerType PlayerTwoType(int mode) {
    return mode == 1 ? bgf::PlayerType::AI : bgf::PlayerType::HUMAN;
}

static std::shared_ptr<bgf::Player<char>> MakeCharPlayer(
    GameKind kind, const std::string& name, char symbol, bgf::PlayerType type) {
    if (type == bgf::PlayerType::HUMAN)
        return std::make_shared<bgf::Player<char>>(name, symbol, type);

    switch (kind) {
    case GameKind::XO:
        return std::make_shared<XOMinimaxPlayer>(name, symbol);
    case GameKind::MISERE:
        return std::make_shared<MisereAIPlayer>(name, symbol);
    case GameKind::SUS:
        return std::make_shared<SUSAIPlayer>(name, symbol);
    case GameKind::MEMORY:
    default:
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    }
}

static std::array<std::shared_ptr<bgf::Player<char>>, 2> MakeCharPlayers(
    GameKind kind, int mode) {
    const char first = kind == GameKind::SUS ? 'S' : 'X';
    const char second = kind == GameKind::SUS ? 'U' : 'O';
    return {
        MakeCharPlayer(kind, kind == GameKind::SUS ? "Player 1 (S)" : "Player X", first, PlayerOneType(mode)),
        MakeCharPlayer(kind, kind == GameKind::SUS ? "Player 2 (U)" : "Player O", second, PlayerTwoType(mode))
    };
}

static void SetStatus(const std::string& message) {
    if (g_statusLabel) SetWindowTextA(g_statusLabel, message.c_str());
}

static void UpdateView() {
    if (!g_gameStarted) {
        SetStatus("Select a game and player mode, then press Start Game.");
        for (auto& row : g_cells)
            for (HWND cell : row) SetWindowTextA(cell, " ");
        return;
    }

    if (g_charGame) {
        const auto matrix = g_charGame->get_board().get_display_matrix();
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                const std::string value(1, matrix[r][c] == ' ' ? ' ' : matrix[r][c]);
                SetWindowTextA(g_cells[r][c], value.c_str());
            }
        }
        if (g_charGame->get_status() == bgf::GameStatus::IN_PROGRESS) {
            const auto& player = g_charGame->get_current_player();
            std::string text = "Turn: " + player.get_name() + " (" + player.get_symbol() + "). ";
            if (g_gameKind == GameKind::MISERE)
                text += "Avoid making a line of three - it loses.";
            else if (g_gameKind == GameKind::SUS)
                text += "Place your fixed letter and complete SUS lines.";
            else if (g_gameKind == GameKind::MEMORY)
                text += "Remember the hidden positions.";
            else
                text += "Choose an empty cell.";
            SetStatus(text);
        } else {
            std::string text = g_charGame->get_status_message();
            if (g_gameKind == GameKind::SUS) {
                const auto* board = dynamic_cast<const SUSBoard*>(&g_charGame->get_board());
                if (board) text += "  Final score - S: " + std::to_string(board->get_score('S')) +
                                   ", U: " + std::to_string(board->get_score('U')) + ".";
            }
            SetStatus(text + "  Press Start Game to play again.");
        }
    } else if (g_intGame) {
        const auto matrix = g_intGame->get_board().get_display_matrix();
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                const std::string value = matrix[r][c] == 0 ? " " : std::to_string(matrix[r][c]);
                SetWindowTextA(g_cells[r][c], value.c_str());
            }
        }
        if (g_intGame->get_status() == bgf::GameStatus::IN_PROGRESS) {
            const auto& player = g_intGame->get_current_player();
            const std::string parity = player.get_symbol() == 1 ? "odd" : "even";
            SetStatus("Turn: " + player.get_name() + " - enter an unused " + parity +
                      " number, then click an empty cell.");
        } else {
            SetStatus(g_intGame->get_status_message() + "  Press Start Game to play again.");
        }
    }

    const bool numerical = g_gameKind == GameKind::NUMERICAL;
    ShowWindow(g_numberEdit, numerical ? SW_SHOW : SW_HIDE);
    ShowWindow(g_numberLabel, numerical ? SW_SHOW : SW_HIDE);
}

static void RunComputerTurn() {
    if (g_charGame) {
        while (g_charGame->get_status() == bgf::GameStatus::IN_PROGRESS &&
               g_charGame->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
            if (!g_charGame->step_ai()) break;
        }
    } else if (g_intGame) {
        while (g_intGame->get_status() == bgf::GameStatus::IN_PROGRESS &&
               g_intGame->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
            if (!g_intGame->step_ai()) break;
        }
    }
}

static void StartSelectedGame() {
    g_charGame.reset();
    g_intGame.reset();
    g_gameKind = SelectedGame();
    const int mode = SelectedMode();

    if (g_gameKind == GameKind::NUMERICAL) {
        auto board = std::make_shared<NumericalBoard>();
        std::array<std::shared_ptr<bgf::Player<int>>, 2> players;
        const auto firstType = PlayerOneType(mode);
        const auto secondType = PlayerTwoType(mode);
        players[0] = firstType == bgf::PlayerType::AI
            ? std::static_pointer_cast<bgf::Player<int>>(std::make_shared<bgf::RandomPlayer<int>>("Player 1 (Odd)", 1))
            : std::make_shared<bgf::Player<int>>("Player 1 (Odd)", 1, bgf::PlayerType::HUMAN);
        players[1] = secondType == bgf::PlayerType::AI
            ? std::static_pointer_cast<bgf::Player<int>>(std::make_shared<bgf::RandomPlayer<int>>("Player 2 (Even)", 2))
            : std::make_shared<bgf::Player<int>>("Player 2 (Even)", 2, bgf::PlayerType::HUMAN);
        g_intGame = std::make_unique<bgf::GameEngine<int>>(board, players, nullptr);
    } else {
        auto players = MakeCharPlayers(g_gameKind, mode);
        switch (g_gameKind) {
        case GameKind::MISERE: {
            auto board = std::make_shared<MisereBoard>();
            g_charGame = std::make_unique<bgf::GameEngine<char>>(board, players, nullptr);
            break;
        }
        case GameKind::SUS: {
            auto board = std::make_shared<SUSBoard>();
            g_charGame = std::make_unique<bgf::GameEngine<char>>(board, players, nullptr);
            break;
        }
        case GameKind::MEMORY: {
            auto board = std::make_shared<MemoryBoard>();
            g_charGame = std::make_unique<bgf::GameEngine<char>>(board, players, nullptr);
            break;
        }
        case GameKind::XO:
        default: {
            auto board = std::make_shared<XOBoard>();
            g_charGame = std::make_unique<bgf::GameEngine<char>>(board, players, nullptr);
            break;
        }
        }
    }

    g_gameStarted = true;
    if (g_gameKind == GameKind::NUMERICAL) SetWindowTextA(g_numberEdit, "");
    RunComputerTurn();
    UpdateView();
}

static void HandleCellClick(int row, int col) {
    if (!g_gameStarted) {
        SetStatus("Start a game first.");
        return;
    }

    if (g_charGame) {
        if (g_charGame->get_status() != bgf::GameStatus::IN_PROGRESS) return;
        const auto& player = g_charGame->get_current_player();
        if (player.get_type() != bgf::PlayerType::HUMAN) return;
        const bgf::Move<char> move(row, col, player.get_symbol());
        if (!g_charGame->submit_move(move)) {
            SetStatus("Invalid move: choose an empty cell.");
            return;
        }
    } else if (g_intGame) {
        if (g_intGame->get_status() != bgf::GameStatus::IN_PROGRESS) return;
        const auto& player = g_intGame->get_current_player();
        if (player.get_type() != bgf::PlayerType::HUMAN) return;
        char text[32] = {};
        GetWindowTextA(g_numberEdit, text, static_cast<int>(sizeof(text)));
        char* end = nullptr;
        const long value = std::strtol(text, &end, 10);
        if (text[0] == '\0' || end == text || *end != '\0' || value < 1 || value > 9) {
            SetStatus("Enter a number from 1 to 9 in the Number box first.");
            return;
        }
        if (!g_intGame->submit_move(bgf::Move<int>(row, col, static_cast<int>(value)))) {
            SetStatus("Invalid move: check the cell, number range, uniqueness, and odd/even turn.");
            return;
        }
        SetWindowTextA(g_numberEdit, "");
    }

    RunComputerTurn();
    UpdateView();
}

static void CreateControls(HWND hwnd, HINSTANCE instance) {
    g_font = CreateFontA(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");

    CreateWindowA("STATIC", "Game:", WS_CHILD | WS_VISIBLE,
        18, 15, 70, 28, hwnd, nullptr, instance, nullptr);
    g_gameCombo = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
        85, 12, 230, 240, hwnd, (HMENU)ID_GAME_COMBO, instance, nullptr);
    const char* games[] = { "Classic X-O", "Misere Tic-Tac-Toe (#5)", "SUS (#1)",
                            "Numerical Tic-Tac-Toe (#9)", "Memory Tic-Tac-Toe (#13)" };
    for (const char* game : games) SendMessageA(g_gameCombo, CB_ADDSTRING, 0, (LPARAM)game);
    SendMessageA(g_gameCombo, CB_SETCURSEL, 0, 0);

    CreateWindowA("STATIC", "Players:", WS_CHILD | WS_VISIBLE,
        18, 52, 70, 28, hwnd, nullptr, instance, nullptr);
    g_modeCombo = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
        85, 49, 230, 100, hwnd, (HMENU)ID_MODE_COMBO, instance, nullptr);
    const char* modes[] = { "Human vs Human", "Human vs Computer", "Computer vs Human" };
    for (const char* mode : modes) SendMessageA(g_modeCombo, CB_ADDSTRING, 0, (LPARAM)mode);
    SendMessageA(g_modeCombo, CB_SETCURSEL, 1, 0);

    g_startButton = CreateWindowA("BUTTON", "Start Game", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        340, 13, 135, 58, hwnd, (HMENU)ID_START, instance, nullptr);

    g_statusLabel = CreateWindowA("STATIC", "Select a game and press Start Game.",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 18, 93, 455, 56,
        hwnd, (HMENU)ID_STATUS, instance, nullptr);
    g_numberLabel = CreateWindowA("STATIC", "Number:", WS_CHILD | WS_VISIBLE,
        18, 157, 80, 27, hwnd, (HMENU)ID_NUMBER_LABEL, instance, nullptr);
    g_numberEdit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_NUMBER,
        95, 153, 75, 30, hwnd, (HMENU)ID_NUMBER_EDIT, instance, nullptr);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            const int id = ID_CELL_BASE + r * 3 + c;
            g_cells[r][c] = CreateWindowA("BUTTON", " ",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                70 + c * 115, 205 + r * 105, 108, 98,
                hwnd, (HMENU)(INT_PTR)id, instance, nullptr);
        }
    }

    HWND children[] = { g_gameCombo, g_modeCombo, g_startButton, g_statusLabel,
                        g_numberLabel, g_numberEdit };
    for (HWND child : children) SendMessageA(child, WM_SETFONT, (WPARAM)g_font, TRUE);
    for (auto& row : g_cells)
        for (HWND cell : row) SendMessageA(cell, WM_SETFONT, (WPARAM)g_font, TRUE);
    ShowWindow(g_numberEdit, SW_HIDE);
    ShowWindow(g_numberLabel, SW_HIDE);
}

static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE: {
        const auto* create = reinterpret_cast<CREATESTRUCTA*>(lParam);
        CreateControls(hwnd, create->hInstance);
        return 0;
    }
    case WM_COMMAND: {
        const int id = LOWORD(wParam);
        if (id == ID_START) {
            StartSelectedGame();
            return 0;
        }
        if (id >= ID_CELL_BASE && id < ID_CELL_BASE + 9) {
            const int index = id - ID_CELL_BASE;
            HandleCellClick(index / 3, index % 3);
            return 0;
        }
        return 0;
    }
    case WM_DESTROY:
        g_charGame.reset();
        g_intGame.reset();
        if (g_font) DeleteObject(g_font);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, message, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCommand) {
    INITCOMMONCONTROLSEX controls = { sizeof(INITCOMMONCONTROLSEX), ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&controls);

    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = "CS213A3GameSuiteWindow";
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClass.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    if (!RegisterClassA(&windowClass)) return 1;

    HWND hwnd = CreateWindowA(windowClass.lpszClassName, "CS213 Assignment 3 - Board Game Suite",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 510, 585,
        nullptr, nullptr, instance, nullptr);
    if (!hwnd) return 1;

    ShowWindow(hwnd, showCommand);
    UpdateWindow(hwnd);

    MSG message = {};
    while (GetMessageA(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    return static_cast<int>(message.wParam);
}
