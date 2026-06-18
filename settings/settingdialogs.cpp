#include "settingdialogs.h"
#include "settingcontrols.h"
#include "settingsstore.h"
#include "ui/theme.h"

#include <QApplication>
#include <QFrame>
#include <QFileDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPushButton>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSignalBlocker>
#include <QSlider>
#include <QVBoxLayout>

#include <cmath>

namespace {

/// 将上传图片裁切成圆形头像；没有有效图片时，使用当前主题色和昵称首字生成占位头像。
QPixmap circularAvatar(const QString &path, const QString &nickname, int size)
{
    QPixmap result(size, size);
    result.fill(Qt::transparent);
    QPainter painter(&result);
    painter.setRenderHint(QPainter::Antialiasing);
    QPainterPath clip;
    clip.addEllipse(QRectF(0, 0, size, size));
    painter.setClipPath(clip);

    QPixmap source(path);
    if (!path.isEmpty() && !source.isNull()) {
        painter.drawPixmap(
            QRect(0, 0, size, size),
            source.scaled(size, size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
    } else {
        painter.fillRect(result.rect(), QApplication::palette().color(QPalette::Highlight));
        painter.setPen(Qt::white);
        QFont font = painter.font();
        font.setPixelSize(size / 2);
        font.setWeight(QFont::DemiBold);
        painter.setFont(font);
        painter.drawText(
            result.rect(),
            Qt::AlignCenter,
            nickname.trimmed().isEmpty() ? QStringLiteral("序") : nickname.trimmed().left(1));
    }
    return result;
}

/// 按 WCAG 相对亮度公式计算两种颜色的对比度，用于阻止不可读的自定义主题组合。
qreal colorContrast(const QColor &first, const QColor &second)
{
    const auto luminance = [](const QColor &color) {
        const auto channel = [](qreal value) {
            return value <= 0.04045
                ? value / 12.92
                : std::pow((value + 0.055) / 1.055, 2.4);
        };
        return 0.2126 * channel(color.redF())
            + 0.7152 * channel(color.greenF())
            + 0.0722 * channel(color.blueF());
    };
    const qreal firstLuminance = luminance(first);
    const qreal secondLuminance = luminance(second);
    const qreal lighter = qMax(firstLuminance, secondLuminance);
    const qreal darker = qMin(firstLuminance, secondLuminance);
    return (lighter + 0.05) / (darker + 0.05);
}

/// 设置弹窗共享 QSS，统一标题栏、输入、按钮、焦点和错误状态。
QString dialogStyle()
{
    return QStringLiteral(R"(
        #SettingDialogRoot {
            background: #F7FBF7;
            border: 1px solid #BFD9C5;
            border-radius: 12px;
        }
        #SettingDialogHeader {
            background: #EDF6EF;
            border-bottom: 1px solid #D7E8DA;
            border-top-left-radius: 12px;
            border-top-right-radius: 12px;
        }
        #SettingDialogTitle {
            color: #24352B;
            font-size: 17px;
            font-weight: 600;
        }
        #SettingDialogDescription {
            color: #5A6D61;
            font-size: 12px;
        }
        #SettingDialogClose {
            color: #506359;
            background: transparent;
            border: none;
            border-radius: 7px;
            font-size: 18px;
        }
        #SettingDialogClose:hover {
            color: #8C4444;
            background: #FDE8E8;
        }
        #SettingFieldLabel {
            color: #314A39;
            font-size: 12px;
            font-weight: 600;
        }
        QLineEdit, QSpinBox {
            min-height: 38px;
            color: #24352B;
            background: #FFFFFF;
            border: 1px solid #BDD8C3;
            border-radius: 8px;
            padding: 0 11px;
            selection-background-color: #A8D5BA;
        }
        QLineEdit:focus, QSpinBox:focus {
            border: 2px solid #4A7C63;
        }
        QComboBox {
            min-height: 38px;
            color: #24352B;
            background: #FFFFFF;
            border: 1px solid #BDD8C3;
            border-radius: 8px;
            padding: 0 38px 0 11px;
        }
        QComboBox:focus {
            border: 2px solid #4A7C63;
        }
        QComboBox::drop-down {
            width: 36px;
            background: transparent;
            border: none;
        }
        QComboBox::down-arrow {
            image: none;
        }
        QComboBox QAbstractItemView {
            color: #24352B;
            background: #FFFFFF;
            border: 1px solid #BDD8C3;
            selection-background-color: #E8F5E9;
            outline: none;
        }
        #SettingDialogError {
            color: #934747;
            background: #FDEAEA;
            border-radius: 7px;
            padding: 7px 9px;
            font-size: 12px;
        }
        #SettingDialogFooter {
            background: #F1F7F2;
            border-top: 1px solid #DCEADF;
            border-bottom-left-radius: 12px;
            border-bottom-right-radius: 12px;
        }
        #SettingDialogRoot QPushButton[settingRole="primary"] {
            min-height: 36px;
            color: #FFFFFF;
            background: #4A7C63;
            border: 1px solid #4A7C63;
            border-radius: 8px;
            padding: 0 16px;
            font-weight: 600;
        }
        #SettingDialogRoot QPushButton[settingRole="primary"]:hover {
            background: #3A7050;
        }
        #SettingDialogRoot QPushButton[settingRole="secondary"] {
            min-height: 36px;
            color: #35694C;
            background: #FFFFFF;
            border: 1px solid #C8E1CE;
            border-radius: 8px;
            padding: 0 16px;
            font-weight: 600;
        }
        #SettingDialogRoot QPushButton[settingRole="secondary"]:hover {
            background: #EAF4EC;
        }
        #SettingDialogRoot QPushButton[settingRole="danger"] {
            min-height: 36px;
            color: #FFFFFF;
            background: #B95C5C;
            border: 1px solid #B95C5C;
            border-radius: 8px;
            padding: 0 16px;
            font-weight: 600;
        }
        #SettingDialogRoot QPushButton[settingRole="danger"]:hover {
            background: #A64C4C;
        }
        #SettingCapabilityCard {
            background: #EEF6F0;
            border-radius: 9px;
        }
        #SettingCapabilityTitle {
            color: #294633;
            font-weight: 600;
        }
        #SettingCapabilityText {
            color: #53675B;
            font-size: 12px;
        }
        #ProfileAvatarPanel {
            background: #EEF6F0;
            border: 1px solid #D7E8DA;
            border-radius: 10px;
        }
        #ProfileAvatarTitle {
            color: #294633;
            font-size: 13px;
            font-weight: 600;
        }
        #ProfileAvatarHint {
            color: #53675B;
            font-size: 12px;
        }
        #ColorPreviewCard {
            background: #EEF6F0;
            border: 1px solid #D7E8DA;
            border-radius: 10px;
        }
        #ColorPreviewSwatch {
            border: 1px solid #BDD8C3;
            border-radius: 9px;
        }
        #ColorPreviewValue {
            color: #294633;
            font-size: 18px;
            font-weight: 600;
        }
        #ColorPresetButton {
            min-width: 38px;
            max-width: 38px;
            min-height: 38px;
            max-height: 38px;
            border: 2px solid #FFFFFF;
            border-radius: 9px;
        }
        #ColorPresetButton:hover {
            border-color: #4A7C63;
        }
        #ColorChannelLabel {
            color: #314A39;
            font-size: 12px;
            font-weight: 600;
        }
        #ColorChannelSlider {
            min-height: 28px;
        }
        #ColorChannelSlider::groove:horizontal {
            height: 7px;
            border-radius: 3px;
        }
        #ColorChannelSlider::handle:horizontal {
            width: 18px;
            margin: -6px 0;
            background: #FFFFFF;
            border: 2px solid #4A7C63;
            border-radius: 9px;
        }
        #SettingTimePreview {
            color: #2D5A3D;
            background: #E8F5E9;
            border-radius: 10px;
            padding: 12px;
            font-size: 24px;
            font-weight: 600;
        }
        QPushButton[settingRole="stepper"] {
            min-width: 38px;
            min-height: 38px;
            max-width: 38px;
            color: #35694C;
            background: #EEF6F0;
            border: 1px solid #BDD8C3;
            border-radius: 8px;
            font-size: 18px;
            font-weight: 600;
        }
        QPushButton[settingRole="stepper"]:hover {
            background: #DFEEE3;
            border-color: #8DB69A;
        }
        QPushButton[settingRole="stepper"]:pressed {
            background: #CFE5D5;
        }
    )");
}

