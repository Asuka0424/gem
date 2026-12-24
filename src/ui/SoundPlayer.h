#pragma once

// 游戏音效播放器：使用 Qt 资源和 Windows 系统音频接口，不依赖 QtMultimedia。
class SoundPlayer {
public:
    static void playSwap();
    static void playMatch(int combo);
    static void playReturn();
    static void playWin();
};
