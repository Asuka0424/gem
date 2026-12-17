#pragma once

// 游戏当前处于哪个阶段（成员 D 的 GameController 使用）
enum class GameState {
    Idle,        // 等待玩家操作
    Swapping,    // 交换动画中
    Resolving,   // 消除/掉落/级联中
    GameOver     // 步数用完
};