/// 创建带字段标题的垂直输入组。
QWidget *createField(const QString &label, QWidget *editor)
{
    auto *field = new QWidget;
    auto *layout = new QVBoxLayout(field);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);
    auto *fieldLabel = new QLabel(label);
    fieldLabel->setObjectName(QStringLiteral("SettingFieldLabel"));
    layout->addWidget(fieldLabel);
    layout->addWidget(editor);
    return field;
}

}

SettingDialog::SettingDialog(
    const QString &title,
    const QString &description,
    QWidget *parent)
    : QDialog(parent)
{
    // 所有设置弹窗共用无边框容器，保证资料、主题、PIN、版本说明都有一致视觉。
    setObjectName(QStringLiteral("SettingDialogRoot"));
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground, false);
    setModal(true);
    setMinimumWidth(470);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_header = new QWidget;
    m_header->setObjectName(QStringLiteral("SettingDialogHeader"));
    auto *headerLayout = new QHBoxLayout(m_header);
    headerLayout->setContentsMargins(20, 15, 12, 15);
    headerLayout->setSpacing(12);
    auto *heading = new QVBoxLayout;
    heading->setSpacing(3);
    auto *titleLabel = new QLabel(title);
    titleLabel->setObjectName(QStringLiteral("SettingDialogTitle"));
    auto *descriptionLabel = new QLabel(description);
    descriptionLabel->setObjectName(QStringLiteral("SettingDialogDescription"));
    descriptionLabel->setWordWrap(true);
    heading->addWidget(titleLabel);
    heading->addWidget(descriptionLabel);
    auto *closeButton = new QPushButton(QStringLiteral("×"));
    closeButton->setObjectName(QStringLiteral("SettingDialogClose"));
    closeButton->setFixedSize(34, 34);
    closeButton->setCursor(Qt::PointingHandCursor);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::reject);
    headerLayout->addLayout(heading, 1);
    headerLayout->addWidget(closeButton, 0, Qt::AlignTop);
    root->addWidget(m_header);

    auto *body = new QWidget;
    m_bodyLayout = new QVBoxLayout(body);
    m_bodyLayout->setContentsMargins(20, 18, 20, 18);
    m_bodyLayout->setSpacing(14);
    m_errorLabel = new QLabel;
    m_errorLabel->setObjectName(QStringLiteral("SettingDialogError"));
    m_errorLabel->setWordWrap(true);
    m_errorLabel->setVisible(false);
    m_bodyLayout->addWidget(m_errorLabel);
    root->addWidget(body);

    auto *footer = new QWidget;
    footer->setObjectName(QStringLiteral("SettingDialogFooter"));
    m_footerLayout = new QHBoxLayout(footer);
    m_footerLayout->setContentsMargins(20, 13, 20, 13);
    m_footerLayout->setSpacing(10);
    m_footerLayout->addStretch();
    root->addWidget(footer);

    const QString baseStyle = dialogStyle();
    // 保存基础 QSS，主题切换时可以通过 UiTheme::themedStyle 重新映射颜色。
    setProperty("uiThemeBaseStyle", baseStyle);
    setStyleSheet(UiTheme::themedStyle(baseStyle, SettingsStore().load()));
}

