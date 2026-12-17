#pragma once

// 棋盘坐标：row 为行（0 在最上），col 为列（0 在最左）
struct Pos {
    int row = 0;
    int col = 0;
};

inline bool operator==(Pos a, Pos b) { return a.row == b.row && a.col == b.col; }
inline bool operator!=(Pos a, Pos b) { return !(a == b); }
