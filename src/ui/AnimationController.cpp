#include "ui/AnimationController.h"

#include <utility> //提供std::move

namespace {

constexpr int overlapMs = 70;//消除与下落动画重叠70ms

int duration(Phase phase, const std::vector<GemMotion>& motions)//根据动画类型计算播放时间
{
    switch (phase) {
        case Phase::Swap: return 115;//交换
        case Phase::Return: return 100;//交换回退
        case Phase::Match: return 170;//消除

        case Phase::Fall: {
            int distance = 1;//最小下落距离为1格

            for (const auto& motion : motions)//遍历所有宝石移动轨迹
                distance = qMax(distance, motion.to.row - motion.from.row);//取最大下落距离

            return qMin(160 + distance * 38, 355);//每格增加38ms 最大355ms
        }

        case Phase::Shuffle: return 205;//棋盘重排
    }

    return 160;//默认动画时长
}
}

AnimationController::AnimationController(QObject* parent) : QObject(parent)//调用父类构造函数
{
    animation_.setStartValue(0.0);//动画起始值
    animation_.setEndValue(1.0);//动画结束值

    //连接数值变化信号与Lambda函数
    connect(&animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        progress_ = value.toReal();//转换为浮点数 更新动画进度
        emit changed();//发出信号 通知界面重新绘制
    });

    //连接动画结束信号与Lambda函数
    connect(&animation_, &QVariantAnimation::finished, this, [this] {

        const bool overlaps = active_->phase == Phase::Match && !pending_.empty() &&
            pending_.front().phase == Phase::Fall;//判断当前为消除动画且下一帧为下落动画

        board_ = active_->after;//更新为当前动画结束后的棋盘
        active_.reset();//清空当前动画帧
        emit frameFinished();//发出当前帧结束信号
        advance(overlaps);//播放下一帧
    });
}

void AnimationController::reset(const BoardImage& board)//重置动画控制器
{
    animation_.stop();//停止动画
    active_.reset();//清空当前动画帧
    pending_.clear();//清空待播放队列
    board_ = board;//更新棋盘快照
    progress_ = 0;//进度归零
    emit changed();//通知界面刷新
}

void AnimationController::play(const BoardImage& initial, const std::vector<BoardFrame>& frames)
{
    reset(initial);//重置为初始棋盘
    pending_.assign(frames.begin(), frames.end());//将vector中的动画帧复制到deque队列
    advance();//开始播放第一帧
}

//消除动画结束前提前播放下落动画
const BoardFrame* AnimationController::overlappingFall(qreal& progress) const
{
    if (!active_ || active_->phase != Phase::Match || pending_.empty() ||
        pending_.front().phase != Phase::Fall)//判断是否满足动画重叠条件
        return nullptr;

    const int matchMs = duration(active_->phase, active_->motions);//获取消除动画总时长

    const qreal elapsed = progress_ * matchMs - (matchMs - overlapMs);//计算下落动画已提前播放的时间

    if (elapsed <= 0)//尚未到达下落动画开始时间
        return nullptr;

    const auto& fall = pending_.front();//获取队首下落动画 不移出队列

    progress = elapsed / duration(fall.phase, fall.motions);//计算下落动画进度 通过引用返回

    return &fall;//返回下落动画帧地址
}

void AnimationController::advance(bool overlaps)//推进动画队列
{
    if (pending_.empty()) {//队列为空 所有动画播放完毕
        emit changed();//刷新最终棋盘
        emit finished();//发出动画全部结束信号
        return;
    }

    active_ = std::move(pending_.front());//移动队首动画帧 减少数据复制
    pending_.pop_front();//删除队首元素

    const int frameMs = duration(active_->phase, active_->motions);//计算当前动画总时长

    const int offset = overlaps ? overlapMs : 0;//如果提前播放过 则跳过70ms

    animation_.setDuration(frameMs - offset);//设置剩余播放时长

    progress_ = qreal(offset) / frameMs;//计算起始进度 转为浮点数避免整数除法

    animation_.setStartValue(progress_);//设置动画起始值

    emit frameStarted();//发出当前帧开始信号
    emit changed();//通知界面刷新

    animation_.start();//启动动画
}