QVBoxLayout *SettingDialog::bodyLayout() const
{
    return m_bodyLayout;
}

QHBoxLayout *SettingDialog::footerLayout() const
{
    return m_footerLayout;
}

QLabel *SettingDialog::errorLabel() const
{
    return m_errorLabel;
}

void SettingDialog::showError(const QString &message)
{
    m_errorLabel->setText(message);
    m_errorLabel->setVisible(true);
}

void SettingDialog::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton
        && m_header->geometry().contains(event->position().toPoint())) {
        m_dragging = true;
        m_dragOffset = event->globalPosition().toPoint() - frameGeometry().topLeft();
        event->accept();
        return;
    }
    QDialog::mousePressEvent(event);
}

void SettingDialog::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging) {
        move(event->globalPosition().toPoint() - m_dragOffset);
        event->accept();
        return;
    }
    QDialog::mouseMoveEvent(event);
}

void SettingDialog::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragging = false;
    }
    QDialog::mouseReleaseEvent(event);
}

SettingProfileDialog::SettingProfileDialog(
    const QString &nickname,
    const QString &bio,
    const QString &occupation,
    const QString &location,
    const QString &avatarPath,
    QWidget *parent)
    : SettingDialog(
        QStringLiteral("编辑个人资料"),
        QStringLiteral("这些信息用于设置页和成长摘要，不会公开分享。"),
        parent)
{
    setProperty("dialogKind", QStringLiteral("profile"));
    m_avatarPath = avatarPath;

    // 头像、格式提示和上传操作组成一个完整资料块，避免按钮悬在头像上方造成视觉失衡。
    auto *avatarPanel = new QFrame;
    avatarPanel->setObjectName(QStringLiteral("ProfileAvatarPanel"));
    auto *avatarLayout = new QHBoxLayout(avatarPanel);
    avatarLayout->setContentsMargins(14, 12, 14, 12);
    avatarLayout->setSpacing(14);

    m_avatarPreview = new QLabel;
    m_avatarPreview->setFixedSize(72, 72);
    m_avatarPreview->setObjectName(QStringLiteral("ProfileAvatarPreview"));
    m_avatarPreview->setAlignment(Qt::AlignCenter);

    auto *avatarDescription = new QVBoxLayout;
    avatarDescription->setContentsMargins(0, 0, 0, 0);
    avatarDescription->setSpacing(4);
    auto *avatarTitle = new QLabel(QStringLiteral("个人头像"));
    avatarTitle->setObjectName(QStringLiteral("ProfileAvatarTitle"));
    auto *avatarHint = new QLabel(QStringLiteral("支持 JPG、PNG，建议使用正方形图片"));
    avatarHint->setObjectName(QStringLiteral("ProfileAvatarHint"));
    avatarHint->setWordWrap(true);
    avatarDescription->addWidget(avatarTitle);
    avatarDescription->addWidget(avatarHint);
    avatarDescription->addStretch();

    auto *chooseButton = createSettingButton(
        QStringLiteral("选择头像"), QStringLiteral("ChooseAvatarButton"), QStringLiteral("secondary"));
    chooseButton->setMinimumWidth(112);
    connect(chooseButton, &QPushButton::clicked, this, &SettingProfileDialog::chooseAvatar);

    avatarLayout->addWidget(m_avatarPreview);
    avatarLayout->addLayout(avatarDescription, 1);
    avatarLayout->addWidget(chooseButton, 0, Qt::AlignVCenter);
    bodyLayout()->addWidget(avatarPanel);

    // 各字段分别限制长度，保证卡片摘要和其他引用昵称的页面不会被异常长文本撑坏。
    m_nameEdit = new QLineEdit(nickname);
    m_nameEdit->setObjectName(QStringLiteral("ProfileNameEdit"));
    m_nameEdit->setMaxLength(20);
    m_nameEdit->setPlaceholderText(QStringLiteral("输入希望显示的昵称"));
    m_bioEdit = new QLineEdit(bio);
    m_bioEdit->setObjectName(QStringLiteral("ProfileBioEdit"));
    m_bioEdit->setMaxLength(60);
    m_bioEdit->setPlaceholderText(QStringLiteral("写一句介绍自己或此刻状态的话"));
    m_occupationEdit = new QLineEdit(occupation);
    m_occupationEdit->setObjectName(QStringLiteral("ProfileOccupationEdit"));
    m_occupationEdit->setMaxLength(30);
    m_occupationEdit->setPlaceholderText(QStringLiteral("例如：设计师、学生、自由职业"));
    m_locationEdit = new QLineEdit(location);
    m_locationEdit->setObjectName(QStringLiteral("ProfileLocationEdit"));
    m_locationEdit->setMaxLength(30);
    m_locationEdit->setPlaceholderText(QStringLiteral("例如：杭州"));
    bodyLayout()->addWidget(createField(QStringLiteral("昵称"), m_nameEdit));
    bodyLayout()->addWidget(createField(QStringLiteral("个人签名"), m_bioEdit));
    bodyLayout()->addWidget(createField(QStringLiteral("职业或身份（选填）"), m_occupationEdit));
    bodyLayout()->addWidget(createField(QStringLiteral("所在城市（选填）"), m_locationEdit));

    // 仅在没有上传头像时实时重绘昵称首字，上传图片后继续保持用户选择的图片。
    connect(m_nameEdit, &QLineEdit::textChanged, this, [this]() {
        if (m_avatarPath.isEmpty()) {
            updateAvatarPreview();
        }
    });
    updateAvatarPreview();

    auto *cancelButton = createSettingButton(
        QStringLiteral("取消"),
        QStringLiteral("ProfileCancelButton"),
        QStringLiteral("secondary"));
    auto *saveButton = createSettingButton(
        QStringLiteral("保存资料"),
        QStringLiteral("ProfileSaveButton"),
        QStringLiteral("primary"));
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(saveButton, &QPushButton::clicked, this, &SettingProfileDialog::submit);
    footerLayout()->addWidget(cancelButton);
    footerLayout()->addWidget(saveButton);
    resize(500, sizeHint().height());
}

