#pragma once

// 健康页专用控件，仅供实现文件使用。
// 自绘滑块保证拖动时尺寸稳定，自绘复选框保证选中标记在不同平台一致。

#include "../personintropage_p.h"

namespace {

/// 按指定比例混合两种颜色，用当前主题强调色生成轨道、焦点和按压状态。
QColor blendHealthColor(
    const QColor &foreground,
    const QColor &background,
    qreal backgroundRatio)
{
    const qreal foregroundRatio = 1.0 - backgroundRatio;
    return QColor::fromRgbF(
        foreground.redF() * foregroundRatio + background.redF() * backgroundRatio,
        foreground.greenF() * foregroundRatio + background.greenF() * backgroundRatio,
        foreground.blueF() * foregroundRatio + background.blueF() * backgroundRatio);
}

class StableHealthSlider final : public QSlider
{
public:
    /// 创建固定高度的水平滑块，并启用键盘焦点和鼠标跟踪。
    explicit StableHealthSlider(QWidget *parent = nullptr)
        : QSlider(Qt::Horizontal, parent)
    {
        // 设置键盘焦点策略，使控件支持快捷操作。
        setFocusPolicy(Qt::StrongFocus);
        // 固定控件尺寸，避免内容变化引起布局抖动。
        setFixedHeight(28);
        // 启用鼠标跟踪，使控件可持续接收移动位置。
        setMouseTracking(true);
    }

protected:
    /// 自绘固定尺寸的轨道、已选区间和手柄，消除平台样式差异。
    void paintEvent(QPaintEvent *) override
    {
        constexpr int horizontalPadding = 9;
        constexpr int grooveHeight = 5;
        constexpr int handleRadius = 8;
        // 计算、读取或保存当前步骤所需的数据到 centerY。
        const int centerY = height() / 2;
        // 计算、读取或保存当前步骤所需的数据到 grooveWidth。
        const int grooveWidth = qMax(1, width() - horizontalPadding * 2);
        // 计算、读取或保存当前步骤所需的数据到 ratio。
        const double ratio = maximum() == minimum()
            ? 0.0
            : static_cast<double>(value() - minimum()) / (maximum() - minimum());
        // 计算、读取或保存当前步骤所需的数据到 handleX。
        const int handleX = horizontalPadding + qRound(ratio * grooveWidth);

        // 创建绘制器 painter，在当前控件或图表场景上绘制图形。
        QPainter painter(this);
        // 启用抗锯齿等绘制优化，提高图形显示质量。
        painter.setRenderHint(QPainter::Antialiasing);

        // 自绘控件不能依赖 QSS 颜色替换，因此每次绘制都从当前调色板读取主题强调色。
        const QColor accent = palette().color(QPalette::Highlight);
        // 页面采用固定浅色表面，不能使用平台样式可能覆盖为深色的 Base 角色。
        const QColor surface(Qt::white);
        const QColor ink = palette().color(QPalette::WindowText);
        const QColor groove = blendHealthColor(accent, surface, 0.84);
        const QColor progress = blendHealthColor(accent, surface, 0.18);

        // 设置画笔，确定后续轮廓线的颜色、宽度和样式。
        painter.setPen(Qt::NoPen);
        // 设置画刷，确定后续图形内部的填充颜色。
        painter.setBrush(groove);
        // 绘制圆角矩形，形成当前控件的轨道或背景区域。
        painter.drawRoundedRect(
            QRectF(horizontalPadding, centerY - grooveHeight / 2.0,
                   grooveWidth, grooveHeight),
            grooveHeight / 2.0, grooveHeight / 2.0);

        // 设置画刷，确定后续图形内部的填充颜色。
        painter.setBrush(progress);
        // 绘制圆角矩形，形成当前控件的轨道或背景区域。
        painter.drawRoundedRect(
            QRectF(horizontalPadding, centerY - grooveHeight / 2.0,
                   qMax(0, handleX - horizontalPadding), grooveHeight),
            grooveHeight / 2.0, grooveHeight / 2.0);

        // 计算、读取或保存当前步骤所需的数据到 handleFill。
        const QColor handleFill = isSliderDown()
            ? blendHealthColor(accent, surface, 0.82)
            : surface;
        // 计算、读取或保存当前步骤所需的数据到 handleBorder。
        const QColor handleBorder = hasFocus()
            ? blendHealthColor(accent, ink, 0.20)
            : blendHealthColor(accent, surface, 0.16);
        // 设置画刷，确定后续图形内部的填充颜色。
        painter.setBrush(handleFill);
        // 设置画笔，确定后续轮廓线的颜色、宽度和样式。
        painter.setPen(QPen(handleBorder, 2));
        // 绘制圆形图元，形成滑块手柄或位置标记。
        painter.drawEllipse(QPointF(handleX, centerY), handleRadius, handleRadius);
    }

