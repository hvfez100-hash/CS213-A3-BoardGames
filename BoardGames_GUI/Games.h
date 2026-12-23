#pragma once
#include <array>
#include <cwctype>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <vector>
#include "IGame.h"
#include "BoardGame_Framework.h"
#include "SUS.h"
#include "Connect_Four.h"
#include "5x5Game.h"
#include "WordGame.h"
#include "Misere.h"
#include "Diamond.h"
#include "Numerical_Game.h"
#include "MemoryXO.h"
#include "FourByFour_Tic_Tac_Toe.h"
#include "Pyramid.h"
#include "infinity.h"

inline std::wstring widen(const std::string& s) { return std::wstring(s.begin(), s.end()); }

// One adapter for every game: it talks to the unchanged bgf::GameEngine<T>
template <typename T>
class EngineGame : public IGame {
public:
    using PlayerPtr = std::shared_ptr<bgf::Player<T>>;

    // Optional per-game behaviour
    std::function<bool(int, int)> isActive;                  // Diamond shape
    std::function<std::optional<T>(wchar_t)> fromKey;        // Word / Numerical
    std::function<std::wstring()> extra;                     // SUS score

    EngineGame(std::shared_ptr<bgf::Board<T>> b, PlayerPtr p1, PlayerPtr p2)
        : board(b), engine(b, std::array<PlayerPtr, 2>{ p1, p2 }) {}

    bool movesPieces = false;                                // 4x4

    int rows() const override { return board->get_rows(); }
    int cols() const override { return board->get_columns(); }
    bool active(int r, int c) const override { return !isActive || isActive(r, c); }
    bool selected(int r, int c) const override {
        return r == selR && c == selC;
    }
    bool needsKey() const override { return static_cast<bool>(fromKey); }

    std::wstring cell(int r, int c) const override {
        // Hidden marks (Memory) are revealed when the game ends
        const auto m = isOver() ? board->get_board_matrix() : board->get_display_matrix();
        T v = m[r][c];
        if constexpr (std::is_same_v<T, int>)
            return v == 0 ? L"" : std::to_wstring(v);
        else
            return v == ' ' ? L"" : std::wstring(1, static_cast<wchar_t>(v));
    }

    bool click(int r, int c, wchar_t key) override {
        if (isOver() || isAiTurn()) return false;
        T symbol = engine.get_current_player().get_symbol();
        if (movesPieces) {
            if (board->get_cell(r, c) == symbol) {       // 1st click: pick your piece
                selR = r; selC = c;
                return true;
            }
            if (selR < 0 || !engine.submit_move(bgf::Move<T>(r, c, symbol, selR, selC)))
                return false;
            selR = selC = -1;                            // 2nd click: moved
            return true;
        }
        if (fromKey) {
            std::optional<T> typed = fromKey(key);
            if (!typed) return false;
            symbol = *typed;
        }
        return engine.submit_move(bgf::Move<T>(r, c, symbol));
    }

    bool isAiTurn() const override {
        return engine.get_current_player().get_type() != bgf::PlayerType::HUMAN;
    }
    void aiStep() override { engine.step_ai(); }
    bool isOver() const override { return engine.get_status() != bgf::GameStatus::IN_PROGRESS; }

    std::wstring status() const override {
        std::wstring s = isOver() ? widen(engine.get_status_message())
                                  : L"Turn: " + widen(engine.get_current_player().get_name());
        if (extra) s += L"   " + extra();
        return s;
    }

private:
    std::shared_ptr<bgf::Board<T>> board;
    bgf::GameEngine<T> engine;
    int selR = -1, selC = -1;
};

// type: 0 = Human, 1 = Random, 2 = Smart AI (AI = the game's smart player class)
template <typename AI, typename T>
std::shared_ptr<bgf::Player<T>> makePlayer(int type, const std::string& name, T symbol) {
    if (type == 1) return std::make_shared<bgf::RandomPlayer<T>>(name, symbol);
    if (type == 2) {
        if constexpr (!std::is_void_v<AI>) return std::make_shared<AI>(name, symbol);
        else return std::make_shared<bgf::RandomPlayer<T>>(name, symbol);   // no smart AI yet
    }
    return std::make_shared<bgf::Player<T>>(name, symbol, bgf::PlayerType::HUMAN);
}

template <typename BoardT, typename AI, typename T>
std::unique_ptr<EngineGame<T>> makeGame(int p1, int p2, T s1, T s2,
                                        const std::string& n1, const std::string& n2) {
    return std::make_unique<EngineGame<T>>(std::make_shared<BoardT>(),
                                           makePlayer<AI>(p1, n1, s1),
                                           makePlayer<AI>(p2, n2, s2));
}

inline std::string nameOr(const std::string& typed, const char* fallback) {
    return typed.empty() ? std::string(fallback) : typed;
}

// make(p1, p2) or make(p1, p2, name1, name2)
struct Factory {
    std::function<std::unique_ptr<IGame>(int, int, const std::string&, const std::string&)> f;
    template <typename F> Factory(F fn) : f(fn) {}
    std::unique_ptr<IGame> operator()(int p1, int p2, const std::string& n1 = "",
                                      const std::string& n2 = "") const {
        return f(p1, p2, n1, n2);
    }
};