QString SettingProfileDialog::nickname() const
{
    return m_nameEdit->text().trimmed();
}

QString SettingProfileDialog::bio() const
{
    return m_bioEdit->text().trimmed();
}

QString SettingProfileDialog::occupation() const
{
    return m_occupationEdit->text().trimmed();
}

QString SettingProfileDialog::location() const
{
    return m_locationEdit->text().trimmed();
}

QString SettingProfileDialog::selectedAvatarPath() const
{
    return m_avatarPath;
}

void SettingProfileDialog::submit()
{
    if (nickname().isEmpty()) {
        showError(QStringLiteral("请填写你希望显示的昵称。"));
        m_nameEdit->setFocus();
        return;
    }
    accept();
}

void SettingProfileDialog::chooseAvatar()
{
    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("选择头像"),
        QString(),
        QStringLiteral("图片文件 (*.png *.jpg *.jpeg *.webp *.bmp)"));
    if (path.isEmpty()) {
        return;
    }
    if (QPixmap(path).isNull()) {
        showError(QStringLiteral("无法读取这张图片，请选择有效的图片文件。"));
        return;
    }
    m_avatarPath = path;
    updateAvatarPreview();
}

void SettingProfileDialog::updateAvatarPreview()
{
    m_avatarPreview->setPixmap(circularAvatar(m_avatarPath, nickname(), 72));
}

