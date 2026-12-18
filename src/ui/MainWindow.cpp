#include "ui/MainWindow.h"
#include "ui/DigitArt.h" //数字贴图绘制

#include <QFrame> //Qt框架控件
#include <QGraphicsProxyWidget> //将普通QWidget嵌入图形场景
#include <QGraphicsScene> //Qt图形场景
#include <QLabel> //文本标签
#include <QPainter> //绘制工具
#include <QPushButton> //按钮控件
#include <QVariantAnimation> //数值动画

namespace { //匿名命名空间 内部成员仅当前文件可用

constexpr int designWidth = 1920;//界面设计宽度
constexpr int designHeight = 1080;//界面设计高度
constexpr int boardWidth = 752;//棋盘控件宽度

const QRectF design(0, 0, designWidth, designHeight);//整个界面的设计区域

const QString ink = QStringLiteral("#f1f5f7");//主要文字颜色
const QString muted = QStringLiteral("#a8bac9");//次要文字颜色
const QString accent = QStringLiteral("#f3ca91");//强调文字颜色

QFont typeface(int pixels, QFont::Weight weight = QFont::Normal, bool numeric = false)//创建指定大小和粗细的字体
{
    QFont font(numeric ? QStringLiteral("Segoe UI") : QStringLiteral("Microsoft YaHei UI"));//数字和普通文字使用不同字体
    font.setPixelSize(pixels);//设置字体像素大小
    font.setWeight(weight);//设置字体粗细
    return font;//返回字体对象
}

class DigitLabel final : public QLabel {//继承QLabel 实现带滚动动画的数字标签
public:
    DigitLabel(const QString& text, QWidget* parent) : QLabel(text, parent)//调用父类构造函数
    {
        roll_.setDuration(180);//数字滚动动画时长180ms
        roll_.setStartValue(0.0);//动画起始值
        roll_.setEndValue(1.0);//动画结束值
        roll_.setEasingCurve(QEasingCurve::OutCubic);//三次缓出曲线 先快后慢
        connect(&roll_, &QVariantAnimation::valueChanged, this, [this] { update(); });//动画数值变化时重新绘制
    }

