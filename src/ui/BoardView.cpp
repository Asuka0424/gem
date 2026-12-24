#include "ui/BoardView.h"

#include <QEasingCurve> //Qt缓动曲线 控制动画变化速率
#include <QKeyEvent> //键盘事件
#include <QMouseEvent> //鼠标事件
#include <QPainter> //Qt绘制工具
#include <QPixmap> //图片资源
#include <algorithm> //STL算法 find any_of等
#include <cmath> //数学函数
#include <utility> //C++工具函数

namespace { //匿名命名空间 仅当前文件可用
constexpr int tile = 88;//每个棋盘格的边长
constexpr int margin = 24;//棋盘边距
const QRectF grid(margin, margin, tile * boardSize, tile * boardSize);//棋盘矩形区域
const QColor gold("#f3ca91");//金色高亮颜色

QRectF cellRect(Pos p)//将棋盘行列坐标转换为像素矩形
{
    return {qreal(margin + p.col * tile), qreal(margin + p.row * tile), tile, tile};
}

void drawGem(QPainter& painter, Gem gem, QPointF center, qreal scale = 1, qreal opacity = 1)//绘制宝石 参数为画笔 宝石 中心位置 缩放比例 不透明度
{
    if (isEmptyGem(gem))//空宝石不进行绘制
        return;

    //static使贴图只在第一次调用时加载 后续直接使用
    static const std::array<QPixmap, 6> sprites = {
        QPixmap(QStringLiteral(":/art/gems/red.png")),
        QPixmap(QStringLiteral(":/art/gems/orange.png")),
        QPixmap(QStringLiteral(":/art/gems/yellow.png")),
        QPixmap(QStringLiteral(":/art/gems/green.png")),
        QPixmap(QStringLiteral(":/art/gems/blue.png")),
        QPixmap(QStringLiteral(":/art/gems/purple.png"))
    };

    const auto& sprite = sprites[static_cast<unsigned>(gem.type) - 1];//根据宝石类型获取对应贴图 枚举转换为无符号整数
    const QSizeF size = sprite.size().scaled(70, 70, Qt::KeepAspectRatio);//将图片等比缩放至70×70范围内

    painter.save();//保存当前画笔状态
    painter.translate(center);//将坐标原点移动至宝石中心
    painter.scale(scale, scale);//设置横纵缩放比例
    painter.setOpacity(opacity);//设置不透明度 0为透明 1为不透明
    painter.setRenderHint(QPainter::SmoothPixmapTransform);//启用平滑图片缩放

    painter.drawPixmap(QRectF(-size.width() / 2, -size.height() / 2, size.width(), size.height()),
                       sprite, sprite.rect());//以当前坐标原点为中心绘制宝石

    if (gem.special) {//判断是否为特殊宝石
        painter.setPen(QPen(Qt::white, 2));//设置白色画笔 线宽为2
        painter.setBrush(Qt::NoBrush);//不填充内部

        if (gem.special == 1) {//横条纹：清除整行
            painter.drawLine(QPointF(-12, -5), QPointF(12, -5));
            painter.drawLine(QPointF(-12, 5), QPointF(12, 5));
        } else if (gem.special == 4) {//竖条纹：清除整列
            painter.drawLine(QPointF(-5, -12), QPointF(-5, 12));
            painter.drawLine(QPointF(5, -12), QPointF(5, 12));
        } else if (gem.special == 2) {//绘制圆形标记
            painter.drawEllipse(QPointF(0, 0), 9, 9);
        } else {//其他特殊宝石绘制菱形标记
            QPolygonF diamond;
            diamond << QPointF(0, -12) << QPointF(10, 0)
                    << QPointF(0, 12) << QPointF(-10, 0);
            painter.drawPolygon(diamond);
        }
    }

    painter.restore();//恢复之前的画笔状态 避免影响其他宝石绘制
}

bool contains(const std::vector<Pos>& cells, Pos p)//判断坐标p是否存在于cells中
{
    return std::find(cells.begin(), cells.end(), p) != cells.end();//find未找到时返回end迭代器
}
}

