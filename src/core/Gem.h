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

    // 0 = 普通，1 = 条纹，2 = 炸弹，3 = 彩虹
    // 生成规则（成员 A 定义）：
    //   四连消除后，在该组一个消除格生成条纹宝石（special=1）
    //   五连及以上消除后，生成彩虹宝石（special=3）
    // 触发规则：
    //   条纹被消除时清除其所在整行
    //   炸弹被消除时清除其周围 3x3
    //   彩虹被消除时清除场上所有同色宝石
    int special = 0;
};

inline bool isEmptyGem(const Gem& g) { return g.type == GemType::Empty; }
