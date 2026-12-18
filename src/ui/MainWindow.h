#pragma once //防止头文件重复包含

#include "ui/BoardView.h"

#include <QGraphicsView> //Qt图形视图 支持场景绘制及缩放

class QLabel;//前置声明 Qt文本标签
class QPushButton;//前置声明 Qt按钮

class MainWindow final : public QGraphicsView {//继承Qt图形视图 final不允许其他类继承
    Q_OBJECT //启用Qt元对象系统
public:
    explicit MainWindow(GameFeed& feed, QWidget* parent = nullptr);//传入游戏数据接口 parent用于生命周期管理

protected:
    void resizeEvent(QResizeEvent* event) override;//窗口大小改变事件 等比缩放界面
    void showEvent(QShowEvent* event) override;//窗口显示事件 调整视图大小

private:
    enum class Screen { Start, Game };//强类型枚举 表示开始界面和游戏界面

    void showScreen(Screen screen);//切换界面
    void setMenuOpen(bool open);//控制暂停菜单的打开和关闭
    void resetGame(const GameSnapshot& snapshot);//根据游戏快照重置游戏界面
    void playTurn(const GameTurn& turn);//播放本轮交换产生的动画
    void updateFrame();//更新当前动画帧对应的分数和状态
    void finishPlayback();//动画结束后进行本轮结算
    void refresh();//刷新界面及棋盘交互状态

    GameFeed& feed_;//游戏数据接口引用 负责与游戏逻辑层通信
    AnimationController animation_;//动画控制器
    QWidget* start_ = nullptr;//开始界面
    QWidget* game_ = nullptr;//游戏界面
    QWidget* results_ = nullptr;//结算界面
    BoardView* board_ = nullptr;//棋盘控件
    QLabel* score_ = nullptr;//分数标签
    QLabel* moves_ = nullptr;//剩余步数标签
    QLabel* status_ = nullptr;//游戏状态标签
    QLabel* resultScore_ = nullptr;//结算分数标签

    std::optional<GameTurn> pendingTurn_;//等待动画播放完成的本轮游戏结果
    GameSnapshot settled_;//上一轮已经结算的游戏快照
    bool awaitingTurn_ = false;//是否正在等待游戏逻辑返回交换结果

    QWidget* menu_ = nullptr;//暂停菜单
    QPushButton* menuButton_ = nullptr;//打开菜单按钮
    QPushButton* resumeButton_ = nullptr;//返回游戏按钮
};