    void setRollingText(const QString& next)//设置新的文本并播放滚动动画
    {
        if (text() == next)//新旧文本相同则无需更新
            return;

        previous_ = text();//保存原来的文本
        roll_.stop();//停止之前的滚动动画
        QLabel::setText(next);//调用父类函数更新真实文本

        if (!previous_.isEmpty() && isVisible())//原文本非空且控件可见时播放动画
            roll_.start();
    }

protected:
    void paintEvent(QPaintEvent*) override//重写绘制事件 使用数字贴图代替普通文字
    {
        QPainter painter(this);//创建画笔
        painter.setFont(font());//使用当前标签字体
        painter.setPen(QColor("#efcf93"));//设置文字颜色

        const QRectF area = contentsRect();//获取标签内容区域

        const int digitHeight = qMin(height(), font().pixelSize() * 6 / 5);//计算数字高度 不超过控件高度

        painter.setClipRect(area);//限制绘制范围 防止滚动数字超出标签

        if (roll_.state() == QAbstractAnimation::Running) {//正在播放滚动动画

            const qreal offset = roll_.currentValue().toReal() * digitHeight;//根据动画进度计算竖直偏移量

            drawDigitArt(painter, area.translated(0, -offset), previous_, digitHeight, alignment());//旧数字向上移出

            drawDigitArt(painter, area.translated(0, digitHeight - offset), text(), digitHeight, alignment());//新数字从下方进入

        } else {
            drawDigitArt(painter, area, text(), digitHeight, alignment());//没有动画时直接绘制当前数字
        }
    }

private:
    QString previous_;//保存滚动前的文本
    QVariantAnimation roll_;//数字滚动动画对象
};

void setDigits(QLabel* label, const QString& text)//更新数字标签
{
    static_cast<DigitLabel*>(label)->setRollingText(text);//将父类指针转换为子类指针 调用滚动文本函数
}

QLabel* label(QWidget* parent, const QRect& rect, const QString& text, int pixels,
              const QString& color = ink, QFont::Weight weight = QFont::Normal, bool numeric = false)//创建指定样式的标签
{
    QLabel* item = numeric ? new DigitLabel(text, parent) : new QLabel(text, parent);//根据numeric决定创建数字标签还是普通标签

    item->setGeometry(rect);//设置控件位置及大小
    item->setFont(typeface(pixels, weight, numeric));//设置字体

    item->setStyleSheet(QStringLiteral("color: %1; background: transparent;").arg(color));//设置文字颜色及透明背景

    item->setTextFormat(Qt::PlainText);//将文本按纯文本处理 不解析HTML

    return item;//返回标签指针
}

QPushButton* button(QWidget* parent, const QRect& rect, const QString& text, bool primary = false)//创建指定样式的按钮
{
    auto* item = new QPushButton(text, parent);//创建按钮对象

    item->setGeometry(rect);//设置按钮位置及大小
    item->setFont(typeface(17, QFont::DemiBold));//设置17像素半粗体
    item->setCursor(Qt::PointingHandCursor);//鼠标悬停时显示手形光标

    const QString color = primary ? QStringLiteral("#f3ca91") : QStringLiteral("#fff4dc");//主要按钮和普通按钮使用不同颜色

    //通过Qt样式表设置按钮贴图及不同交互状态
    item->setStyleSheet(QStringLiteral(
        "QPushButton { border-image: url(:/art/medieval/panel.png) 12 12 12 12 stretch stretch;"
        " border-width: 6px; color: %1; }"
        "QPushButton:hover, QPushButton:focus { color: #ffffff; }"
        "QPushButton:pressed { padding-top: 3px; }"
        "QPushButton:disabled { color: #ad9280; }").arg(color));

    return item;//返回按钮指针
}

class Surface final : public QWidget {//继承QWidget 用于绘制开始界面和游戏界面的背景
public:
    explicit Surface(bool start, QWidget* parent = nullptr)
        : QWidget(parent), start_(start)//初始化父类及界面类型
    {
        resize(designWidth, designHeight);//设置界面大小为1920×1080
        setAttribute(Qt::WA_OpaquePaintEvent);//声明控件会完整绘制不透明背景

        if (start_)//开始界面需要加载额外的展示图片
            hero_.load(QStringLiteral(":/art/hero.png"));
    }

protected:
    void paintEvent(QPaintEvent*) override//重写绘制事件
    {
        QPainter p(this);//创建画笔
        p.setRenderHint(QPainter::Antialiasing);//启用抗锯齿
        p.setRenderHint(QPainter::SmoothPixmapTransform);//启用平滑图片缩放

        static const QPixmap background(QStringLiteral(":/art/medieval/background.png"));//背景贴图
        static const QPixmap panel(QStringLiteral(":/art/medieval/panel.png"));//面板贴图

        p.drawPixmap(rect(), background);//绘制整个界面的背景

        if (start_) {//开始界面额外绘制展示图片

            const QRect card(1000, 160, 760, 760);//设置展示面板的位置和大小

            p.drawPixmap(card, panel);//绘制面板背景

            const QRect source(hero_.width() / 2, 0, hero_.width() / 2, hero_.height());//截取展示图片的右半部分

            p.drawPixmap(card.adjusted(21, 21, -21, -21), hero_, source);//向内缩小21像素后绘制图片
        }
    }

private:
    bool start_;//是否为开始界面
    QPixmap hero_;//开始界面的展示图片
};

QString phaseTitle(const BoardFrame& frame)//根据动画类型生成对应的状态文本
{
    switch (frame.phase) {
        case Phase::Swap: return QStringLiteral("交换");
        case Phase::Return: return QStringLiteral("交换回退");
        case Phase::Match: return QStringLiteral("第 %1 轮匹配").arg(frame.combo);//arg将连击次数替换到%1
        case Phase::Fall: return QStringLiteral("第 %1 轮下落与补充").arg(frame.combo);
        case Phase::Shuffle: return QStringLiteral("棋盘重排");
    }

    return {};//返回空字符串
}
}