    /// 左键按下时进入拖动状态，并按点击位置立即更新数值。
    void mousePressEvent(QMouseEvent *event) override
    {
        // 判断“event->button() != Qt::LeftButton”是否成立，成立时执行该分支。
        if (event->button() != Qt::LeftButton) {
            // 忽略当前输入事件，允许父级控件继续处理。
            event->ignore();
            // 将当前计算或创建结果返回给调用方。
            return;
        }
        // 在滑块拖动前记录页面当前滚动位置。
        captureScrollPosition();
        // 更新滑块按下状态，控制拖动生命周期。
        setSliderDown(true);
        // 使用按下位置的横坐标计算滑块的新数值。
        setValueFromPosition(event->position().x());
        // 恢复拖动前的滚动位置，避免页面被手势带动。
        restoreScrollPosition();
        // 接受当前输入事件，阻止事件继续传播。
        event->accept();
    }

    /// 拖动过程中持续把鼠标横坐标映射为滑块数值。
    void mouseMoveEvent(QMouseEvent *event) override
    {
        // 判断“isSliderDown() && (event->buttons() & Qt::LeftButton)”是否成立，成立时执行该分支。
        if (isSliderDown() && (event->buttons() & Qt::LeftButton)) {
            // 使用拖动位置的横坐标持续更新滑块数值。
            setValueFromPosition(event->position().x());
        }
        // 恢复拖动前的滚动位置，避免页面被手势带动。
        restoreScrollPosition();
        // 接受当前输入事件，阻止事件继续传播。
        event->accept();
    }

    /// 松开左键时提交最终数值并退出拖动状态。
    void mouseReleaseEvent(QMouseEvent *event) override
    {
        // 判断“event->button() == Qt::LeftButton”是否成立，成立时执行该分支。
        if (event->button() == Qt::LeftButton) {
            // 使用松开位置的横坐标提交滑块最终数值。
            setValueFromPosition(event->position().x());
            // 更新滑块按下状态，控制拖动生命周期。
            setSliderDown(false);
        }
        // 恢复拖动前的滚动位置，避免页面被手势带动。
        restoreScrollPosition();
        // 接受当前输入事件，阻止事件继续传播。
        event->accept();
    }

    /// 将滚轮方向转换为一个 singleStep 的增减，并阻止页面滚动。
    void wheelEvent(QWheelEvent *event) override
    {
        // 计算、读取或保存当前步骤所需的数据到 direction。
        const int direction = event->angleDelta().y() >= 0 ? 1 : -1;
        // 更新控件数值，使进度或评分显示最新计算结果。
        setValue(value() + direction * singleStep());
        // 接受当前输入事件，阻止事件继续传播。
        event->accept();
    }

private:
    /// 将控件内横坐标按有效轨道宽度线性映射到数值范围。
    void setValueFromPosition(qreal x)
    {
        constexpr int horizontalPadding = 9;
        // 计算、读取或保存当前步骤所需的数据到 availableWidth。
        const int availableWidth = qMax(1, width() - horizontalPadding * 2);
        // 计算、读取或保存当前步骤所需的数据到 ratio。
        const double ratio = qBound(
            0.0, (x - horizontalPadding) / availableWidth, 1.0);
        // 更新控件数值，使进度或评分显示最新计算结果。
        setValue(minimum() + qRound(ratio * (maximum() - minimum())));
        // 请求 Qt 在下一次绘制周期重绘当前控件。
        update();
    }