BoardView::BoardView(AnimationController& animation, QWidget* parent)
    : QWidget(parent), animation_(animation)//初始化父类和动画控制器引用
{
    setFocusPolicy(Qt::StrongFocus);//允许通过鼠标和Tab键获取键盘焦点
    setMouseTracking(true);//鼠标未按下时也能接收移动事件

    hoverPulse_.setDuration(740);//悬停呼吸动画周期740ms
    hoverPulse_.setStartValue(0.0);//动画起始值
    hoverPulse_.setEndValue(1.0);//动画结束值
    hoverPulse_.setLoopCount(-1);//无限循环播放

    connect(&hoverPulse_, &QVariantAnimation::valueChanged, this, [this] { update(); });//悬停动画数值变化时请求重新绘制

    setAccessibleName(QStringLiteral("宝石棋盘，方向键移动，回车选择"));//设置无障碍名称

    connect(&animation_, &AnimationController::changed, this, [this] { update(); });//动画控制器状态改变时请求重新绘制棋盘
}

void BoardView::setInteractive(bool enabled)//设置棋盘是否允许操作
{
    interactive_ = enabled;

    if (!interactive_) {//禁止操作时清除悬停和鼠标按下状态
        setHovered(std::nullopt);//nullopt表示optional为空
        pressed_.reset();
        hintFirst_.reset();
        hintSecond_.reset();
    }

    update();//请求重新绘制
}

void BoardView::clearSelection()//清除选中状态
{
    selected_.reset();//清空optional中的选中坐标
    update();//请求重新绘制
}

void BoardView::setHint(std::optional<Pos> first, std::optional<Pos> second)//设置或清除提示格子
{
    if (hintFirst_ == first && hintSecond_ == second)
        return;

    hintFirst_ = first;
    hintSecond_ = second;
    update();
}