MainWindow::MainWindow(GameFeed& feed, QWidget* parent)
    : QGraphicsView(parent), feed_(feed), animation_(this)//初始化父类 游戏接口引用及动画控制器
{
    setObjectName(QStringLiteral("mainWindow"));//设置窗口对象名称
    setWindowTitle(QStringLiteral("宝石消消乐"));//设置窗口标题
    setFrameShape(QFrame::NoFrame);//移除视图边框

    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);//关闭水平滚动条
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);//关闭竖直滚动条

    setBackgroundBrush(QColor("#080f19"));//设置视图背景颜色

    setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);//通过按位或同时启用抗锯齿和平滑图片缩放

    auto* canvas = new QGraphicsScene(this);//创建图形场景
    setScene(canvas);//将场景绑定到当前视图
    setSceneRect(design);//设置场景范围

    resize(designWidth, designHeight);//设置窗口初始大小
    setMinimumSize(864, 486);//限制窗口最小尺寸

    start_ = new Surface(true);//创建开始界面
    game_ = new Surface(false);//创建游戏界面

    //创建开始界面标题及按钮
    label(start_, {145, 346, 900, 130}, QStringLiteral("宝石消消乐"), 112, ink, QFont::Bold);

    auto* startButton = button(start_, {151, 626, 253, 64}, QStringLiteral("开始游戏   →"), true);

    startButton->setObjectName(QStringLiteral("startGame"));//设置按钮对象名称

    connect(startButton, &QPushButton::clicked, this, [this] {//点击开始游戏按钮时执行
        showScreen(Screen::Game);//切换到游戏界面
        feed_.newGame();//请求游戏逻辑创建新游戏
        board_->setFocus();//使棋盘获得键盘焦点
    });

    //创建游戏分数及剩余步数标签
    label(game_, {629, 116, 90, 52}, QStringLiteral("分数"), 17, muted);

    score_ = label(game_, {714, 107, 198, 66}, QStringLiteral("0"), 53, ink, QFont::DemiBold, true);//创建带滚动动画的分数标签

    score_->setObjectName(QStringLiteral("score"));

    label(game_, {974, 116, 110, 52}, QStringLiteral("剩余步数"), 17, muted);

    moves_ = label(game_, {1092, 107, 99, 66}, QStringLiteral("2"), 53, accent, QFont::DemiBold, true);//创建剩余步数数字标签

    moves_->setObjectName(QStringLiteral("moves"));

    //创建游戏状态提示
    status_ = label(game_, {1370, 216, 440, 104}, {}, 19, muted);

    status_->setAlignment(Qt::AlignTop);//文字顶部对齐
    status_->setWordWrap(true);//启用自动换行
    status_->setObjectName(QStringLiteral("gameStatus"));

    //创建棋盘控件
    board_ = new BoardView(animation_, game_);//传入动画控制器及父控件

    board_->setGeometry((designWidth - boardWidth) / 2, 206, boardWidth, boardWidth);//使棋盘在界面中水平居中

    board_->setObjectName(QStringLiteral("board"));

    //创建暂停菜单按钮
    menuButton_ = button(game_, {80, 1000, 127, 43}, QStringLiteral("菜单"));

    menuButton_->setObjectName(QStringLiteral("openMenu"));

    connect(menuButton_, &QPushButton::clicked, this, [this] { setMenuOpen(true); });//点击按钮时打开暂停菜单

    //创建操作提示文字
    auto* keyHelp = label(game_, {850, 1004, 995, 34},
        QStringLiteral("拖动或点击交换   /   方向键移动   /   Enter 选择   /   Esc 取消"), 16, muted);

    keyHelp->setAlignment(Qt::AlignRight | Qt::AlignVCenter);//水平右对齐且垂直居中

    //创建游戏结算界面
    results_ = new QWidget(game_);//将结算界面作为游戏界面的子控件

    results_->setObjectName(QStringLiteral("results"));
    results_->setAttribute(Qt::WA_StyledBackground);//允许普通QWidget使用样式表绘制背景

    results_->setStyleSheet(QStringLiteral(
        "#results { border-image: url(:/art/medieval/panel.png) 24 24 24 24 stretch stretch; border-width: 14px; }"));//设置结算面板贴图

    results_->setGeometry(690, 390, 540, 322);//设置结算面板位置及大小

    label(results_, {35, 28, 470, 46}, QStringLiteral("本局结束"), 30, ink, QFont::DemiBold)->setAlignment(Qt::AlignCenter);//结算标题居中

    label(results_, {35, 81, 470, 28}, QStringLiteral("最终分数"), 17, muted)->setAlignment(Qt::AlignCenter);

    resultScore_ = label(results_, {35, 104, 470, 106}, {}, 82, accent, QFont::DemiBold, true);//创建最终分数数字标签

    resultScore_->setAlignment(Qt::AlignCenter);
    resultScore_->setObjectName(QStringLiteral("resultScore"));

    auto* again = button(results_, {161, 240, 218, 50}, QStringLiteral("再来一局"), true);//创建重新游戏按钮

    connect(again, &QPushButton::clicked, &feed_, &GameFeed::newGame);//点击按钮时直接调用游戏接口的新游戏函数

    //创建暂停菜单
    menu_ = new QWidget(game_);

    menu_->setObjectName(QStringLiteral("gameMenu"));
    menu_->setGeometry(game_->rect());//使菜单覆盖整个游戏界面
    menu_->setAttribute(Qt::WA_StyledBackground);//启用样式表背景绘制

    menu_->setStyleSheet(QStringLiteral("#gameMenu { background: rgba(5, 12, 20, 185); }"
                                        "#menuPanel { border-image: url(:/art/medieval/panel.png) 24 24 24 24 stretch stretch; border-width: 14px; }"));//设置半透明遮罩及菜单面板贴图

    auto* panel = new QWidget(menu_);//创建菜单内部面板

    panel->setObjectName(QStringLiteral("menuPanel"));
    panel->setAttribute(Qt::WA_StyledBackground);
    panel->setGeometry(740, 370, 440, 340);//设置菜单面板位置及大小

    label(panel, {40, 29, 360, 48}, QStringLiteral("菜单"), 30, ink, QFont::DemiBold)->setAlignment(Qt::AlignCenter);

    //创建暂停菜单的三个操作按钮
    resumeButton_ = button(panel, {42, 102, 356, 52}, QStringLiteral("返回游戏"), true);
    resumeButton_->setObjectName(QStringLiteral("resumeGame"));

    auto* restart = button(panel, {42, 171, 356, 52}, QStringLiteral("重新开始"));
    restart->setObjectName(QStringLiteral("restart"));

    auto* home = button(panel, {42, 240, 356, 52}, QStringLiteral("主菜单"));
    home->setObjectName(QStringLiteral("returnToStart"));

    connect(resumeButton_, &QPushButton::clicked, this, [this] { setMenuOpen(false); });//返回游戏时关闭菜单

    connect(restart, &QPushButton::clicked, this, [this] {//点击重新开始时执行
        feed_.newGame();//创建新游戏
        setMenuOpen(false);//关闭暂停菜单
    });

    connect(home, &QPushButton::clicked, this, [this, startButton] {//点击主菜单时执行

        pendingTurn_.reset();//离开对局时丢弃未播放的结果
        awaitingTurn_ = false;
        animation_.reset(settled_.board);//停止动画并恢复已结算棋盘
        setMenuOpen(false);//关闭暂停菜单
        showScreen(Screen::Start);//切换到开始界面
        startButton->setFocus();//使开始游戏按钮获得焦点
    });

    menu_->hide();//默认隐藏暂停菜单

    //连接棋盘交换请求与游戏逻辑
    connect(board_, &BoardView::swapRequested, this, [this](Pos first, Pos second) {

        if (settled_.finished || pendingTurn_ || awaitingTurn_)//游戏结束 正在播放本轮动画或等待交换结果时拒绝新请求
            return;

        awaitingTurn_ = true;//标记正在等待游戏逻辑返回结果
        refresh();//刷新界面并锁定棋盘操作
        feed_.requestSwap(first, second);//将两个宝石坐标传递给游戏逻辑
    });

    connect(&feed_, &GameFeed::reset, this, &MainWindow::resetGame);//游戏重置信号连接界面重置函数

    connect(&feed_, &GameFeed::turnReady, this, &MainWindow::playTurn);//本轮游戏结果准备完成后播放动画

    connect(&animation_, &AnimationController::frameStarted, this, &MainWindow::updateFrame);//每段动画开始时更新分数和状态

    connect(&animation_, &AnimationController::finished, this, &MainWindow::finishPlayback);//所有动画播放结束后进行结算

    canvas->addWidget(game_);//将游戏界面加入图形场景
    canvas->addWidget(start_);//将开始界面加入图形场景

    showScreen(Screen::Start);//初始显示开始界面
    startButton->setFocus();//使开始按钮获得键盘焦点
}