    /// 查找祖先滚动区域并记录当前水平、垂直滚动位置。
    void captureScrollPosition()
    {
        // 更新成员 m_scrollArea，供后续事件回调持续使用。
        m_scrollArea = nullptr;
        // 遍历当前数据集合，对每个元素执行相同处理。
        for (QWidget *ancestor = parentWidget(); ancestor != nullptr;
             ancestor = ancestor->parentWidget()) {
            // 判断“auto *scrollArea = qobject_cast<QScrollArea *>(ancestor)”是否成立，成立时执行该分支。
            if (auto *scrollArea = qobject_cast<QScrollArea *>(ancestor)) {
                // 更新成员 m_scrollArea，供后续事件回调持续使用。
                m_scrollArea = scrollArea;
                // 更新成员 m_verticalPosition，供后续事件回调持续使用。
                m_verticalPosition = scrollArea->verticalScrollBar()->value();
                // 更新成员 m_horizontalPosition，供后续事件回调持续使用。
                m_horizontalPosition = scrollArea->horizontalScrollBar()->value();
                break;
            }
        }
    }

    /// 恢复拖动开始时的滚动位置，防止滑块手势带动整页。
    void restoreScrollPosition()
    {
        // 判断“m_scrollArea == nullptr”是否成立，成立时执行该分支。
        if (m_scrollArea == nullptr) {
            // 将当前计算或创建结果返回给调用方。
            return;
        }
        // 更新控件数值，使进度或评分显示最新计算结果。
        m_scrollArea->verticalScrollBar()->setValue(m_verticalPosition);
        // 更新控件数值，使进度或评分显示最新计算结果。
        m_scrollArea->horizontalScrollBar()->setValue(m_horizontalPosition);
    }

    // 拖动期间临时保存的祖先滚动区域和位置。
    QScrollArea *m_scrollArea = nullptr;
    // 计算、读取或保存当前步骤所需的数据到 m_verticalPosition。
    int m_verticalPosition = 0;
    // 计算、读取或保存当前步骤所需的数据到 m_horizontalPosition。
    int m_horizontalPosition = 0;
};

class HealthCheckBox final : public QCheckBox
{
public:
    /// 创建带指定文字的健康底线复选框。
    explicit HealthCheckBox(const QString &text, QWidget *parent = nullptr)
        : QCheckBox(text, parent)
    {
    }

protected:
    /// 先绘制原生复选框，再为选中状态叠加高对比度白色勾号。
    void paintEvent(QPaintEvent *event) override
    {
        // 调用 paintEvent 完成本步骤对应的数据处理或界面更新。
        QCheckBox::paintEvent(event);
        // 判断“!isChecked()”是否成立，成立时执行该分支。
        if (!isChecked()) {
            // 将当前计算或创建结果返回给调用方。
            return;
        }

        QStyleOptionButton option;
        // 调用 initStyleOption 完成本步骤对应的数据处理或界面更新。
        initStyleOption(&option);
        // 计算、读取或保存当前步骤所需的数据到 indicator。
        const QRect indicator = style()->subElementRect(
            QStyle::SE_CheckBoxIndicator, &option, this);
        // 创建绘制器 painter，在当前控件或图表场景上绘制图形。
        QPainter painter(this);
        // 启用抗锯齿等绘制优化，提高图形显示质量。
        painter.setRenderHint(QPainter::Antialiasing);
        // 设置画笔，确定后续轮廓线的颜色、宽度和样式。
        painter.setPen(QPen(
            // 指定当前界面文案、对象键或持久化配置键。
            QColor(QStringLiteral("#FFFFFF")), 2.1,
            Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        // 创建矢量路径，用于绘制平滑且可缩放的图形。
        QPainterPath checkPath;
        // 按复选框指示区域的宽高比例确定勾号起点。
        checkPath.moveTo(indicator.left() + indicator.width() * 0.24,
                         // 纵坐标位于指示区域中部偏下位置。
                         indicator.top() + indicator.height() * 0.53);
        // 连接到勾号最低点，形成短边。
        checkPath.lineTo(indicator.left() + indicator.width() * 0.43,
                         // 最低点靠近指示区域底部。
                         indicator.top() + indicator.height() * 0.72);
        // 连接到右上方终点，形成勾号长边。
        checkPath.lineTo(indicator.left() + indicator.width() * 0.78,
                         // 终点位于指示区域上半部分。
                         indicator.top() + indicator.height() * 0.31);
        // 绘制矢量路径，生成勾号或其他自定义形状。
        painter.drawPath(checkPath);
    }
};

}
