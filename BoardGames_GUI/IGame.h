#pragma once
#include <string>

// The window only knows this interface. Each game gets a small adapter.
struct IGame {
    virtual ~IGame() = default;
    virtual int rows() const = 0;
    virtual int cols() const = 0;
    virtual std::wstring cell(int r, int c) const = 0;
    virtual bool active(int, int) const { return true; }   // false = outside diamond/pyramid
    virtual int blockSize() const { return 0; }            // 3 for Ultimate (thick lines)
    virtual bool needsKey() const { return false; }        // Word / Numerical
    virtual bool selected(int, int) const { return false; } // highlighted piece (4x4)
    virtual int turn() const { return -1; }                // 0 = first player's turn, 1 = second, -1 = unknown / over
    // key = last character typed (for Word / Numerical), 0 if none
    virtual bool click(int r, int c, wchar_t key) = 0;
    virtual bool isAiTurn() const = 0;
    virtual void aiStep() = 0;
    virtual bool isOver() const = 0;
    virtual std::wstring status() const = 0;
};
