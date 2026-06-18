#pragma once

// 价值观页专用排序控件，仅供实现文件使用。
// 通过稳定的 value 标识追踪拖动项，避免列表重排后依赖失效的行号。

#include "../personintropage_p.h"

namespace {

class ValuePriorityList final : public QListWidget
{
public:
    /// 创建支持自定义拖动排序反馈的价值优先级列表。
    explicit ValuePriorityList(QWidget *parent = nullptr)
        : QListWidget(parent)
    {
    }

    /// 拖动结束后回调业务层保存源行和目标行。
    std::function<void(int, int)> moveRequested;
    /// 拖动状态变化时回调业务层更新提示文案。
    std::function<void(const QString &, bool)> dragStatusChanged;

protected:
    /// 记录按下项的稳定 value 标识和鼠标起点。
    void mousePressEvent(QMouseEvent *event) override
    {
        // 计算或读取本步骤需要的 mousePressEvent，供后续判断和界面更新使用。
        QListWidget::mousePressEvent(event);
        // 计算、读取或保存当前步骤所需的数据到 pressedItem。
        auto *pressedItem = itemAt(event->position().toPoint());
        // 更新成员 m_draggedValue，供后续事件回调持续使用。
        m_draggedValue = pressedItem == nullptr
            ? QString()
            : pressedItem->data(Qt::UserRole).toString();
        // 更新成员 m_pressPosition，供后续事件回调持续使用。
        m_pressPosition = event->position().toPoint();
        // 更新成员 m_dragging，供后续事件回调持续使用。
        m_dragging = false;
        // 更新成员 m_insertSlot，供后续事件回调持续使用。
        m_insertSlot = -1;
    }

    /// 超过系统拖动阈值后进入排序状态，并持续计算插入槽位。
    void mouseMoveEvent(QMouseEvent *event) override
    {
        // 判断“!(event->buttons() & Qt::LeftButton) || m_draggedValue.isEm...”是否成立，成立时执行该分支。
        if (!(event->buttons() & Qt::LeftButton) || m_draggedValue.isEmpty()) {
            // 计算或读取本步骤需要的 mouseMoveEvent，供后续判断和界面更新使用。
            QListWidget::mouseMoveEvent(event);
            // 将当前计算或创建结果返回给调用方。
            return;
        }
        // 判断“!m_dragging”是否成立，成立时执行该分支。
        if (!m_dragging
            && (event->position().toPoint() - m_pressPosition).manhattanLength()
                < QApplication::startDragDistance()) {
            // 将当前计算或创建结果返回给调用方。
            return;
        }
        // 更新成员 m_dragging，供后续事件回调持续使用。
        m_dragging = true;
        // 设置鼠标光标样式，向用户提供可交互提示。
        viewport()->setCursor(Qt::ClosedHandCursor);
        // 计算、读取或保存当前步骤所需的数据到 insertSlot。
        const int insertSlot = insertionSlotForPosition(event->position().toPoint());
        // 判断“insertSlot != m_insertSlot”是否成立，成立时执行该分支。
        if (insertSlot != m_insertSlot) {
            // 更新成员 m_insertSlot，供后续事件回调持续使用。
            m_insertSlot = insertSlot;
            // 请求 Qt 在下一次绘制周期重绘当前控件。
            viewport()->update();
            // 判断“dragStatusChanged”是否成立，成立时执行该分支。
            if (dragStatusChanged) {
                dragStatusChanged(
                    QStringLiteral("松开后放到第 %1 位").arg(finalTargetRow() + 1),
                    true);
            }
        }
        // 接受当前输入事件，阻止事件继续传播。
        event->accept();
    }