void MainWindow::showScreen(Screen screen)//根据枚举值切换界面
{
    start_->setVisible(screen == Screen::Start);//当前为开始界面时显示start_
    game_->setVisible(screen == Screen::Game);//当前为游戏界面时显示game_
}

void MainWindow::setMenuOpen(bool open)//设置暂停菜单是否打开
{
    menu_->setVisible(open);//控制菜单可见性

    if (open) {//打开菜单
        animation_.pause();//暂停当前动画
        menu_->raise();//将菜单提升到其他同级控件上方
        resumeButton_->setFocus();//使返回游戏按钮获得键盘焦点
    } else {
        if (pendingTurn_ && !animation_.running())
            animation_.play(settled_.board, pendingTurn_->frames);//播出菜单打开时收到的结果
        else
            animation_.resume();//从原进度继续播放动画
        board_->setFocus();//将键盘焦点交还棋盘
    }

    refresh();//刷新界面及棋盘交互状态
}

void MainWindow::resizeEvent(QResizeEvent* event)//窗口大小改变事件
{
    QGraphicsView::resizeEvent(event);//调用父类处理窗口大小变化
    fitInView(design, Qt::KeepAspectRatio);//将设计区域等比缩放至当前视图
}

void MainWindow::showEvent(QShowEvent* event)//窗口显示事件
{
    QGraphicsView::showEvent(event);//调用父类处理显示事件
    fitInView(design, Qt::KeepAspectRatio);//保持界面宽高比
}

