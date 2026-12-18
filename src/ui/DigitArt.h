#pragma once //防止头文件重复包含

#include <QPainter> //Qt绘制工具
#include <QPixmap> //Qt图片资源

inline void drawDigitArt(QPainter& painter, const QRectF& bounds, const QString& text,
                         qreal height, Qt::Alignment alignment)//绘制数字贴图 参数为画笔 绘制区域 文本 高度 对齐方式
{
    //数字0~9横向排列 每个数字占64×104像素
    static const QPixmap atlas(QStringLiteral(":/art/medieval/digits.png"));//加载数字贴图 static保证只初始化一次

    const qreal digitWidth = height * 64 / 104;//根据高度等比计算单个数字宽度
    const qreal width = digitWidth * text.size();//计算整个文本的宽度

    qreal x = bounds.left();//默认从绘制区域左侧开始

    if (alignment.testFlag(Qt::AlignHCenter))//判断是否水平居中
        x = bounds.center().x() - width / 2;//计算居中时的起始横坐标
    else if (alignment.testFlag(Qt::AlignRight))//判断是否右对齐
        x = bounds.right() - width;//计算右对齐时的起始横坐标

    const qreal y = bounds.center().y() - height / 2;//计算纵坐标 使数字垂直居中

    painter.setRenderHint(QPainter::SmoothPixmapTransform);//启用平滑图片缩放

    for (const QChar character : text) {//遍历文本中的每个字符

        const QRectF target(x, y, digitWidth, height);//当前字符的目标绘制区域

        const int digit = character.digitValue();//获取字符对应的数字值 非数字返回-1

        if (digit >= 0)//当前字符为数字
            painter.drawPixmap(target, atlas, QRectF(digit * 64, 0, 64, 104));//截取对应数字的贴图并绘制
        else
            painter.drawText(target, Qt::AlignCenter, QString(character));//非数字字符使用普通文字居中绘制

        x += digitWidth;//横坐标向右移动一个字符宽度
    }
}