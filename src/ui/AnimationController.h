#pragma once //防止头文件重复包含

#include "game/GameFeed.h"

#include <QVariantAnimation> //Qt数值动画
#include <deque> //双端队列

class AnimationController final : public QObject {//使用Qt机制 final不允许其他类继承
    Q_OBJECT //启用Qt元对象系统
public:
    explicit AnimationController(QObject* parent = nullptr);//禁止隐式转换 parent用于生命周期管理

    void play(const BoardImage& initial, const std::vector<BoardFrame>& frames);//从initial开始播放frames中的动画帧
    void reset(const BoardImage& board);//停止动画 清空队列 重置棋盘

    bool running() const { return active_.has_value(); }//判断是否存在当前动画帧

    void pause() { if (animation_.state() == QAbstractAnimation::Running)//暂停动画
                         animation_.pause(); }

    void resume() { if (animation_.state() == QAbstractAnimation::Paused)//继续播放动画
                        animation_.resume(); }

    const BoardImage& board() const { return board_; }//返回棋盘快照
    const std::optional<BoardFrame>& frame() const { return active_; }//optional表示动画帧可能存在也可能为空
    qreal progress() const { return progress_; }//返回Qt浮点类型的动画进度 0~1

    const BoardFrame* overlappingFall(qreal& progress) const;//获取提前播放的下落帧 引用传递下落进度

signals: //Qt信号
    void changed();//动画状态改变 通知界面刷新
    void frameStarted();//当前动画帧开始
    void frameFinished();//当前动画帧结束
    void finished();//所有动画播放结束

private:
    void advance(bool overlaps = false);//播放下一帧 overlaps表示是否提前播放过

    QVariantAnimation animation_;//Qt数值动画对象
    std::deque<BoardFrame> pending_;//存储待播放的动画帧
    std::optional<BoardFrame> active_;//当前动画帧 可以为空
    BoardImage board_{};//当前棋盘快照 值初始化
    qreal progress_ = 0;//当前动画进度
};