SettingColorDialog::SettingColorDialog(
    const QColor &initialColor,
    const QString &title,
    QWidget *parent)
    : SettingDialog(
        title,
        QStringLiteral("通过常用色、RGB 数值或 HEX 色值精确调整颜色。"),
        parent)
    , m_color(initialColor.isValid() ? initialColor : QColor(QStringLiteral("#4A7C63")))
{
    setProperty("dialogKind", QStringLiteral("color"));

    // 预览卡片同时展示大色块和标准 HEX 值，让用户在确认前清楚看到最终结果。
    auto *previewCard = new QFrame;
    previewCard->setObjectName(QStringLiteral("ColorPreviewCard"));
    auto *previewLayout = new QHBoxLayout(previewCard);
    previewLayout->setContentsMargins(14, 12, 14, 12);
    previewLayout->setSpacing(14);
    m_preview = new QLabel;
    m_preview->setObjectName(QStringLiteral("ColorPreviewSwatch"));
    m_preview->setFixedSize(82, 58);
    auto *previewCopy = new QVBoxLayout;
    previewCopy->setSpacing(3);
    auto *previewTitle = new QLabel(QStringLiteral("当前颜色"));
    previewTitle->setObjectName(QStringLiteral("SettingFieldLabel"));
    m_colorValue = new QLabel;
    m_colorValue->setObjectName(QStringLiteral("ColorPreviewValue"));
    previewCopy->addWidget(previewTitle);
    previewCopy->addWidget(m_colorValue);
    previewLayout->addWidget(m_preview);
    previewLayout->addLayout(previewCopy, 1);
    bodyLayout()->addWidget(previewCard);

    // 常用色板覆盖应用内三套预设和易读的扩展颜色，点击即可进入精确微调。
    auto *presetLabel = new QLabel(QStringLiteral("常用颜色"));
    presetLabel->setObjectName(QStringLiteral("SettingFieldLabel"));
    bodyLayout()->addWidget(presetLabel);
    auto *presetLayout = new QHBoxLayout;
    presetLayout->setSpacing(9);
    const QStringList presets = {
        QStringLiteral("#4A7C63"), QStringLiteral("#477C91"),
        QStringLiteral("#76658A"), QStringLiteral("#8A5A44"),
        QStringLiteral("#9A6B2F"), QStringLiteral("#A34F67"),
        QStringLiteral("#435A78"), QStringLiteral("#343A40")
    };
    for (const QString &preset : presets) {
        auto *button = new QPushButton;
        button->setObjectName(QStringLiteral("ColorPresetButton"));
        button->setCursor(Qt::PointingHandCursor);
        button->setAccessibleName(QStringLiteral("选择颜色 %1").arg(preset));
        button->setStyleSheet(QStringLiteral(
            "#ColorPresetButton { background: %1; }").arg(preset));
        connect(button, &QPushButton::clicked, this, [this, preset]() {
            applyColor(QColor(preset));
        });
        presetLayout->addWidget(button);
    }
    presetLayout->addStretch();
    bodyLayout()->addLayout(presetLayout);

    // RGB 行共享相同结构和交互范围，滑杆适合快速调整，数值框用于精确输入。
    auto *channels = new QGridLayout;
    channels->setHorizontalSpacing(10);
    channels->setVerticalSpacing(9);
    const QStringList channelNames = {
        QStringLiteral("红色 R"), QStringLiteral("绿色 G"), QStringLiteral("蓝色 B")
    };
    QSlider **sliders[] = {&m_redSlider, &m_greenSlider, &m_blueSlider};
    SettingSpinBox **spins[] = {&m_redSpin, &m_greenSpin, &m_blueSpin};
    for (int row = 0; row < channelNames.size(); ++row) {
        auto *label = new QLabel(channelNames[row]);
        label->setObjectName(QStringLiteral("ColorChannelLabel"));
        *sliders[row] = new QSlider(Qt::Horizontal);
        (*sliders[row])->setObjectName(QStringLiteral("ColorChannelSlider"));
        (*sliders[row])->setRange(0, 255);
        (*spins[row]) = new SettingSpinBox;
        (*spins[row])->setRange(0, 255);
        (*spins[row])->setFixedWidth(72);
        channels->addWidget(label, row, 0);
        channels->addWidget(*sliders[row], row, 1);
        channels->addWidget(*spins[row], row, 2);
        connect(*sliders[row], &QSlider::valueChanged, this, [this, row](int value) {
            SettingSpinBox *spinBoxes[] = {m_redSpin, m_greenSpin, m_blueSpin};
            const QSignalBlocker blocker(spinBoxes[row]);
            spinBoxes[row]->setValue(value);
            updateFromRgb();
        });
        connect(*spins[row], &QSpinBox::valueChanged, this, [this, row](int value) {
            QSlider *channelSliders[] = {m_redSlider, m_greenSlider, m_blueSlider};
            const QSignalBlocker blocker(channelSliders[row]);
            channelSliders[row]->setValue(value);
            updateFromRgb();
        });
    }
    bodyLayout()->addLayout(channels);

    m_hexEdit = new QLineEdit;
    m_hexEdit->setObjectName(QStringLiteral("ColorHexEdit"));
    m_hexEdit->setMaxLength(7);
    m_hexEdit->setPlaceholderText(QStringLiteral("#4A7C63"));
    m_hexEdit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("#?[0-9A-Fa-f]{0,6}")),
        m_hexEdit));
    connect(m_hexEdit, &QLineEdit::editingFinished, this, &SettingColorDialog::updateFromHex);
    bodyLayout()->addWidget(createField(QStringLiteral("HEX 色值"), m_hexEdit));

    auto *cancelButton = createSettingButton(
        QStringLiteral("取消"), QStringLiteral("ColorCancelButton"), QStringLiteral("secondary"));
    auto *confirmButton = createSettingButton(
        QStringLiteral("使用此颜色"), QStringLiteral("ColorConfirmButton"), QStringLiteral("primary"));
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(confirmButton, &QPushButton::clicked, this, &QDialog::accept);
    footerLayout()->addWidget(cancelButton);
    footerLayout()->addWidget(confirmButton);

    applyColor(m_color);
    resize(560, sizeHint().height());
}

QColor SettingColorDialog::selectedColor() const
{
    return m_color;
}

void SettingColorDialog::applyColor(const QColor &color, bool updateEditors)
{
    if (!color.isValid()) {
        return;
    }
    m_color = color;
    const QString hex = m_color.name().toUpper();
    m_preview->setStyleSheet(QStringLiteral(
        "#ColorPreviewSwatch { background: %1; }").arg(hex));
    m_colorValue->setText(hex);

    if (updateEditors) {
        const QSignalBlocker redSliderBlock(m_redSlider);
        const QSignalBlocker greenSliderBlock(m_greenSlider);
        const QSignalBlocker blueSliderBlock(m_blueSlider);
        const QSignalBlocker redSpinBlock(m_redSpin);
        const QSignalBlocker greenSpinBlock(m_greenSpin);
        const QSignalBlocker blueSpinBlock(m_blueSpin);
        const QSignalBlocker hexBlock(m_hexEdit);
        m_redSlider->setValue(m_color.red());
        m_greenSlider->setValue(m_color.green());
        m_blueSlider->setValue(m_color.blue());
        m_redSpin->setValue(m_color.red());
        m_greenSpin->setValue(m_color.green());
        m_blueSpin->setValue(m_color.blue());
        m_hexEdit->setText(hex);
    }
    updateSliderStyles();
}

void SettingColorDialog::updateFromRgb()
{
    applyColor(QColor(
        m_redSpin->value(),
        m_greenSpin->value(),
        m_blueSpin->value()));
}

void SettingColorDialog::updateFromHex()
{
    QString value = m_hexEdit->text().trimmed();
    if (!value.startsWith(QLatin1Char('#'))) {
        value.prepend(QLatin1Char('#'));
    }
    const QColor color(value);
    if (!color.isValid()) {
        showError(QStringLiteral("请输入 6 位有效 HEX 色值，例如 #4A7C63。"));
        return;
    }
    errorLabel()->setVisible(false);
    applyColor(color);
}

