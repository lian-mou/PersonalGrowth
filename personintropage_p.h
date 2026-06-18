#pragma once

// 个人说明书模块的内部 UI 工具。
// 文件名中的 _p 表示私有实现细节，不属于页面对外接口。

#include "personintropage.h"
#include "ui/metrics.h"

#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDateTime>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QShortcut>
#include <QSlider>
#include <QStackedWidget>
#include <QStyle>
#include <QStyleOptionButton>
#include <QTextDocument>
#include <QTimer>
#include <QVBoxLayout>
#include <QWheelEvent>

#include <functional>

namespace {

/// 创建统一支持自动换行和 objectName 的文本标签。
QLabel *makeLabel(const QString &text, const char *objectName = nullptr)
{
    // 创建 QLabel 对象，并保存引用供后续配置和布局使用。
    auto *label = new QLabel(text);
    // 判断“objectName != nullptr”是否成立，成立时执行该分支。
    if (objectName != nullptr) {
        // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
        label->setObjectName(objectName);
    }
    // 启用文字自动换行，避免长文本被截断。
    label->setWordWrap(true);
    // 将当前计算或创建结果返回给调用方。
    return label;
}

/// 创建统一使用手型光标和 objectName 的按钮。
QPushButton *makeButton(const QString &text, const char *objectName)
{
    // 创建 QPushButton 对象，并保存引用供后续配置和布局使用。
    auto *button = new QPushButton(text);
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    button->setObjectName(objectName);
    // 设置鼠标光标样式，向用户提供可交互提示。
    button->setCursor(Qt::PointingHandCursor);
    // 将当前计算或创建结果返回给调用方。
    return button;
}

/// 返回个人成长系统统一组织名和应用名对应的本地设置对象。
QSettings profileSettings()
{
    // 将当前计算或创建结果返回给调用方。
    return QSettings(QStringLiteral("Sequence"), QStringLiteral("PersonalGrowthSystem"));
}

/// 递归删除动态布局中的控件和子布局，供列表安全重建。
void clearLayout(QLayout *layout)
{
    // 判断“layout == nullptr”是否成立，成立时执行该分支。
    if (layout == nullptr) {
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 循环处理当前数据，直到循环条件不再成立。
    while (auto *item = layout->takeAt(0)) {
        // 判断“auto *childLayout = item->layout()”是否成立，成立时执行该分支。
        if (auto *childLayout = item->layout()) {
            // 清空原有动态内容，准备根据最新数据重新构建界面。
            clearLayout(childLayout);
            // QLayout 同时也是 QLayoutItem；这里只删除布局本身，避免嵌套布局二次释放。
            delete childLayout;
            continue;
        }
        // 判断“auto *widget = item->widget()”是否成立，成立时执行该分支。
        if (auto *widget = item->widget()) {
            // 释放已经从布局中移除的动态对象，避免内存泄漏。
            delete widget;
        }
        // 释放已经从布局中移除的动态对象，避免内存泄漏。
        delete item;
    }
}

/// 根据文本内容调整编辑器高度，并限制最大高度避免页面无限增长。
inline void updateEditorHeight(QPlainTextEdit *editor)
{
    // 判断“editor == nullptr”是否成立，成立时执行该分支。
    if (editor == nullptr) {
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 计算、读取或保存当前步骤所需的数据到 contentHeight。
    const int contentHeight = qRound(editor->document()->size().height()) + 16;
    // 固定控件尺寸，避免内容变化引起布局抖动。
    editor->setFixedHeight(qBound(editor->minimumHeight(), contentHeight, 145));
}

/// 更新状态标签文本和错误属性，并重新应用 QSS 动态样式。
inline void setStatus(QLabel *label, const QString &text, bool error = false)
{
    // 判断“label == nullptr”是否成立，成立时执行该分支。
    if (label == nullptr) {
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 设置动态属性，用于保存业务元数据或驱动 QSS 状态样式。
    label->setProperty("error", error);
    // 更新控件显示文本，使界面反映最新业务状态。
    label->setText(text);
    // 重新应用控件样式，使动态属性变化立即体现在界面上。
    label->style()->unpolish(label);
    // 重新应用控件样式，使动态属性变化立即体现在界面上。
    label->style()->polish(label);
}

}