void BoardView::paintEvent(QPaintEvent*)//Qt绘制事件 update后由Qt调用
{
    QPainter p(this);//创建画笔 在当前控件上绘制
    p.setRenderHint(QPainter::Antialiasing);//启用抗锯齿

    static const QPixmap frameArt(QStringLiteral(":/art/medieval/board.png"));//棋盘背景贴图
    static const QPixmap tileArt(QStringLiteral(":/art/medieval/tile.png"));//棋盘格贴图

    p.setRenderHint(QPainter::SmoothPixmapTransform);//启用平滑图片缩放
    p.drawPixmap(rect(), frameArt);//将背景绘制到整个控件区域

    const auto& frame = animation_.frame();//获取当前动画帧
    const bool moving = frame.has_value();//判断是否存在动画帧
    const qreal progress = animation_.progress();//获取当前动画进度
    const auto& snapshot = animation_.board();//获取当前稳定棋盘快照

    //消除动画与下落动画的重叠处理
    qreal motionProgress = progress;//移动动画进度
    const BoardFrame* motionFrame = animation_.overlappingFall(motionProgress);//获取提前播放的下落帧

    if (!motionFrame && frame)//没有提前播放的下落帧时使用当前帧
        motionFrame = &*frame;//解引用optional后获取动画帧地址

    //计算下落及回弹动画
    constexpr qreal impact = 0.62;//动画进行到62%时宝石到达目标位置
    const bool falling = motionFrame && motionFrame->phase == Phase::Fall;//判断是否为下落动画

    const qreal drop = qMin(motionProgress / impact, 1.0);//将前62%的进度映射到0~1

    const qreal travel = falling ? drop * (0.55 + 0.45 * drop)
        : QEasingCurve(QEasingCurve::InOutCubic).valueForProgress(motionProgress);//下落使用加速曲线 其他移动使用三次缓动曲线

    const qreal rebound = falling && motionProgress > impact
        ? (motionProgress - impact) / (1 - impact) : 0;//将后38%的进度映射为回弹进度

    const QPointF bounceOffset(0, -56 * rebound * (1 - rebound));//计算竖直回弹偏移量 最大向上回弹14像素

    //第一层 绘制棋盘格及高亮效果
    for (int row = 0; row < boardSize; ++row) {
        for (int col = 0; col < boardSize; ++col) {

            const Pos position{row, col};//当前格子的行列坐标
            const QRectF bounds = cellRect(position).adjusted(2, 2, -2, -2);//矩形四周向内缩小2像素 留出格子间距

            const bool selected = selected_ && *selected_ == position;//判断是否为选中格
            const bool focused = interactive_ && hasFocus() && focus_ == position;//判断是否为键盘焦点格
            const bool hovered = hovered_ && *hovered_ == position;//判断是否为鼠标悬停格
            const bool hint = (hintFirst_ && *hintFirst_ == position) ||
                (hintSecond_ && *hintSecond_ == position);//判断是否为提示格

            const bool hit = frame && frame->phase == Phase::Match && contains(frame->matched, position);//判断是否为当前消除的格子

            p.drawPixmap(bounds, tileArt, tileArt.rect());//绘制棋盘格贴图

            if (selected || focused || hovered || hit) {//需要高亮的格子

                p.setBrush(QColor(233, 171, 78, hovered ? 36 : 22));//设置半透明金色填充 悬停时更明显

                p.setPen(QPen(selected ? gold : QColor("#e5c795"), 1.5));//设置高亮边框颜色及宽度

                p.drawRoundedRect(bounds.adjusted(3, 3, -3, -3), 5, 5);//绘制圆角高亮矩形
            }

            if (hint) {//提示交换的两个格子使用绿色边框
                p.setBrush(QColor(110, 255, 160, 40));
                p.setPen(QPen(QColor("#7ef0a0"), 2));
                p.drawRoundedRect(bounds.adjusted(3, 3, -3, -3), 5, 5);
            }

            if (hit && moving) {//绘制消除时向外扩散的边框

                QColor ring = gold;//复制金色
                ring.setAlphaF(1.0 - progress);//随动画进度增加逐渐透明

                p.setPen(QPen(ring, 2));//设置边框颜色 线宽为2
                p.setBrush(Qt::NoBrush);//不填充内部

                p.drawRoundedRect(bounds.adjusted(11 - progress * 7, 11 - progress * 7,
                    -11 + progress * 7, -11 + progress * 7), 9, 9);//随动画进度扩大圆角矩形
            }
        }
    }

    //第二层 绘制静止宝石及消除特效
    p.setClipRect(grid);//限制绘制范围 防止顶部补充的宝石显示在棋盘外

    for (int row = 0; row < boardSize; ++row) {
        for (int col = 0; col < boardSize; ++col) {

            const Pos position{row, col};//当前宝石坐标

            if (motionFrame && std::any_of(motionFrame->motions.begin(), motionFrame->motions.end(),
                    [position](const GemMotion& motion) { return motion.from == position; }))
                continue;//any_of判断是否存在从该格出发的移动宝石 存在则跳过 避免重复绘制

            const bool hit = moving && frame->phase == Phase::Match && contains(frame->matched, position);//是否正在消除
            const bool shuffle = moving && frame->phase == Phase::Shuffle;//是否正在重排棋盘

            const qreal opacity = hit ? 1 - progress : shuffle ? 0.25 + std::abs(progress - 0.5) * 1.5 : 1;//消除时逐渐透明 重排时先变暗再恢复

            const auto& board = shuffle && progress >= 0.5 ? frame->after : snapshot;//重排进行到一半时切换为新棋盘

            const QPointF center = cellRect(position).center();//获取宝石中心的像素坐标

            const bool glowing = hovered_ && *hovered_ == position;//判断宝石是否处于悬停状态

            const qreal pulse = glowing
                ? 0.5 - 0.5 * std::cos(6.283185307179586 * hoverPulse_.currentValue().toReal())
                : 0;//使用余弦函数生成0~1的周期性呼吸效果

            drawGem(p, board[row][col], center, hit ? 1 + progress * 0.22 : 1 + 0.025 * pulse,
                    opacity * (0.78 + 0.18 * pulse));//绘制宝石 消除时放大 悬停时轻微缩放并提高不透明度

            if (hit) {//绘制消除时的放射状特效

                p.setPen(QPen(QColor(255, 226, 167, qRound((1-progress) * 188)), 2, Qt::SolidLine, Qt::RoundCap));//设置逐渐透明的金色实线 圆形端点

                for (int ray = 0; ray < 6; ++ray) {//绘制6条放射线

                    const double angle = ray * 1.04719755 + .24;//每条线间隔约60度 整体旋转0.24弧度

                    const QPointF direction(std::cos(angle), std::sin(angle));//通过三角函数计算单位方向向量

                    p.drawLine(center + direction * (23 + progress * 14),
                               center + direction * (28 + progress * 20));//随动画进度向外扩散并延长线段
                }
            }
        }
    }

    //第三层 绘制正在移动的宝石
    if (motionFrame) {
        for (const auto& motion : motionFrame->motions) {//遍历所有宝石移动轨迹

            const QPointF from = cellRect(motion.from).center();//移动起点的像素坐标
            const QPointF to = cellRect(motion.to).center();//移动终点的像素坐标

            drawGem(p, motion.gem, from + (to - from) * travel + bounceOffset, 1, 0.78);//根据移动进度插值计算当前位置 再叠加回弹偏移
        }
    }
}