void SettingColorDialog::updateSliderStyles()
{
    // 每条轨道仅改变自己的颜色通道，用户无需理解数值也能预判拖动后的结果。
    const QString redStart = QColor(0, m_color.green(), m_color.blue()).name();
    const QString redEnd = QColor(255, m_color.green(), m_color.blue()).name();
    const QString greenStart = QColor(m_color.red(), 0, m_color.blue()).name();
    const QString greenEnd = QColor(m_color.red(), 255, m_color.blue()).name();
    const QString blueStart = QColor(m_color.red(), m_color.green(), 0).name();
    const QString blueEnd = QColor(m_color.red(), m_color.green(), 255).name();
    const auto applyTrack = [](QSlider *slider, const QString &start, const QString &end) {
        slider->setStyleSheet(QStringLiteral(
            "#ColorChannelSlider::groove:horizontal {"
            "background: qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 %1,stop:1 %2);"
            "}").arg(start, end));
    };
    applyTrack(m_redSlider, redStart, redEnd);
    applyTrack(m_greenSlider, greenStart, greenEnd);
    applyTrack(m_blueSlider, blueStart, blueEnd);
}

SettingAppearanceDialog::SettingAppearanceDialog(
    int themeIndex,
    const QString &accentColor,
    const QString &textColor,
    int fontSizeIndex,
    QWidget *parent)
    : SettingDialog(
        QStringLiteral("调整主题"),
        QStringLiteral("选择预设主题，或自定义主色、文字色和界面字号。"),
        parent)
    , m_accentColor(accentColor)
    , m_textColor(textColor)
{
    // 外观弹窗负责“精细主题设置”；一键主题切换则在 SettingPage 里直接循环预设。
    setProperty("dialogKind", QStringLiteral("appearance"));
    m_themeCombo = new SettingComboBox;
    m_themeCombo->setObjectName(QStringLiteral("ThemePresetCombo"));
    m_themeCombo->addItems({
        QStringLiteral("森林绿"),
        QStringLiteral("海雾蓝"),
        QStringLiteral("暮紫"),
        QStringLiteral("自定义")
    });
    // themeIndex 来自 SettingsState::appearanceIndex，决定当前预设或自定义方案。
    m_themeCombo->setCurrentIndex(qBound(0, themeIndex, 3));
    bodyLayout()->addWidget(createField(QStringLiteral("主题方案"), m_themeCombo));

    auto *colors = new QHBoxLayout;
    colors->setSpacing(10);
    m_accentButton = createSettingButton(
        QStringLiteral("选择主色"), QStringLiteral("AccentColorButton"), QStringLiteral("secondary"));
    m_textButton = createSettingButton(
        QStringLiteral("选择文字色"), QStringLiteral("TextColorButton"), QStringLiteral("secondary"));
    connect(m_accentButton, &QPushButton::clicked, this, [this]() { chooseColor(true); });
    connect(m_textButton, &QPushButton::clicked, this, [this]() { chooseColor(false); });
    colors->addWidget(m_accentButton);
    colors->addWidget(m_textButton);
    bodyLayout()->addLayout(colors);

    m_fontSizeCombo = new SettingComboBox;
    m_fontSizeCombo->setObjectName(QStringLiteral("FontSizeCombo"));
    m_fontSizeCombo->addItems({
        QStringLiteral("紧凑 12px"),
        QStringLiteral("标准 13px"),
        QStringLiteral("舒适 15px")
    });
    m_fontSizeCombo->setCurrentIndex(qBound(0, fontSizeIndex, 2));
    bodyLayout()->addWidget(createField(QStringLiteral("界面字号"), m_fontSizeCombo));
    connect(m_themeCombo, &QComboBox::currentIndexChanged, this, [this](int index) {
        // 只有自定义主题允许手动选择主色和文字色，预设主题由 UiTheme 统一映射。
        const bool custom = index == 3;
        m_accentButton->setEnabled(custom);
        m_textButton->setEnabled(custom);
    });

    auto *cancelButton = createSettingButton(
        QStringLiteral("取消"), QStringLiteral("AppearanceCancelButton"), QStringLiteral("secondary"));
    auto *saveButton = createSettingButton(
        QStringLiteral("应用主题"), QStringLiteral("AppearanceSaveButton"), QStringLiteral("primary"));
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(saveButton, &QPushButton::clicked, this, &SettingAppearanceDialog::submit);
    footerLayout()->addWidget(cancelButton);
    footerLayout()->addWidget(saveButton);
    updateColorButtons();
    m_accentButton->setEnabled(themeIndex == 3);
    m_textButton->setEnabled(themeIndex == 3);
    resize(520, sizeHint().height());
}

int SettingAppearanceDialog::themeIndex() const
{
    return m_themeCombo->currentIndex();
}

QString SettingAppearanceDialog::accentColor() const
{
    return m_accentColor;
}

QString SettingAppearanceDialog::textColor() const
{
    return m_textColor;
}

int SettingAppearanceDialog::fontSizeIndex() const
{
    return m_fontSizeCombo->currentIndex();
}

