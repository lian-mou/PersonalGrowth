#ifndef SETTINGS_SETTINGCONTROLS_H
#define SETTINGS_SETTINGCONTROLS_H

#include <QCheckBox>
#include <QComboBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTime>

class QPaintEvent;
class QWheelEvent;

/// 产品级开关控件，支持鼠标、键盘焦点与禁用状态。
class SettingToggle final : public QCheckBox
{
    Q_OBJECT

public:
    explicit SettingToggle(QWidget *parent = nullptr);

protected:
    /// 将整个开关矩形作为有效点击区域，而不是只响应白色圆点。
    bool hitButton(const QPoint &position) const override;
    /// 绘制轨道、滑块、焦点和禁用状态。
    void paintEvent(QPaintEvent *event) override;
};

/// 设置页时间按钮，使用清晰文本替代原生 QTimeEdit 的上下箭头。
class SettingTimeButton final : public QPushButton
{
    Q_OBJECT

public:
    explicit SettingTimeButton(QWidget *parent = nullptr);

    QTime time() const;
    void setTime(const QTime &time);

signals:
    void timeChanged(const QTime &time);

private:
    void updateText();

    QTime m_time = QTime(21, 0);
};

/// 设置页专用下拉框，统一绘制箭头并阻止页面滚动时误改选项。
class SettingComboBox final : public QComboBox
{
    Q_OBJECT

public:
    explicit SettingComboBox(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
};

/// 时间弹窗专用数字框，禁用原生箭头并阻止滚轮误触。
class SettingSpinBox final : public QSpinBox
{
    Q_OBJECT

public:
    explicit SettingSpinBox(QWidget *parent = nullptr);

protected:
    void wheelEvent(QWheelEvent *event) override;
};

/// 创建统一按钮并通过动态属性保留视觉角色和自动化定位名。
QPushButton *createSettingButton(
    const QString &text,
    const QString &objectName,
    const QString &role = QStringLiteral("secondary"));

#endif // SETTINGS_SETTINGCONTROLS_H