std::optional<Pos> BoardView::cellAt(QPoint point)//将鼠标像素坐标转换为棋盘坐标
{
    if (point.x() < margin || point.y() < margin ||
        point.x() >= margin + tile * boardSize || point.y() >= margin + tile * boardSize)//判断鼠标是否超出棋盘范围
        return std::nullopt;//越界返回空optional

    return Pos{(point.y() - margin) / tile, (point.x() - margin) / tile};//减去边距后整除格子宽度 得到行列坐标
}

void BoardView::select(Pos cell)//选择指定格子
{
    hintFirst_.reset();
    hintSecond_.reset();
    focus_ = cell;//更新键盘焦点

    if (selected_ && *selected_ == cell) {//重复点击同一格
        clearSelection();//取消选择
        return;
    }

    if (selected_ && std::abs(selected_->row - cell.row) + std::abs(selected_->col - cell.col) == 1) {//曼哈顿距离为1 表示两个格子上下或左右相邻

        const Pos first = *selected_;//保存之前选中的格子
        clearSelection();//清除选中状态
        emit swapRequested(first, cell);//发出交换请求
        return;
    }

    selected_ = cell;//没有选中格或两格不相邻时 重新选择
    update();//请求重新绘制
}

void BoardView::mousePressEvent(QMouseEvent* event)//鼠标按下事件
{
    if (interactive_ && event->button() == Qt::LeftButton) {//允许操作且按下鼠标左键

        if (const auto cell = cellAt(event->pos())) {//获取鼠标所在格子 optional非空时进入

            setFocus(Qt::MouseFocusReason);//通过鼠标点击获取键盘焦点

            pressed_ = cell;//记录按下时的棋盘坐标
            pressPoint_ = event->pos();//记录按下时的像素坐标
            focus_ = *cell;//更新焦点格子

            update();//请求重新绘制
            event->accept();//接受当前事件
            return;
        }
    }

    event->ignore();//忽略未处理的事件
}