    /// 计算最终目标行、通知业务层保存顺序并清理拖动状态。
    void mouseReleaseEvent(QMouseEvent *event) override
    {
        // 判断“!m_dragging || m_draggedValue.isEmpty()”是否成立，成立时执行该分支。
        if (!m_dragging || m_draggedValue.isEmpty()) {
            // 计算或读取本步骤需要的 mouseReleaseEvent，供后续判断和界面更新使用。
            QListWidget::mouseReleaseEvent(event);
            // 清空旧内容或旧选择，避免与新数据混合。
            m_draggedValue.clear();
            // 更新成员 m_insertSlot，供后续事件回调持续使用。
            m_insertSlot = -1;
            // 将当前计算或创建结果返回给调用方。
            return;
        }

        // 接受当前输入事件，阻止事件继续传播。
        event->accept();
        // 设置鼠标光标样式，向用户提供可交互提示。
        viewport()->unsetCursor();
        // 计算、读取或保存当前步骤所需的数据到 sourceRow。
        int sourceRow = -1;
        // 遍历当前数据集合，对每个元素执行相同处理。
        for (int row = 0; row < count(); ++row) {
            // 判断“item(row)->data(Qt::UserRole).toString() == m_draggedValue”是否成立，成立时执行该分支。
            if (item(row)->data(Qt::UserRole).toString() == m_draggedValue) {
                sourceRow = row;
                break;
            }
        }
        // 更新成员 m_insertSlot，供后续事件回调持续使用。
        m_insertSlot = insertionSlotForPosition(event->position().toPoint());
        // 计算、读取或保存当前步骤所需的数据到 targetRow。
        const int targetRow = finalTargetRow();
        // 判断“moveRequested && sourceRow >= 0 && targetRow >= 0”是否成立，成立时执行该分支。
        if (moveRequested && sourceRow >= 0 && targetRow >= 0) {
            // 调用 moveRequested 完成本步骤对应的数据处理或界面更新。
            moveRequested(sourceRow, targetRow);
        }
        // 判断“dragStatusChanged”是否成立，成立时执行该分支。
        if (dragStatusChanged) {
            // 指定当前界面文案、对象键或持久化配置键。
            dragStatusChanged(QStringLiteral("拖动标签调整顺序，松开自动保存"), false);
        }
        // 更新成员 m_dragging，供后续事件回调持续使用。
        m_dragging = false;
        // 清空旧内容或旧选择，避免与新数据混合。
        m_draggedValue.clear();
        // 更新成员 m_insertSlot，供后续事件回调持续使用。
        m_insertSlot = -1;
        // 请求 Qt 在下一次绘制周期重绘当前控件。
        viewport()->update();
    }

    /// 在拖动时允许使用 Esc 取消本次排序。
    void keyPressEvent(QKeyEvent *event) override
    {
        // 判断“event->key() == Qt::Key_Escape && m_dragging”是否成立，成立时执行该分支。
        if (event->key() == Qt::Key_Escape && m_dragging) {
            // 设置鼠标光标样式，向用户提供可交互提示。
            viewport()->unsetCursor();
            // 更新成员 m_dragging，供后续事件回调持续使用。
            m_dragging = false;
            // 清空旧内容或旧选择，避免与新数据混合。
            m_draggedValue.clear();
            // 更新成员 m_insertSlot，供后续事件回调持续使用。
            m_insertSlot = -1;
            // 请求 Qt 在下一次绘制周期重绘当前控件。
            viewport()->update();
            // 判断“dragStatusChanged”是否成立，成立时执行该分支。
            if (dragStatusChanged) {
                // 指定当前界面文案、对象键或持久化配置键。
                dragStatusChanged(QStringLiteral("已取消排序"), false);
            }
            // 接受当前输入事件，阻止事件继续传播。
            event->accept();
            // 将当前计算或创建结果返回给调用方。
            return;
        }
        // 计算或读取本步骤需要的 keyPressEvent，供后续判断和界面更新使用。
        QListWidget::keyPressEvent(event);
    }

