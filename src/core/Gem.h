#pragma once

#include <cstdint>

// Empty 表示空格：已经被消除、但还没补充新宝石
enum class GemType : std::uint8_t {
    Empty = 0,
    Red,
    Orange,
    Yellow,
    Green,
    Blue,
    Purple
};

// 真实颜色数量（不含 Empty）
inline constexpr int kGemTypeCount = 6;

// 一颗宝石
struct Gem {
    GemType type = GemType::Empty;

    // 0 = 普通，1 = 横条纹，2 = 炸弹，3 = 彩虹，4 = 竖条纹
    // 生成规则（成员 A 定义）：
    //   横向四连生成横条纹（special=1），纵向四连生成竖条纹（special=4）
    //   横纵交叉（T/L 形）生成炸弹（special=2）
    //   五连及以上生成彩虹（special=3）
    // 触发规则：
    //   横条纹被消除时清除其所在整行
    //   竖条纹被消除时清除其所在整列
    //   炸弹被消除时清除其周围 3x3
    //   彩虹被消除时清除场上所有同色宝石
    int special = 0;
};

inline bool isEmptyGem(const Gem& g) { return g.type == GemType::Empty; }