struct Entry {
    const wchar_t* name;
    Factory make;
};

inline std::vector<Entry> gameList() {
    std::vector<Entry> list = {
        { L"SUS", [](int a, int b, const std::string& n1, const std::string& n2) -> std::unique_ptr<IGame> {
            auto board = std::make_shared<SUSBoard>();
            auto g = std::make_unique<EngineGame<char>>(board,
                makePlayer<SUSMinimaxPlayer>(a, nameOr(n1, "Player S"), 'S'),
                makePlayer<SUSMinimaxPlayer>(b, nameOr(n2, "Player U"), 'U'));
            g->extra = [board] {
                return L"S: " + std::to_wstring(board->get_s_score()) +
                       L"  U: " + std::to_wstring(board->get_u_score());
            };
            return g;
        } },
        { L"Four-in-a-row", [](int a, int b, const std::string& n1, const std::string& n2) -> std::unique_ptr<IGame> {
            return makeGame<FIARBoard, FIARMinmaxPlayer>(a, b, 'X', 'O', nameOr(n1, "Player X"), nameOr(n2, "Player O"));
        } },
        { L"5x5 Tic-Tac-Toe", [](int a, int b, const std::string& n1, const std::string& n2) -> std::unique_ptr<IGame> {
            return makeGame<Board5x5, MinimaxPlayer5x5>(a, b, 'X', 'O', nameOr(n1, "Player X"), nameOr(n2, "Player O"));
        } },
        { L"Word", [](int a, int b, const std::string& n1, const std::string& n2) -> std::unique_ptr<IGame> {
            auto g = makeGame<WordBoard, WordMinimaxPlayer>(a, b, char(1), char(2),
                                                            nameOr(n1, "Player 1"), nameOr(n2, "Player 2"));
            g->fromKey = [](wchar_t k) -> std::optional<char> {
                if (k < 128 && std::iswalpha(k)) return static_cast<char>(std::towupper(k));
                return std::nullopt;
            };
            return g;
        } },
        { L"Misere", [](int a, int b, const std::string& n1, const std::string& n2) -> std::unique_ptr<IGame> {
            return makeGame<MisereBoard, MisereMinimaxPlayer>(a, b, 'X', 'O', nameOr(n1, "Player X"), nameOr(n2, "Player O"));
        } },
        { L"Diamond", [](int a, int b, const std::string& n1, const std::string& n2) -> std::unique_ptr<IGame> {
            auto g = makeGame<DiamondBoard, DiamondMinimaxPlayer>(a, b, 'X', 'O',
                                                                  nameOr(n1, "Player X"), nameOr(n2, "Player O"));
            g->isActive = [](int r, int c) { return !DiamondBoard::is_out(r, c); };
            return g;
        } },
        { L"4x4 Tic-Tac-Toe", [](int a, int b, const std::string& n1, const std::string& n2) -> std::unique_ptr<IGame> {
            auto g = makeGame<FourByFourBoard, FourByFourMinimaxPlayer>(a, b, 'X', 'O',
                                                                        nameOr(n1, "Player X"), nameOr(n2, "Player O"));
            g->movesPieces = true;
            return g;
        } },
        { L"Pyramid", [](int a, int b, const std::string& n1, const std::string& n2) -> std::unique_ptr<IGame> {
            auto board = std::make_shared<PyramidBoard>();
            auto g = std::make_unique<EngineGame<char>>(board,
                makePlayer<PyramidMinimaxPlayer>(a, nameOr(n1, "Player X"), 'X'),
                makePlayer<PyramidMinimaxPlayer>(b, nameOr(n2, "Player O"), 'O'));
            PyramidBoard* p = board.get();
            g->isActive = [p](int r, int c) { return p->get_cell(r, c) != '#'; };
            return g;
        } },
        { L"Numerical", [](int a, int b, const std::string& n1, const std::string& n2) -> std::unique_ptr<IGame> {
            auto g = makeGame<NumericalBoard, void>(a, b, 1, 2, nameOr(n1, "Player Odd"), nameOr(n2, "Player Even"));
            g->fromKey = [](wchar_t k) -> std::optional<int> {
                if (k >= L'1' && k <= L'9') return k - L'0';
                return std::nullopt;
            };
            return g;
        } },
        { L"Memory", [](int a, int b, const std::string& n1, const std::string& n2) -> std::unique_ptr<IGame> {
            return makeGame<MemoryBoard, void>(a, b, 'X', 'O', nameOr(n1, "Player X"), nameOr(n2, "Player O"));
        } },
        { L"Infinity", [](int a, int b, const std::string& n1, const std::string& n2) -> std::unique_ptr<IGame> {
            return makeGame<infinityBoard, void>(a, b, 'X', 'O', nameOr(n1, "Player X"), nameOr(n2, "Player O"));
        } },
    };
    return list;
}