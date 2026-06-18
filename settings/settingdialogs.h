#ifndef SETTINGS_SETTINGDIALOGS_H
#define SETTINGS_SETTINGDIALOGS_H

#include <QColor>
#include <QDialog>
#include <QPoint>
#include <QTime>

class QHBoxLayout;
class QLabel;
class QLineEdit;
class QMouseEvent;
class QPushButton;
class QSlider;
class SettingComboBox;
class SettingSpinBox;
class QVBoxLayout;

/// 设置中心统一弹窗基类，负责标题栏、内容区、底部操作区和拖动行为。
class SettingDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SettingDialog(
        const QString &title,
        const QString &description,
        QWidget *parent = nullptr);

protected:
    QVBoxLayout *bodyLayout() const;
    QHBoxLayout *footerLayout() const;
    QLabel *errorLabel() const;
    void showError(const QString &message);

    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    QWidget *m_header = nullptr;
    QVBoxLayout *m_bodyLayout = nullptr;
    QHBoxLayout *m_footerLayout = nullptr;
    QLabel *m_errorLabel = nullptr;
    bool m_dragging = false;
    QPoint m_dragOffset;
};

/// 编辑个人资料弹窗，提供输入校验和稳定的读取接口。
class SettingProfileDialog final : public SettingDialog
{
    Q_OBJECT

public:
    explicit SettingProfileDialog(
        const QString &nickname,
        const QString &bio,
        const QString &occupation,
        const QString &location,
        const QString &avatarPath,
        QWidget *parent = nullptr);

    QString nickname() const;
    QString bio() const;
    QString occupation() const;
    QString location() const;
    QString selectedAvatarPath() const;

private:
    /// 校验必填资料并在通过后关闭弹窗。
    void submit();
    /// 打开本地图片选择器，并保存本次会话选择的头像路径。
    void chooseAvatar();
    /// 根据图片路径或昵称首字重绘头像预览。
    void updateAvatarPreview();

    QLineEdit *m_nameEdit = nullptr;
    QLineEdit *m_bioEdit = nullptr;
    QLineEdit *m_occupationEdit = nullptr;
    QLineEdit *m_locationEdit = nullptr;
    QLabel *m_avatarPreview = nullptr;
    QString m_avatarPath;
};

/// 应用内主题色选择器，提供实时预览、常用色板、RGB 调整和 HEX 精确输入。
class SettingColorDialog final : public SettingDialog
{
    Q_OBJECT

public:
    explicit SettingColorDialog(
        const QColor &initialColor,
        const QString &title,
        QWidget *parent = nullptr);

    QColor selectedColor() const;

private:
    /// 根据当前颜色同步预览、滑杆、数值框和 HEX 输入。
    void applyColor(const QColor &color, bool updateEditors = true);
    /// 从三个 RGB 控件读取颜色并刷新预览。
    void updateFromRgb();
    /// 校验 HEX 文本并在有效时更新其他控件。
    void updateFromHex();
    /// 更新三条滑杆的色彩轨道，使其能够预览当前通道变化。
    void updateSliderStyles();

    QColor m_color;
    QLabel *m_preview = nullptr;
    QLabel *m_colorValue = nullptr;
    QLineEdit *m_hexEdit = nullptr;
    QSlider *m_redSlider = nullptr;
    QSlider *m_greenSlider = nullptr;
    QSlider *m_blueSlider = nullptr;
    SettingSpinBox *m_redSpin = nullptr;
    SettingSpinBox *m_greenSpin = nullptr;
    SettingSpinBox *m_blueSpin = nullptr;
};

/// 外观编辑弹窗，提供主题预设、自定义颜色和界面字号设置。
class SettingAppearanceDialog final : public SettingDialog
{
    Q_OBJECT

public:
    explicit SettingAppearanceDialog(
        int themeIndex,
        const QString &accentColor,
        const QString &textColor,
        int fontSizeIndex,
        QWidget *parent = nullptr);

    int themeIndex() const;
    QString accentColor() const;
    QString textColor() const;
    int fontSizeIndex() const;

private:
    void chooseColor(bool accent);
    void updateColorButtons();
    void submit();

    SettingComboBox *m_themeCombo = nullptr;
    SettingComboBox *m_fontSizeCombo = nullptr;
    QPushButton *m_accentButton = nullptr;
    QPushButton *m_textButton = nullptr;
    QString m_accentColor;
    QString m_textColor;
};

/// 隐私锁 PIN 弹窗，可用于设置或验证四位数字 PIN。
class SettingPinDialog final : public SettingDialog
{
    Q_OBJECT

public:
    explicit SettingPinDialog(bool creatingPin, QWidget *parent = nullptr);

    QString pin() const;

private:
    void submit();

    bool m_creatingPin = false;
    QLineEdit *m_pinEdit = nullptr;
    QLineEdit *m_confirmEdit = nullptr;
};

/// 产品级确认弹窗，替代系统 QMessageBox 的默认皮肤。
class SettingConfirmDialog final : public SettingDialog
{
    Q_OBJECT

public:
    explicit SettingConfirmDialog(
        const QString &title,
        const QString &description,
        const QString &confirmText,
        bool dangerous,
        QWidget *parent = nullptr);
};

/// 版本与能力说明弹窗，使用结构化能力列表。
class SettingVersionDialog final : public SettingDialog
{
    Q_OBJECT

public:
    explicit SettingVersionDialog(QWidget *parent = nullptr);
};

/// 每日提醒时间选择弹窗，提供明确的小时与分钟控件。
class SettingTimeDialog final : public SettingDialog
{
    Q_OBJECT

public:
    explicit SettingTimeDialog(const QTime &time, QWidget *parent = nullptr);

    QTime selectedTime() const;

private:
    SettingSpinBox *m_hourSpin = nullptr;
    SettingSpinBox *m_minuteSpin = nullptr;
};

#endif // SETTINGS_SETTINGDIALOGS_H