void SettingAppearanceDialog::chooseColor(bool accent)
{
    const QColor current(accent ? m_accentColor : m_textColor);
    SettingColorDialog dialog(
        current,
        accent ? QStringLiteral("选择主色") : QStringLiteral("选择文字色"),
        this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    const QColor selected = dialog.selectedColor();
    if (accent) {
        m_accentColor = selected.name();
    } else {
        m_textColor = selected.name();
    }
    m_themeCombo->setCurrentIndex(3);
    updateColorButtons();
}

void SettingAppearanceDialog::updateColorButtons()
{
    m_accentButton->setText(QStringLiteral("主色  %1").arg(m_accentColor.toUpper()));
    m_textButton->setText(QStringLiteral("文字  %1").arg(m_textColor.toUpper()));
    m_accentButton->setStyleSheet(QStringLiteral(
        "QPushButton { border-bottom: 4px solid %1; }").arg(m_accentColor));
    m_textButton->setStyleSheet(QStringLiteral(
        "QPushButton { border-bottom: 4px solid %1; }").arg(m_textColor));
}

void SettingAppearanceDialog::submit()
{
    // 自定义主题必须先校验颜色可读性，避免保存后按钮或正文看不清。
    if (themeIndex() == 3) {
        const QColor accent(m_accentColor);
        const QColor text(m_textColor);
        if (!accent.isValid() || !text.isValid()) {
            showError(QStringLiteral("请选择有效的主色和文字色。"));
            return;
        }
        if (colorContrast(accent, Qt::white) < 3.0) {
            showError(QStringLiteral("主色过浅，白色按钮文字会难以辨认，请选择更深的颜色。"));
            return;
        }
        if (colorContrast(text, Qt::white) < 4.5) {
            showError(QStringLiteral("文字色过浅，请选择与白色背景对比更明显的颜色。"));
            return;
        }
    }
    accept();
}

SettingPinDialog::SettingPinDialog(bool creatingPin, QWidget *parent)
    : SettingDialog(
        creatingPin ? QStringLiteral("开启隐私锁") : QStringLiteral("关闭隐私锁"),
        creatingPin
            ? QStringLiteral("设置四位数字 PIN，用于进入私密内容前验证。")
            : QStringLiteral("输入当前 PIN，验证成功后关闭隐私锁。"),
        parent)
    , m_creatingPin(creatingPin)
{
    // PIN 弹窗既用于创建隐私锁，也用于关闭隐私锁前的验证。
    setProperty("dialogKind", creatingPin
        ? QStringLiteral("pin-create")
        : QStringLiteral("pin-verify"));
    m_pinEdit = new QLineEdit;
    m_pinEdit->setObjectName(QStringLiteral("PrivacyPinEdit"));
    m_pinEdit->setEchoMode(QLineEdit::Password);
    m_pinEdit->setMaxLength(4);
    m_pinEdit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("[0-9]{0,4}")),
        m_pinEdit));
    m_pinEdit->setPlaceholderText(QStringLiteral("输入 4 位 PIN"));
    bodyLayout()->addWidget(createField(
        creatingPin ? QStringLiteral("设置 PIN") : QStringLiteral("当前 PIN"),
        m_pinEdit));

    if (creatingPin) {
        m_confirmEdit = new QLineEdit;
        m_confirmEdit->setObjectName(QStringLiteral("PrivacyPinConfirmEdit"));
        m_confirmEdit->setEchoMode(QLineEdit::Password);
        m_confirmEdit->setMaxLength(4);
        m_confirmEdit->setValidator(new QRegularExpressionValidator(
            QRegularExpression(QStringLiteral("[0-9]{0,4}")),
            m_confirmEdit));
        m_confirmEdit->setPlaceholderText(QStringLiteral("再次输入 PIN"));
        bodyLayout()->addWidget(createField(QStringLiteral("确认 PIN"), m_confirmEdit));
    }

    auto *cancelButton = createSettingButton(
        QStringLiteral("取消"),
        QStringLiteral("PinCancelButton"),
        QStringLiteral("secondary"));
    auto *confirmButton = createSettingButton(
        creatingPin ? QStringLiteral("开启隐私锁") : QStringLiteral("关闭隐私锁"),
        QStringLiteral("PinConfirmButton"),
        creatingPin ? QStringLiteral("primary") : QStringLiteral("danger"));
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(confirmButton, &QPushButton::clicked, this, &SettingPinDialog::submit);
    footerLayout()->addWidget(cancelButton);
    footerLayout()->addWidget(confirmButton);
    resize(500, sizeHint().height());
}

QString SettingPinDialog::pin() const
{
    return m_pinEdit->text();
}

void SettingPinDialog::submit()
{
    // PIN 只允许四位数字，验证通过后由 SettingsStore 写入 SHA-256 哈希。
    if (!QRegularExpression(QStringLiteral("^\\d{4}$")).match(pin()).hasMatch()) {
        showError(QStringLiteral("请输入完整的四位数字 PIN。"));
        m_pinEdit->setFocus();
        return;
    }
    if (m_creatingPin && pin() != m_confirmEdit->text()) {
        showError(QStringLiteral("两次输入的 PIN 不一致。"));
        m_confirmEdit->setFocus();
        return;
    }
    accept();
}

SettingConfirmDialog::SettingConfirmDialog(
    const QString &title,
    const QString &description,
    const QString &confirmText,
    bool dangerous,
    QWidget *parent)
    : SettingDialog(title, description, parent)
{
    setProperty("dialogKind", QStringLiteral("confirm"));
    auto *notice = new QLabel(
        dangerous
            ? QStringLiteral("此操作会立即应用，请确认你了解影响范围。")
            : QStringLiteral("确认后将立即应用此更改。"));
    notice->setObjectName(QStringLiteral("SettingDialogDescription"));
    notice->setWordWrap(true);
    bodyLayout()->addWidget(notice);

    auto *cancelButton = createSettingButton(
        QStringLiteral("取消"),
        QStringLiteral("ConfirmCancelButton"),
        QStringLiteral("secondary"));
    auto *confirmButton = createSettingButton(
        confirmText,
        QStringLiteral("ConfirmActionButton"),
        dangerous ? QStringLiteral("danger") : QStringLiteral("primary"));
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(confirmButton, &QPushButton::clicked, this, &QDialog::accept);
    footerLayout()->addWidget(cancelButton);
    footerLayout()->addWidget(confirmButton);
    resize(500, sizeHint().height());
}