// 重开时清空上局动画
void MainWindow::resetGame(const GameSnapshot& snapshot)//根据新的游戏快照重置界面
{
    pendingTurn_.reset();//丢弃上一局尚未结算的游戏结果

    awaitingTurn_ = false;//取消等待交换结果状态

    settled_ = snapshot;//保存新的游戏快照


    animation_.reset(snapshot.board);//根据新棋盘重置动画控制器

    board_->clearSelection();//清除棋盘选中状态
    board_->setFocus();//使棋盘获得键盘焦点

    status_->clear();//清空游戏状态提示

    refresh();//刷新分数 步数及交互状态
}
// 从上轮稳定盘面开始播本轮动画
void MainWindow::playTurn(const GameTurn& turn)//接收游戏逻辑返回的本轮结果
{
    if (!awaitingTurn_)//当前没有等待交换结果时忽略该结果
        return;

    awaitingTurn_ = false;//结束等待状态

    pendingTurn_ = turn;//暂存本轮游戏结果 等待动画播放结束后结算

    refresh();//刷新界面 保持棋盘锁定

    if (!menu_->isVisible())
        animation_.play(settled_.board, pendingTurn_->frames);//菜单关闭后才开始播放
}

void MainWindow::updateFrame()//当前动画帧开始时更新界面
{
    const auto& frame = *animation_.frame();//解引用optional 获取当前动画帧

    status_->setText(phaseTitle(frame));//根据动画类型更新游戏状态提示

    setDigits(score_, QString::number(frame.score));//将当前帧分数转换为字符串并更新数字标签

}

void MainWindow::finishPlayback()//所有动画播放完成后进行本轮结算
{
    if (pendingTurn_) {//存在尚未结算的游戏结果

        const auto& frames = pendingTurn_->frames;//获取本轮所有动画帧

        if (!frames.empty() && frames.back().phase == Phase::Return)//最后一帧为交换回退
            status_->setText(QStringLiteral("未触发消除，宝石已返回。"));

        else if (!frames.empty() && frames.back().phase == Phase::Shuffle)//最后一帧为棋盘重排
            status_->setText(QStringLiteral("无可用走法，棋盘已重排。"));

        else
            status_->clear();//其他情况清空状态提示

        settled_ = pendingTurn_->settled;//采用本轮最终游戏快照 更新棋盘 分数及剩余步数

        if (settled_.finished)//判断本局游戏是否结束
            status_->setText(QStringLiteral("本局已结束。"));

        pendingTurn_.reset();//清空已经结算的游戏结果

        animation_.reset(settled_.board);//将动画控制器重置为最终棋盘
    }

    refresh();//刷新游戏界面
}

void MainWindow::refresh()//根据当前游戏状态刷新界面
{
    const bool playing = pendingTurn_.has_value() || awaitingTurn_;//判断是否正在等待游戏结果或播放动画

    const bool interactive = !menu_->isVisible() && !playing && !settled_.finished;//菜单关闭 没有待处理结果且游戏未结束时允许操作

    board_->setInteractive(interactive);//更新棋盘交互状态

    const auto& frame = animation_.frame();
    setDigits(score_, QString::number(frame ? frame->score : settled_.score));//暂停时保留当前帧分数

    setDigits(moves_, QString::number(settled_.movesLeft));//更新剩余步数

    results_->setVisible(settled_.finished);//游戏结束时显示结算界面

    if (results_->isVisible())//结算界面可见时更新最终分数
        setDigits(resultScore_, QString::number(settled_.score));

}