#include "settingcontrols.h"
#include "settingdialogs.h"

#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QWheelEvent>

SettingToggle::SettingToggle(QWidget *parent)
    : QCheckBox(parent)
{
    // 固定尺寸让设置行对齐稳定，避免开关文字或状态变化导致布局抖动。
    setFixedSize(46, 26);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    setAccessibleName(QStringLiteral("设置开关"));
}

bool SettingToggle::hitButton(const QPoint &position) const
{
    // QCheckBox 默认只命中 indicator；这里让完整轨道都能切换状态。
    return rect().contains(position);
}

void SettingToggle::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // 从当前主题强调色派生开关的各级状态色，确保未选中和禁用状态也会随主题切换。
    const auto blend = [](const QColor &foreground, const QColor &background, qreal backgroundRatio) {
        const qreal foregroundRatio = 1.0 - backgroundRatio;
        return QColor::fromRgbF(
            foreground.redF() * foregroundRatio + background.redF() * backgroundRatio,
            foreground.greenF() * foregroundRatio + background.greenF() * backgroundRatio,
            foreground.blueF() * foregroundRatio + background.blueF() * backgroundRatio,
            foreground.alphaF() * foregroundRatio + background.alphaF() * backgroundRatio);
    };

    const QColor accent = palette().color(QPalette::Highlight);
    const QColor white = palette().color(QPalette::Base);
    const QColor black = palette().color(QPalette::WindowText);
    const QColor uncheckedTrack = blend(accent, white, 0.82);
    const QColor disabledTrack = blend(accent, white, 0.89);
    const QColor checkedTrack = isEnabled() ? accent : blend(accent, white, 0.38);
    const QColor track = isChecked() ? checkedTrack : (isEnabled() ? uncheckedTrack : disabledTrack);
    const QColor focus = blend(accent, black, 0.18);
    const QColor border = blend(accent, white, 0.60);
    const QColor knobBorder = blend(accent, white, 0.48);

    // 焦点状态使用更深的主题色描边，为键盘导航提供清晰但不过度突出的反馈。
    painter.setPen(hasFocus() ? QPen(focus, 2) : QPen(border, 1));
    painter.setBrush(track);
    painter.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 12, 12);

    // 圆点位置只由选中状态决定，禁用状态仅降低颜色强度，不改变开关语义。
    const int knobX = isChecked() ? width() - 23 : 3;
    painter.setPen(QPen(knobBorder, 1));
    painter.setBrush(isEnabled() ? white : blend(accent, white, 0.96));
    painter.drawEllipse(QRect(knobX, 3, 20, 20));
}

SettingTimeButton::SettingTimeButton(QWidget *parent)
    : QPushButton(parent)
{
    // 时间按钮本质是 QPushButton，点击后打开自定义时间弹窗，而不是直接暴露 QTimeEdit。
    setObjectName(QStringLiteral("ReminderTimeButton"));
    setProperty("settingRole", QStringLiteral("time"));
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(128, 42);
    setAccessibleName(QStringLiteral("修改每日提醒时间"));
    updateText();

    // 点击后打开统一时间选择弹窗，确认后再发出业务变化信号。
    connect(this, &QPushButton::clicked, this, [this]() {
        SettingTimeDialog dialog(m_time, window());
        if (dialog.exec() != QDialog::Accepted) {
            return;
        }
        setTime(dialog.selectedTime());
        emit timeChanged(m_time);
    });
}

QTime SettingTimeButton::time() const
{
    return m_time;
}

void SettingTimeButton::setTime(const QTime &time)
{
    if (!time.isValid() || time == m_time) {
        return;
    }
    m_time = time;
    updateText();
}

void SettingTimeButton::updateText()
{
    setText(QStringLiteral("%1   修改").arg(m_time.toString(QStringLiteral("HH:mm"))));
}

SettingComboBox::SettingComboBox(QWidget *parent)
    : QComboBox(parent)
{
    // 下拉框统一鼠标样式和焦点策略，方便键盘导航和自动化测试定位。
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setMinimumHeight(36);
}

void SettingComboBox::paintEvent(QPaintEvent *event)
{
    QComboBox::paintEvent(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(
        isEnabled() ? palette().color(QPalette::Highlight)
                    : QColor(QStringLiteral("#9AA7A0")),
        1.8,
        Qt::SolidLine,
        Qt::RoundCap,
        Qt::RoundJoin));

    const int centerX = width() - 18;
    const int centerY = height() / 2;
    QPainterPath chevron;
    chevron.moveTo(centerX - 4, centerY - 2);
    chevron.lineTo(centerX, centerY + 2);
    chevron.lineTo(centerX + 4, centerY - 2);
    painter.drawPath(chevron);

    Q_UNUSED(event);
}

void SettingComboBox::wheelEvent(QWheelEvent *event)
{
    // 页面滚动时忽略滚轮，避免鼠标经过下拉框就误改 DeepSeek 模型或主题。
    event->ignore();
}

SettingSpinBox::SettingSpinBox(QWidget *parent)
    : QSpinBox(parent)
{
    // 自定义时间弹窗用按钮步进，所以禁用原生上下箭头以保持视觉统一。
    setButtonSymbols(QAbstractSpinBox::NoButtons);
    setFocusPolicy(Qt::StrongFocus);
    setAlignment(Qt::AlignCenter);
}

void SettingSpinBox::wheelEvent(QWheelEvent *event)
{
    // 忽略滚轮，避免滚动弹窗时误改提醒小时或分钟。
    event->ignore();
}

QPushButton *createSettingButton(
    const QString &text,
    const QString &objectName,
    const QString &role)
{
    // 按钮工厂统一 objectName、视觉角色和最小高度；smoke test 会检查这些属性。
    auto *button = new QPushButton(text);
    button->setObjectName(objectName);
    button->setProperty("settingRole", role);
    button->setCursor(Qt::PointingHandCursor);
    button->setFocusPolicy(Qt::StrongFocus);
    button->setMinimumHeight(36);
    return button;
}