SettingVersionDialog::SettingVersionDialog(QWidget *parent)
    : SettingDialog(
        QStringLiteral("个人版能力"),
        QStringLiteral("当前版本以本地优先、隐私可控和长期记录为核心。"),
        parent)
{
    setProperty("dialogKind", QStringLiteral("version"));
    const QList<QPair<QString, QString>> capabilities = {
        {QStringLiteral("本地成长记录"), QStringLiteral("个人说明书、行动与复盘数据保存在本机。")},
        {QStringLiteral("隐私与备份"), QStringLiteral("支持 PIN 隐私锁、JSON 导入导出和快速备份。")},
        {QStringLiteral("AI 建议控制"), QStringLiteral("可选择数据范围，也可以完全关闭 AI 读取。")}
    };
    for (const auto &capability : capabilities) {
        auto *card = new QWidget;
        card->setObjectName(QStringLiteral("SettingCapabilityCard"));
        auto *layout = new QVBoxLayout(card);
        layout->setContentsMargins(13, 11, 13, 11);
        layout->setSpacing(3);
        auto *title = new QLabel(capability.first);
        title->setObjectName(QStringLiteral("SettingCapabilityTitle"));
        auto *text = new QLabel(capability.second);
        text->setObjectName(QStringLiteral("SettingCapabilityText"));
        text->setWordWrap(true);
        layout->addWidget(title);
        layout->addWidget(text);
        bodyLayout()->addWidget(card);
    }
    auto *closeButton = createSettingButton(
        QStringLiteral("知道了"),
        QStringLiteral("VersionCloseButton"),
        QStringLiteral("primary"));
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
    footerLayout()->addWidget(closeButton);
    resize(520, sizeHint().height());
}

SettingTimeDialog::SettingTimeDialog(const QTime &time, QWidget *parent)
    : SettingDialog(
        QStringLiteral("修改每日提醒"),
        QStringLiteral("选择一个适合完成行动与复盘的固定时间。"),
        parent)
{
    setProperty("dialogKind", QStringLiteral("time"));
    auto *preview = new QLabel(time.toString(QStringLiteral("HH:mm")));
    preview->setObjectName(QStringLiteral("SettingTimePreview"));
    preview->setAlignment(Qt::AlignCenter);
    bodyLayout()->addWidget(preview);

    auto *selectors = new QHBoxLayout;
    selectors->setSpacing(12);
    m_hourSpin = new SettingSpinBox;
    m_hourSpin->setObjectName(QStringLiteral("ReminderHourSpin"));
    m_hourSpin->setRange(0, 23);
    m_hourSpin->setValue(time.hour());
    m_hourSpin->setSuffix(QStringLiteral(" 时"));
    m_minuteSpin = new SettingSpinBox;
    m_minuteSpin->setObjectName(QStringLiteral("ReminderMinuteSpin"));
    m_minuteSpin->setRange(0, 59);
    m_minuteSpin->setSingleStep(5);
    m_minuteSpin->setValue(time.minute());
    m_minuteSpin->setSuffix(QStringLiteral(" 分"));
    const auto createStepper = [](const QString &label, SettingSpinBox *spinBox) {
        auto *container = new QWidget;
        auto *layout = new QVBoxLayout(container);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(6);
        auto *fieldLabel = new QLabel(label);
        fieldLabel->setObjectName(QStringLiteral("SettingFieldLabel"));
        auto *controls = new QHBoxLayout;
        controls->setContentsMargins(0, 0, 0, 0);
        controls->setSpacing(6);
        auto *decrease = createSettingButton(
            QStringLiteral("−"), label + QStringLiteral("DecreaseButton"), QStringLiteral("stepper"));
        auto *increase = createSettingButton(
            QStringLiteral("+"), label + QStringLiteral("IncreaseButton"), QStringLiteral("stepper"));
        QObject::connect(decrease, &QPushButton::clicked, spinBox, &QSpinBox::stepDown);
        QObject::connect(increase, &QPushButton::clicked, spinBox, &QSpinBox::stepUp);
        controls->addWidget(decrease);
        controls->addWidget(spinBox, 1);
        controls->addWidget(increase);
        layout->addWidget(fieldLabel);
        layout->addLayout(controls);
        return container;
    };
    selectors->addWidget(createStepper(QStringLiteral("小时"), m_hourSpin));
    selectors->addWidget(createStepper(QStringLiteral("分钟"), m_minuteSpin));
    bodyLayout()->addLayout(selectors);

    const auto refreshPreview = [this, preview]() {
        preview->setText(selectedTime().toString(QStringLiteral("HH:mm")));
    };
    connect(m_hourSpin, &QSpinBox::valueChanged, this, refreshPreview);
    connect(m_minuteSpin, &QSpinBox::valueChanged, this, refreshPreview);

    auto *cancelButton = createSettingButton(
        QStringLiteral("取消"),
        QStringLiteral("TimeCancelButton"),
        QStringLiteral("secondary"));
    auto *saveButton = createSettingButton(
        QStringLiteral("保存提醒时间"),
        QStringLiteral("TimeSaveButton"),
        QStringLiteral("primary"));
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(saveButton, &QPushButton::clicked, this, &QDialog::accept);
    footerLayout()->addWidget(cancelButton);
    footerLayout()->addWidget(saveButton);
    resize(500, sizeHint().height());
}

QTime SettingTimeDialog::selectedTime() const
{
    return QTime(m_hourSpin->value(), m_minuteSpin->value());
}
