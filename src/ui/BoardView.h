#pragma once //防止头文件重复包含

#include "ui/AnimationController.h"

#include <QWidget>
#include <optional>

class BoardView final : public QWidget {//继承Qt界面控件 final不允许其他类继承
    Q_OBJECT //启用Qt元对象系统
public:
    explicit BoardView(AnimationController& animation, QWidget* parent = nullptr);//传入动画控制器的引用 parent用于生命周期管理

    void setInteractive(bool enabled);//设置棋盘是否允许玩家操作
    void clearSelection();//清除当前选中的宝石
    void setHint(std::optional<Pos> first, std::optional<Pos> second);//设置或清除提示格子

signals:
    void swapRequested(Pos first, Pos second);//发出交换请求 传递两个宝石的坐标

protected:
    void paintEvent(QPaintEvent* event) override;//重写绘制事件 绘制棋盘 宝石及动画
    void mousePressEvent(QMouseEvent* event) override;//鼠标按下事件 记录按下位置
    void mouseReleaseEvent(QMouseEvent* event) override;//鼠标释放事件 判断点击或拖动交换
    void mouseMoveEvent(QMouseEvent* event) override;//鼠标移动事件 处理拖动和悬停
    void leaveEvent(QEvent* event) override;//鼠标离开棋盘 清除悬停状态
    void keyPressEvent(QKeyEvent* event) override;//键盘按下事件 处理方向键及选择操作

private:
    void select(Pos cell);//选择指定格子 如果与已选格子相邻则请求交换
    void setHovered(std::optional<Pos> cell);//设置悬停格子 optional表示可能没有悬停对象
    bool tryDragSwap(QPoint point);//尝试通过鼠标拖动交换宝石 返回是否发出交换请求
    static std::optional<Pos> cellAt(QPoint point);//将鼠标像素坐标转换为棋盘行列坐标 越界返回空

    AnimationController& animation_;//动画控制器引用 获取棋盘快照及动画进度
    std::optional<Pos> pressed_;//鼠标按下时所在的棋盘格子
    QPoint pressPoint_;//鼠标按下时的像素坐标 用于计算拖动距离
    std::optional<Pos> selected_;//当前选中的格子
    std::optional<Pos> hovered_;//当前鼠标悬停的格子
    std::optional<Pos> hintFirst_;//提示交换的第一个格子
    std::optional<Pos> hintSecond_;//提示交换的第二个格子
    QVariantAnimation hoverPulse_;//悬停时的呼吸动画
    Pos focus_{};//当前键盘焦点所在格子 值初始化
    bool interactive_ = false;//是否允许玩家操作 默认禁止
};