    /// 在列表上绘制插入线和“放到第 N 位”的反馈徽标。
    void paintEvent(QPaintEvent *event) override
    {
        // 计算或读取本步骤需要的 paintEvent，供后续判断和界面更新使用。
        QListWidget::paintEvent(event);
        // 判断“!m_dragging || m_insertSlot < 0 || count() == 0”是否成立，成立时执行该分支。
        if (!m_dragging || m_insertSlot < 0 || count() == 0) {
            // 将当前计算或创建结果返回给调用方。
            return;
        }

        // 计算、读取或保存当前步骤所需的数据到 lineY。
        int lineY = 2;
        // 判断“m_insertSlot >= count()”是否成立，成立时执行该分支。
        if (m_insertSlot >= count()) {
            lineY = visualItemRect(item(count() - 1)).bottom() + spacing() / 2;
        } else {
            lineY = visualItemRect(item(m_insertSlot)).top() - spacing() / 2;
        }

        // 创建绘制器 painter，在当前控件或图表场景上绘制图形。
        QPainter painter(viewport());
        // 启用抗锯齿等绘制优化，提高图形显示质量。
        painter.setRenderHint(QPainter::Antialiasing);
        // 指定当前界面文案、对象键或持久化配置键。
        const QColor accent(QStringLiteral("#3A7050"));
        // 设置画笔，确定后续轮廓线的颜色、宽度和样式。
        painter.setPen(QPen(accent, 3, Qt::SolidLine, Qt::RoundCap));
        // 绘制直线，形成轴线、插入提示线或装饰线。
        painter.drawLine(8, lineY, viewport()->width() - 8, lineY);
        // 设置画刷，确定后续图形内部的填充颜色。
        painter.setBrush(accent);
        // 设置画笔，确定后续轮廓线的颜色、宽度和样式。
        painter.setPen(Qt::NoPen);
        // 绘制圆形图元，形成滑块手柄或位置标记。
        painter.drawEllipse(QPoint(8, lineY), 4, 4);

        // 计算、读取或保存当前步骤所需的数据到 badgeText。
        const QString badgeText = QStringLiteral("放到第 %1 位").arg(finalTargetRow() + 1);
        const QFontMetrics metrics(font());
        // 计算、读取或保存当前步骤所需的数据到 badgeWidth。
        const int badgeWidth = metrics.horizontalAdvance(badgeText) + 20;
        // 计算或读取本步骤需要的 badgeRect，供后续判断和界面更新使用。
        const QRect badgeRect(
            viewport()->width() - badgeWidth - 10,
            qBound(4, lineY - 15, viewport()->height() - 30),
            badgeWidth,
            28);
        // 设置画刷，确定后续图形内部的填充颜色。
        painter.setBrush(QColor(QStringLiteral("#E8F5E9")));
        // 设置画笔，确定后续轮廓线的颜色、宽度和样式。
        painter.setPen(QPen(QColor(QStringLiteral("#8DB79A")), 1));
        // 绘制圆角矩形，形成当前控件的轨道或背景区域。
        painter.drawRoundedRect(badgeRect, 7, 7);
        // 设置画笔，确定后续轮廓线的颜色、宽度和样式。
        painter.setPen(QColor(QStringLiteral("#2D5A3D")));
        // 在目标矩形中绘制当前提示文字。
        painter.drawText(badgeRect, Qt::AlignCenter, badgeText);
    }

private:
    /// 通过稳定 value 查找被拖动项当前所在行。
    int draggedSourceRow() const
    {
        // 遍历当前数据集合，对每个元素执行相同处理。
        for (int row = 0; row < count(); ++row) {
            // 判断“item(row)->data(Qt::UserRole).toString() == m_draggedValue”是否成立，成立时执行该分支。
            if (item(row)->data(Qt::UserRole).toString() == m_draggedValue) {
                // 将当前计算或创建结果返回给调用方。
                return row;
            }
        }
        // 将当前计算或创建结果返回给调用方。
        return -1;
    }

    /// 根据鼠标纵坐标计算位于两个列表项之间的插入槽位。
    int insertionSlotForPosition(const QPoint &position) const
    {
        // 判断“count() == 0”是否成立，成立时执行该分支。
        if (count() == 0) {
            // 将当前计算或创建结果返回给调用方。
            return -1;
        }
        // 判断“position.y() <= visualItemRect(item(0)).center().y()”是否成立，成立时执行该分支。
        if (position.y() <= visualItemRect(item(0)).center().y()) {
            // 将当前计算或创建结果返回给调用方。
            return 0;
        }
        // 遍历当前数据集合，对每个元素执行相同处理。
        for (int row = 0; row < count(); ++row) {
            // 判断“position.y() < visualItemRect(item(row)).center().y()”是否成立，成立时执行该分支。
            if (position.y() < visualItemRect(item(row)).center().y()) {
                // 将当前计算或创建结果返回给调用方。
                return row;
            }
        }
        // 将当前计算或创建结果返回给调用方。
        return count();
    }

    /// 把插入槽位换算成移除源项后的最终目标行。
    int finalTargetRow() const
    {
        // 计算、读取或保存当前步骤所需的数据到 sourceRow。
        const int sourceRow = draggedSourceRow();
        // 判断“sourceRow < 0 || m_insertSlot < 0”是否成立，成立时执行该分支。
        if (sourceRow < 0 || m_insertSlot < 0) {
            // 将当前计算或创建结果返回给调用方。
            return -1;
        }
        // 计算、读取或保存当前步骤所需的数据到 targetRow。
        int targetRow = m_insertSlot;
        // 判断“sourceRow < targetRow”是否成立，成立时执行该分支。
        if (sourceRow < targetRow) {
            --targetRow;
        }
        // 将当前计算或创建结果返回给调用方。
        return qBound(0, targetRow, count() - 1);
    }

    // 当前拖动项及手势状态。
    QString m_draggedValue;
    // 计算或读取本步骤需要的 m_pressPosition，供后续判断和界面更新使用。
    QPoint m_pressPosition;
    // 计算、读取或保存当前步骤所需的数据到 m_dragging。
    bool m_dragging = false;
    // 计算、读取或保存当前步骤所需的数据到 m_insertSlot。
    int m_insertSlot = -1;
};

}