bool BoardView::tryDragSwap(QPoint point)//尝试通过拖动交换宝石
{
    if (!interactive_ || !pressed_)//禁止操作或没有记录鼠标按下位置
        return false;

    constexpr int dragThreshold = 14;//拖动触发阈值14像素

    const QPoint delta = point - pressPoint_;//计算鼠标相对于按下位置的位移

    const int horizontal = std::abs(delta.x());//水平移动距离
    const int vertical = std::abs(delta.y());//竖直移动距离

    if (qMax(horizontal, vertical) < dragThreshold)//两个方向的位移均未达到阈值
        return false;

    const Pos from = *pressed_;//交换起点
    Pos to = from;//初始化交换目标

    if (horizontal >= vertical)//水平位移更大时进行左右交换
        to.col += delta.x() > 0 ? 1 : -1;//向右列数加1 向左列数减1
    else
        to.row += delta.y() > 0 ? 1 : -1;//向下行数加1 向上行数减1

    if (to.row < 0 || to.row >= boardSize || to.col < 0 || to.col >= boardSize)//判断交换目标是否越界
        return false;

    pressed_.reset();//清空按下状态 防止一次拖动重复触发交换
    hintFirst_.reset();
    hintSecond_.reset();
    focus_ = to;//将焦点移动到目标格子
    clearSelection();//清除选中状态

    emit swapRequested(from, to);//发出交换请求
    return true;//成功发出交换请求
}

void BoardView::mouseReleaseEvent(QMouseEvent* event)//鼠标释放事件
{
    if (event->button() != Qt::LeftButton || !pressed_)//不是左键或没有按下记录
        return;

    if (tryDragSwap(event->pos()))//松开时再次判断是否满足拖动交换条件
        return;

    const Pos from = *pressed_;//保存按下时的格子
    pressed_.reset();//清空按下状态

    const QPoint delta = event->pos() - pressPoint_;//计算按下到释放的位移

    if (qMax(std::abs(delta.x()), std::abs(delta.y())) < 14)//移动距离不足14像素 视为点击
        select(from);//选择该格子
}

void BoardView::mouseMoveEvent(QMouseEvent* event)//鼠标移动事件
{
    if (tryDragSwap(event->pos()))//优先判断是否触发拖动交换
        return;

    setHovered(interactive_ ? cellAt(event->pos()) : std::nullopt);//允许操作时更新悬停格 否则清除悬停
}

void BoardView::setHovered(std::optional<Pos> cell)//设置鼠标悬停状态
{
    if (hovered_ == cell)//悬停格子没有变化
        return;

    hovered_ = cell;//更新悬停格子
    hoverPulse_.stop();//停止之前的呼吸动画

    if (cell) {//存在悬停格子
        setCursor(Qt::PointingHandCursor);//将鼠标光标设置为手形
        hoverPulse_.start();//启动呼吸动画
    } else {
        unsetCursor();//恢复默认鼠标光标
    }

    update();//请求重新绘制
}

void BoardView::leaveEvent(QEvent*)//鼠标离开控件事件
{
    setHovered(std::nullopt);//清除悬停状态并停止呼吸动画
}

// 只为当前悬停格播放亮度动画，鼠标移出或棋盘锁定时停止。

void BoardView::keyPressEvent(QKeyEvent* event)//键盘按下事件
{
    if (interactive_) {//判断当前是否允许操作棋盘

        switch (event->key()) {//根据按键执行对应操作

            case Qt::Key_Up: focus_.row = qMax(0, focus_.row - 1); break;//向上移动焦点 限制最小行数为0

            case Qt::Key_Down: focus_.row = qMin(boardSize - 1, focus_.row + 1); break;//向下移动焦点 防止越界

            case Qt::Key_Left: focus_.col = qMax(0, focus_.col - 1); break;//向左移动焦点

            case Qt::Key_Right: focus_.col = qMin(boardSize - 1, focus_.col + 1); break;//向右移动焦点

            case Qt::Key_Return:
            case Qt::Key_Enter:
            case Qt::Key_Space: select(focus_); return;//回车或空格选择当前焦点格子

            case Qt::Key_Escape: clearSelection(); return;//Esc取消选择

            default: QWidget::keyPressEvent(event); return;//其他按键交给父类处理
        }

        update();//请求重新绘制焦点位置
        return;
    }

    QWidget::keyPressEvent(event);//禁止操作时交给父类处理键盘事件
}