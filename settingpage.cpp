#include "settingpage.h"
#include "settings/settingcontrols.h"
#include "settings/settingdialogs.h"
#include "settings/reminderservice.h"
#include "settings/settingspaths.h"
#include "ui/metrics.h"
#include "ui/theme.h"

#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QDesktopServices>
#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QStandardPaths>
#include <QStyle>
#include <QStyleHints>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

namespace {

/// 创建设置卡片并统一内边距、间距和对象名。
QVBoxLayout *createCardLayout(QWidget *card)
{
    card->setObjectName(QStringLiteral("SettingCard"));
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(13);
    return layout;
}

/// 创建卡片标题，保持所有设置分组的层级一致。
QLabel *createSectionTitle(const QString &text)
{
    auto *label = new QLabel(text);
    label->setObjectName(QStringLiteral("SettingCardTitle"));
    return label;
}

/// 创建可换行的次要说明文字。
QLabel *createSecondaryLabel(const QString &text)
{
    auto *label = new QLabel(text);
    label->setObjectName(QStringLiteral("SettingSecondary"));
    label->setWordWrap(true);
    return label;
}

/// 组合标题、描述和右侧控件，减少重复布局代码。
QWidget *createBaseRow(
    const QString &title,
    const QString &description,
    QWidget *control)
{
    auto *row = new QWidget;
    row->setObjectName(QStringLiteral("SettingRow"));
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 7, 0, 7);
    layout->setSpacing(16);

    auto *textLayout = new QVBoxLayout;
    textLayout->setSpacing(3);
    auto *titleLabel = new QLabel(title);
    titleLabel->setObjectName(QStringLiteral("SettingRowTitle"));
    textLayout->addWidget(titleLabel);
    textLayout->addWidget(createSecondaryLabel(description));

    layout->addLayout(textLayout, 1);
    layout->addWidget(control, 0, Qt::AlignVCenter);
    return row;
}

QPixmap profileAvatar(const QString &path, const QString &nickname, int size)
{
    QPixmap result(size, size);
    result.fill(Qt::transparent);
    QPainter painter(&result);
    painter.setRenderHint(QPainter::Antialiasing);
    QPainterPath clip;
    clip.addEllipse(QRectF(0, 0, size, size));
    painter.setClipPath(clip);
    const QPixmap source(path);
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

}

SettingPage::SettingPage(
    ReminderService *reminderService,
    QWidget *parent)
    : QWidget(parent)
    , m_state(m_store.load())
    , m_reminderService(reminderService)
{
    if (m_reminderService == nullptr) {
        m_reminderService = new ReminderService(this);
    }
    connect(
        m_reminderService,
        &ReminderService::playbackFailed,
        this,
        [this](const QString &message) {
            showFeedback(message, false);
        });
    connect(
        m_reminderService,
        &ReminderService::reminderTriggered,
        this,
        [this]() {
            showFeedback(QStringLiteral("到时间了，回顾一下今天的行动"));
        });
    connect(
        m_reminderService,
        &ReminderService::previewStateChanged,
        this,
        &SettingPage::updatePreviewPopup);
    setObjectName(QStringLiteral("SettingPage"));
    buildUi();
    connectSignals();
    applyStateToUi();
}

void SettingPage::buildUi()
{
    auto *pageLayout = new QVBoxLayout(this);
    pageLayout->setContentsMargins(0, 0, 0, 0);

    auto *scrollArea = new QScrollArea;
    scrollArea->setObjectName(QStringLiteral("SettingScrollArea"));
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *content = new QWidget;
    content->setObjectName(QStringLiteral("SettingContent"));
    content->setMinimumWidth(780);
    auto *rootLayout = new QVBoxLayout(content);
    rootLayout->setContentsMargins(
        UiMetrics::PageHorizontal,
        UiMetrics::PageTop,
        UiMetrics::PageHorizontal,
        UiMetrics::PageBottom);
    rootLayout->setSpacing(UiMetrics::SectionGap);

    buildHeader(rootLayout);
    buildColumns(rootLayout);
    rootLayout->addStretch();

    scrollArea->setWidget(content);
    pageLayout->addWidget(scrollArea);

    setStyleSheet(R"(
        #SettingPage, #SettingContent, #SettingScrollArea,
        #SettingScrollArea > QWidget > QWidget {
            background: #F0F7F0;
        }
        #SettingScrollArea {
            border: none;
        }
        #SettingPageTitle {
            color: #24352B;
            font-size: 21px;
            font-weight: 600;
        }
        #SettingCard {
            background: #FFFFFF;
            border: 1px solid #C8E6C9;
            border-radius: 11px;
        }
        #SettingCardTitle {
            color: #24352B;
            font-size: 15px;
            font-weight: 600;
        }
        #SettingSecondary {
            color: #52675B;
            font-size: 12px;
        }
        #SettingRow {
            border-bottom: 1px solid #E1ECE4;
        }
        #SettingRowTitle, #SettingProfileName {
            color: #263E2E;
            font-size: 13px;
            font-weight: 600;
        }
        #SettingAvatar {
            color: #FFFFFF;
            background: #4A7C63;
            border-radius: 34px;
            font-size: 23px;
            font-weight: 600;
        }
        QPushButton[settingRole="primary"] {
            color: #FFFFFF;
            background: #4A7C63;
            border: 1px solid #4A7C63;
            border-radius: 8px;
            padding: 0 14px;
            font-weight: 600;
        }
        QPushButton[settingRole="primary"]:hover {
            background: #3A7050;
            border-color: #3A7050;
        }
        QPushButton[settingRole="primary"]:pressed {
            background: #2D5A3D;
        }
        QPushButton[settingRole="secondary"] {
            color: #35694C;
            background: #EAF4EC;
            border: 1px solid #D7E8DA;
            border-radius: 8px;
            padding: 0 13px;
            font-weight: 600;
        }
        QPushButton[settingRole="secondary"]:hover {
            background: #DDEEE1;
            border-color: #C8E1CE;
        }
        QPushButton[settingRole="secondary"]:pressed {
            background: #CFE5D5;
        }
        QPushButton[settingRole="ghost"] {
            color: #3D684D;
            background: transparent;
            border: 1px solid #C8E6C9;
            border-radius: 8px;
            padding: 0 13px;
        }
        QPushButton[settingRole="ghost"]:hover {
            background: #F1F7F2;
        }
        QPushButton[settingRole="danger"] {
            color: #964A4A;
            background: #FDEEEE;
            border: 1px solid #F2D1D1;
            border-radius: 8px;
            padding: 0 13px;
            font-weight: 600;
        }
        QPushButton[settingRole="danger"]:hover {
            background: #F9DDDD;
        }
        QPushButton:focus, QComboBox:focus, QLineEdit:focus {
            border: 2px solid #4A7C63;
        }
        QPushButton:disabled {
            color: #89958D;
            background: #EDF1EE;
            border-color: #E1E7E3;
        }
        QComboBox {
            min-height: 34px;
            color: #2E4435;
            background: #FFFFFF;
            border: 1px solid #BEDDC4;
            border-radius: 8px;
            padding: 0 38px 0 12px;
        }
        QComboBox:hover {
            background: #F8FCF9;
            border-color: #91B99B;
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
            color: #2E4435;
            background: #FFFFFF;
            border: 1px solid #BEDDC4;
            border-radius: 8px;
            padding: 5px;
            selection-color: #24462F;
            selection-background-color: #E8F5E9;
            outline: none;
        }
        QPushButton[settingRole="time"] {
            min-height: 40px;
            color: #294633;
            background: #FFFFFF;
            border: 1px solid #B8D8C0;
            border-radius: 9px;
            padding: 0 12px;
            font-weight: 600;
            text-align: center;
        }
        QPushButton[settingRole="time"]:hover {
            color: #2D5A3D;
            background: #EFF7F1;
            border-color: #78A889;
        }
        QPushButton[settingRole="time"]:pressed {
            background: #E1F0E5;
        }
        #SettingMetric {
            background: #F2F7F3;
            border-radius: 8px;
        }
        #SettingMetricValue {
            color: #24462F;
            font-size: 16px;
            font-weight: 600;
        }
        #SettingFeedback {
            color: #35694C;
            background: #E4F2E7;
            border-radius: 8px;
            padding: 8px 12px;
            font-size: 12px;
        }
        #SettingFeedback[success="false"] {
            color: #8C4444;
            background: #FDE8E8;
        }
        #SoundPreviewPopup {
            background: #FFFFFF;
            border: 1px solid #BEDDC4;
            border-radius: 10px;
        }
        #SoundPreviewTitle {
            color: #24352B;
            font-size: 13px;
            font-weight: 600;
        }
        #SoundPreviewStatus {
            color: #52675B;
            font-size: 11px;
        }
        #SettingSuccessBadge {
            color: #2F6D48;
            background: #E6F3E9;
            border-radius: 7px;
            padding: 5px 9px;
            font-weight: 600;
        }
        #SettingPlan {
            color: #4A7C63;
            font-size: 23px;
            font-weight: 600;
        }
        #SettingSecurityCard {
            background: #2D5A3D;
            border-radius: 11px;
        }
        #SettingSecurityTitle {
            color: #CDE5D4;
            font-size: 14px;
            font-weight: 600;
        }
        #SettingSecurityText {
            color: #FFFFFF;
            font-size: 12px;
        }
        #SettingHealthValue {
            color: #3D7A54;
            font-weight: 600;
        }
        #SettingDangerZone {
            background: #FFF9F9;
            border: 1px solid #F1D7D7;
            border-radius: 9px;
        }
    )");
    setProperty("uiThemeBaseStyle", styleSheet());
}

void SettingPage::buildHeader(QVBoxLayout *rootLayout)
{
    auto *header = new QHBoxLayout;
    auto *titles = new QVBoxLayout;
    titles->setSpacing(3);

    auto *title = new QLabel(QStringLiteral("设置中心"));
    title->setObjectName(QStringLiteral("SettingPageTitle"));
    titles->addWidget(title);
    titles->addWidget(createSecondaryLabel(
        QStringLiteral("管理提醒、外观、数据安全与本地备份")));

    m_feedbackLabel = new QLabel;
    m_feedbackLabel->setObjectName(QStringLiteral("SettingFeedback"));
    m_feedbackLabel->setVisible(false);

    header->addLayout(titles);
    header->addStretch();
    header->addWidget(m_feedbackLabel, 0, Qt::AlignVCenter);
    rootLayout->addLayout(header);
}

void SettingPage::buildColumns(QVBoxLayout *rootLayout)
{
    auto *columns = new QHBoxLayout;
    columns->setSpacing(UiMetrics::SectionGap);

    auto *mainColumn = new QVBoxLayout;
    mainColumn->setSpacing(UiMetrics::SectionGap);
    mainColumn->addWidget(createProfileSection());
    mainColumn->addWidget(createPreferenceSection());
    mainColumn->addWidget(createDataSection());
    mainColumn->addStretch();

    auto *sideColumn = new QVBoxLayout;
    sideColumn->setSpacing(UiMetrics::SectionGap);
    sideColumn->addWidget(createSyncSection());
    sideColumn->addWidget(createAccountSection());
    sideColumn->addWidget(createSecuritySection());
    sideColumn->addWidget(createHealthSection());
    sideColumn->addStretch();

    columns->addLayout(mainColumn, 7);
    columns->addLayout(sideColumn, 3);
    rootLayout->addLayout(columns);
}

QWidget *SettingPage::createProfileSection()
{
    auto *card = new QWidget;
    auto *layout = createCardLayout(card);
    layout->addWidget(createSectionTitle(QStringLiteral("个人资料")));

    auto *row = new QHBoxLayout;
    row->setSpacing(16);
    m_avatarLabel = new QLabel;
    m_avatarLabel->setObjectName(QStringLiteral("SettingAvatar"));
    m_avatarLabel->setFixedSize(68, 68);
    m_avatarLabel->setAlignment(Qt::AlignCenter);

    auto *profileText = new QVBoxLayout;
    profileText->setSpacing(4);
    m_nameLabel = new QLabel;
    m_nameLabel->setObjectName(QStringLiteral("SettingProfileName"));
    m_profileMetaLabel = createSecondaryLabel(QString());
    profileText->addStretch();
    profileText->addWidget(m_nameLabel);
    profileText->addWidget(m_profileMetaLabel);
    profileText->addStretch();

    auto *editButton = createSettingButton(
        QStringLiteral("编辑资料"),
        QStringLiteral("EditProfileButton"),
        QStringLiteral("secondary"));
    connect(editButton, &QPushButton::clicked, this, &SettingPage::editProfile);

    row->addWidget(m_avatarLabel);
    row->addLayout(profileText, 1);
    row->addWidget(editButton, 0, Qt::AlignVCenter);
    layout->addLayout(row);
    return card;
}

QWidget *SettingPage::createToggleRow(
    const QString &title,
    const QString &description,
    SettingToggle **toggle)
{
    *toggle = new SettingToggle;
    return createBaseRow(title, description, *toggle);
}

QWidget *SettingPage::createChoiceRow(
    const QString &title,
    const QString &description,
    SettingComboBox **comboBox,
    const QStringList &choices)
{
    *comboBox = new SettingComboBox;
    (*comboBox)->addItems(choices);
    (*comboBox)->setMinimumWidth(142);
    return createBaseRow(title, description, *comboBox);
}

QWidget *SettingPage::createPreferenceSection()
{
    auto *card = new QWidget;
    auto *layout = createCardLayout(card);
    layout->addWidget(createSectionTitle(QStringLiteral("使用偏好")));

    auto *reminderControl = new QWidget;
    auto *reminderControlLayout = new QHBoxLayout(reminderControl);
    reminderControlLayout->setContentsMargins(0, 0, 0, 0);
    reminderControlLayout->setSpacing(10);
    m_reminderTimeButton = new SettingTimeButton;
    m_reminderToggle = new SettingToggle;
    m_reminderToggle->setObjectName(QStringLiteral("ReminderToggle"));
    reminderControlLayout->addWidget(m_reminderTimeButton);
    reminderControlLayout->addWidget(m_reminderToggle);
    layout->addWidget(createBaseRow(
        QStringLiteral("每日行动提醒"),
        QStringLiteral("在指定时间提醒你完成行动与复盘"),
        reminderControl));

    auto *soundControl = new QWidget;
    auto *soundControlLayout = new QHBoxLayout(soundControl);
    soundControlLayout->setContentsMargins(0, 0, 0, 0);
    soundControlLayout->setSpacing(8);
    auto *chooseSoundButton = createSettingButton(
        QStringLiteral("导入声音"),
        QStringLiteral("ChooseReminderSoundButton"),
        QStringLiteral("secondary"));
    m_soundCombo = new SettingComboBox;
    m_soundCombo->setObjectName(QStringLiteral("ReminderSoundCombo"));
    m_soundCombo->addItems({
        QStringLiteral("清风"),
        QStringLiteral("清铃"),
        QStringLiteral("专注"),
        QStringLiteral("自定义")
    });
    m_soundCombo->setMinimumWidth(106);
    m_previewSoundButton = createSettingButton(
        QStringLiteral("试听"),
        QStringLiteral("PreviewReminderSoundButton"),
        QStringLiteral("ghost"));
    m_notificationSoundToggle = new SettingToggle;
    soundControlLayout->addWidget(m_soundCombo);
    soundControlLayout->addWidget(chooseSoundButton);
    soundControlLayout->addWidget(m_previewSoundButton);
    soundControlLayout->addWidget(m_notificationSoundToggle);

    auto *soundRow = new QWidget;
    soundRow->setObjectName(QStringLiteral("SettingRow"));
    auto *soundRowLayout = new QHBoxLayout(soundRow);
    soundRowLayout->setContentsMargins(0, 7, 0, 7);
    soundRowLayout->setSpacing(16);
    auto *soundTextLayout = new QVBoxLayout;
    soundTextLayout->setSpacing(3);
    auto *soundTitle = new QLabel(QStringLiteral("提醒声音"));
    soundTitle->setObjectName(QStringLiteral("SettingRowTitle"));
    m_soundNameLabel = createSecondaryLabel(QString());
    m_soundNameLabel->setObjectName(QStringLiteral("ReminderSoundName"));
    soundTextLayout->addWidget(soundTitle);
    soundTextLayout->addWidget(m_soundNameLabel);
    soundRowLayout->addLayout(soundTextLayout, 1);
    soundRowLayout->addWidget(soundControl, 0, Qt::AlignVCenter);
    layout->addWidget(soundRow);
    m_notificationSoundToggle->setObjectName(QStringLiteral("NotificationSoundToggle"));
    connect(
        chooseSoundButton,
        &QPushButton::clicked,
        this,
        &SettingPage::chooseReminderSound);
    connect(
        m_previewSoundButton,
        &QPushButton::clicked,
        this,
        &SettingPage::previewReminderSound);
    connect(
        m_soundCombo,
        &QComboBox::currentIndexChanged,
        this,
        &SettingPage::handleSoundSelection);
    layout->addWidget(createToggleRow(
        QStringLiteral("AI 复盘建议"),
        QStringLiteral("根据授权范围生成下一步练习建议"),
        &m_aiSuggestionToggle));
    m_aiSuggestionToggle->setObjectName(QStringLiteral("AiSuggestionToggle"));
    layout->addWidget(createToggleRow(
        QStringLiteral("自动备份"),
        QStringLiteral("每周在文件存放位置生成一份可恢复备份"),
        &m_autoBackupToggle));
    m_autoBackupToggle->setObjectName(QStringLiteral("AutoBackupToggle"));
    auto *appearanceControl = new QWidget;
    auto *appearanceLayout = new QHBoxLayout(appearanceControl);
    appearanceLayout->setContentsMargins(0, 0, 0, 0);
    appearanceLayout->setSpacing(8);
    m_appearanceCombo = new SettingComboBox;
    m_appearanceCombo->addItems({
        QStringLiteral("森林绿"),
        QStringLiteral("海雾蓝"),
        QStringLiteral("暮紫"),
        QStringLiteral("自定义")
    });
    m_appearanceCombo->setMinimumWidth(142);
    m_appearanceCombo->setObjectName(QStringLiteral("AppearanceCombo"));
    // “调整”打开完整主题弹窗，适合自定义颜色和字号的精细设置。
    auto *appearanceButton = createSettingButton(
        QStringLiteral("调整"),
        QStringLiteral("EditAppearanceButton"),
        QStringLiteral("secondary"));
    // “快切”是一键主题切换入口，只在预设主题之间循环，不进入弹窗。
    auto *quickThemeButton = createSettingButton(
        QStringLiteral("快切"),
        QStringLiteral("QuickThemeButton"),
        QStringLiteral("ghost"));
    connect(appearanceButton, &QPushButton::clicked, this, &SettingPage::editAppearance);
    connect(quickThemeButton, &QPushButton::clicked, this, &SettingPage::cycleAppearanceTheme);
    appearanceLayout->addWidget(m_appearanceCombo);
    appearanceLayout->addWidget(appearanceButton);
    appearanceLayout->addWidget(quickThemeButton);
    layout->addWidget(createBaseRow(
        QStringLiteral("外观主题"),
        QStringLiteral("切换主题色，或自定义主色、文字色和界面字号"),
        appearanceControl));
    layout->addWidget(createChoiceRow(
        QStringLiteral("启动页面"),
        QStringLiteral("设置应用打开后首先显示的页面"),
        &m_startPageCombo,
        {
            QStringLiteral("成长主页"),
            QStringLiteral("个人说明书"),
            QStringLiteral("每日行动卡"),
            QStringLiteral("成长记录")
        }));
    m_startPageCombo->setObjectName(QStringLiteral("StartPageCombo"));
    return card;
}

QWidget *SettingPage::createDataSection()
{
    auto *card = new QWidget;
    auto *layout = createCardLayout(card);
    layout->addWidget(createSectionTitle(QStringLiteral("数据与隐私")));

    auto *metrics = new QGridLayout;
    metrics->setHorizontalSpacing(10);
    const QList<QPair<QString, QString>> values = {
        {QStringLiteral("本地记录"), QStringLiteral("248 条")},
        {QStringLiteral("同步"), QStringLiteral("实时")},
        {QStringLiteral("加密"), QStringLiteral("本地保护")}
    };
    for (int index = 0; index < values.size(); ++index) {
        auto *metric = new QWidget;
        metric->setObjectName(QStringLiteral("SettingMetric"));
        auto *metricLayout = new QVBoxLayout(metric);
        metricLayout->setContentsMargins(12, 10, 12, 10);
        metricLayout->setSpacing(2);
        metricLayout->addWidget(createSecondaryLabel(values[index].first));
        auto *value = new QLabel(values[index].second);
        value->setObjectName(QStringLiteral("SettingMetricValue"));
        metricLayout->addWidget(value);
        metrics->addWidget(metric, 0, index);
    }
    layout->addLayout(metrics);

    // API Key 输入区只负责暂存用户输入；真正写入 QSettings 要等“确认”按钮触发。
    auto *apiKeyControl = new QWidget;
    auto *apiKeyLayout = new QHBoxLayout(apiKeyControl);
    apiKeyLayout->setContentsMargins(0, 0, 0, 0);
    apiKeyLayout->setSpacing(8);
    m_aiApiKeyEdit = new QLineEdit;
    m_aiApiKeyEdit->setObjectName(QStringLiteral("AiApiKeyEdit"));
    // Password 模式避免密钥直接暴露在设置页截图或旁观者视线中。
    m_aiApiKeyEdit->setEchoMode(QLineEdit::Password);
    m_aiApiKeyEdit->setMinimumWidth(260);
    m_aiApiKeyEdit->setPlaceholderText(QStringLiteral("sk-..."));
    // 确认按钮是 API Key 保存边界：用户未确认前不会修改 m_state.aiApiKey。
    m_confirmApiKeyButton = createSettingButton(
        QStringLiteral("确认"),
        QStringLiteral("ConfirmAiApiKeyButton"),
        QStringLiteral("primary"));
    apiKeyLayout->addWidget(m_aiApiKeyEdit);
    apiKeyLayout->addWidget(m_confirmApiKeyButton);
    layout->addWidget(createBaseRow(
        QStringLiteral("AI API Key"),
        QStringLiteral("仅保存在本机设置中，用于真实 AI 请求"),
        apiKeyControl));

    // DeepSeek 模型直接展示真实模型名，保存时写入 SettingsState::aiModel。
    layout->addWidget(createChoiceRow(
        QStringLiteral("AI 模型"),
        QStringLiteral("选择心理辅导和深度解读请求使用的模型"),
        &m_aiModelCombo,
        {
            QStringLiteral("deepseek-chat"),
            QStringLiteral("deepseek-reasoner")
        }));
    m_aiModelCombo->setObjectName(QStringLiteral("AiModelCombo"));

    // 隐私开关默认关闭，用户明确开启后，心理辅导请求才允许带入个人说明书摘要。
    layout->addWidget(createToggleRow(
        QStringLiteral("心理辅导读取个人说明书"),
        QStringLiteral("默认关闭；开启后心理辅导会在请求中附带本地说明书摘要"),
        &m_counselingContextToggle));
    m_counselingContextToggle->setObjectName(QStringLiteral("CounselingContextToggle"));

    // 服务状态标签用来汇总 API Key、DeepSeek 模型和隐私开关的当前组合。
    m_aiScopeValueLabel = createSecondaryLabel(QString());
    m_aiScopeValueLabel->setObjectName(QStringLiteral("AiServiceStatusLabel"));
    layout->addWidget(m_aiScopeValueLabel);

    layout->addWidget(createChoiceRow(
        QStringLiteral("AI 数据范围"),
        QStringLiteral("控制 AI 可读取的数据粒度"),
        &m_aiScopeCombo,
        {
            QStringLiteral("仅记录摘要"),
            QStringLiteral("摘要与标签"),
            QStringLiteral("关闭 AI 读取")
        }));
    m_aiScopeCombo->setObjectName(QStringLiteral("AiScopeCombo"));
    layout->addWidget(createChoiceRow(
        QStringLiteral("本地数据保留"),
        QStringLiteral("选择历史记录在本机保留的时间"),
        &m_retentionCombo,
        {
            QStringLiteral("长期保留"),
            QStringLiteral("保留 2 年"),
            QStringLiteral("保留 1 年")
        }));
    m_retentionCombo->setObjectName(QStringLiteral("RetentionCombo"));

    auto *directoryRow = new QWidget;
    directoryRow->setObjectName(QStringLiteral("SettingRow"));
    auto *directoryLayout = new QHBoxLayout(directoryRow);
    directoryLayout->setContentsMargins(0, 8, 0, 8);
    directoryLayout->setSpacing(16);
    auto *directoryText = new QVBoxLayout;
    directoryText->setSpacing(3);
    auto *directoryTitle = new QLabel(QStringLiteral("文件存放位置"));
    directoryTitle->setObjectName(QStringLiteral("SettingRowTitle"));
    m_dataDirectoryLabel = createSecondaryLabel(QString());
    m_dataDirectoryLabel->setObjectName(QStringLiteral("DataDirectoryLabel"));
    m_dataDirectoryLabel->setWordWrap(false);
    m_dataDirectoryLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    directoryText->addWidget(directoryTitle);
    directoryText->addWidget(m_dataDirectoryLabel);
    auto *directoryActions = new QHBoxLayout;
    directoryActions->setSpacing(8);
    auto *openDirectoryButton = createSettingButton(
        QStringLiteral("打开位置"),
        QStringLiteral("OpenDataDirectoryButton"),
        QStringLiteral("ghost"));
    auto *chooseDirectoryButton = createSettingButton(
        QStringLiteral("更改位置"),
        QStringLiteral("ChooseDataDirectoryButton"),
        QStringLiteral("secondary"));
    connect(
        openDirectoryButton,
        &QPushButton::clicked,
        this,
        &SettingPage::openDataDirectory);
    connect(
        chooseDirectoryButton,
        &QPushButton::clicked,
        this,
        &SettingPage::chooseDataDirectory);
    directoryActions->addWidget(openDirectoryButton);
    directoryActions->addWidget(chooseDirectoryButton);
    directoryLayout->addLayout(directoryText, 1);
    directoryLayout->addLayout(directoryActions);
    layout->addWidget(directoryRow);

    auto *backupRow = new QWidget;
    backupRow->setObjectName(QStringLiteral("SettingRow"));
    auto *backupLayout = new QHBoxLayout(backupRow);
    backupLayout->setContentsMargins(0, 8, 0, 8);
    auto *backupText = new QVBoxLayout;
    backupText->setSpacing(3);
    auto *backupTitle = new QLabel(QStringLiteral("备份与恢复"));
    backupTitle->setObjectName(QStringLiteral("SettingRowTitle"));
    m_backupStatusLabel = createSecondaryLabel(QString());
    backupText->addWidget(backupTitle);
    backupText->addWidget(m_backupStatusLabel);

    auto *backupActions = new QHBoxLayout;
    backupActions->setSpacing(8);
    auto *importButton = createSettingButton(
        QStringLiteral("导入备份"),
        QStringLiteral("ImportDataButton"),
        QStringLiteral("ghost"));
    auto *exportButton = createSettingButton(
        QStringLiteral("导出备份"),
        QStringLiteral("ExportDataButton"),
        QStringLiteral("primary"));
    connect(importButton, &QPushButton::clicked, this, &SettingPage::importBackup);
    connect(exportButton, &QPushButton::clicked, this, &SettingPage::exportBackup);
    backupActions->addWidget(importButton);
    backupActions->addWidget(exportButton);

    backupLayout->addLayout(backupText, 1);
    backupLayout->addLayout(backupActions);
    layout->addWidget(backupRow);

    auto *privacyRow = new QWidget;
    privacyRow->setObjectName(QStringLiteral("SettingRow"));
    auto *privacyLayout = new QHBoxLayout(privacyRow);
    privacyLayout->setContentsMargins(0, 8, 0, 8);
    auto *privacyText = new QVBoxLayout;
    privacyText->setSpacing(3);
    auto *privacyTitle = new QLabel(QStringLiteral("隐私锁"));
    privacyTitle->setObjectName(QStringLiteral("SettingRowTitle"));
    m_privacyStateLabel = createSecondaryLabel(QString());
    privacyText->addWidget(privacyTitle);
    privacyText->addWidget(m_privacyStateLabel);
    auto *privacyButton = createSettingButton(
        QStringLiteral("管理隐私锁"),
        QStringLiteral("PrivacyLockButton"),
        QStringLiteral("secondary"));
    connect(privacyButton, &QPushButton::clicked, this, &SettingPage::togglePrivacyLock);
    privacyLayout->addLayout(privacyText, 1);
    privacyLayout->addWidget(privacyButton);
    layout->addWidget(privacyRow);

    auto *dangerZone = new QWidget;
    dangerZone->setObjectName(QStringLiteral("SettingDangerZone"));
    auto *dangerLayout = new QHBoxLayout(dangerZone);
    dangerLayout->setContentsMargins(14, 11, 14, 11);
    auto *dangerText = new QVBoxLayout;
    dangerText->setSpacing(2);
    auto *dangerTitle = new QLabel(QStringLiteral("恢复默认设置"));
    dangerTitle->setObjectName(QStringLiteral("SettingRowTitle"));
    dangerText->addWidget(dangerTitle);
    dangerText->addWidget(createSecondaryLabel(
        QStringLiteral("保留成长记录，只重置提醒、外观与隐私偏好")));
    auto *resetButton = createSettingButton(
        QStringLiteral("恢复默认"),
        QStringLiteral("ResetSettingsButton"),
        QStringLiteral("danger"));
    connect(resetButton, &QPushButton::clicked, this, &SettingPage::resetSettings);
    dangerLayout->addLayout(dangerText, 1);
    dangerLayout->addWidget(resetButton);
    layout->addWidget(dangerZone);
    return card;
}

QWidget *SettingPage::createSyncSection()
{
    auto *card = new QWidget;
    auto *layout = createCardLayout(card);
    layout->addWidget(createSectionTitle(QStringLiteral("同步状态")));

    auto *statusRow = new QHBoxLayout;
    m_syncBadgeLabel = new QLabel;
    m_syncBadgeLabel->setObjectName(QStringLiteral("SettingSuccessBadge"));
    m_cloudSyncToggle = new SettingToggle;
    m_cloudSyncToggle->setObjectName(QStringLiteral("CloudSyncToggle"));
    statusRow->addWidget(m_syncBadgeLabel);
    statusRow->addStretch();
    statusRow->addWidget(m_cloudSyncToggle);
    layout->addLayout(statusRow);

    m_syncStatusLabel = createSecondaryLabel(QString());
    layout->addWidget(m_syncStatusLabel);
    auto *syncButton = createSettingButton(
        QStringLiteral("立即同步"),
        QStringLiteral("SyncNowButton"),
        QStringLiteral("primary"));
    connect(syncButton, &QPushButton::clicked, this, &SettingPage::syncNow);
    layout->addWidget(syncButton);
    return card;
}

QWidget *SettingPage::createAccountSection()
{
    auto *card = new QWidget;
    auto *layout = createCardLayout(card);
    layout->addWidget(createSectionTitle(QStringLiteral("账户状态")));
    auto *plan = new QLabel(QStringLiteral("个人版"));
    plan->setObjectName(QStringLiteral("SettingPlan"));
    layout->addWidget(plan);
    layout->addWidget(createSecondaryLabel(
        QStringLiteral("本地数据加密，所有核心功能可离线使用。")));
    auto *versionButton = createSettingButton(
        QStringLiteral("查看版本与能力"),
        QStringLiteral("AccountPlanButton"),
        QStringLiteral("secondary"));
    connect(versionButton, &QPushButton::clicked, this, &SettingPage::showVersionDetails);
    layout->addWidget(versionButton);
    return card;
}

QWidget *SettingPage::createSecuritySection()
{
    auto *card = new QWidget;
    card->setObjectName(QStringLiteral("SettingSecurityCard"));
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 17, 20, 17);
    layout->setSpacing(9);
    auto *title = new QLabel(QStringLiteral("安全建议"));
    title->setObjectName(QStringLiteral("SettingSecurityTitle"));
    auto *text = new QLabel(
        QStringLiteral("建议开启隐私锁，并在重要记录更新后创建本地备份。"));
    text->setObjectName(QStringLiteral("SettingSecurityText"));
    text->setWordWrap(true);
    auto *backupButton = createSettingButton(
        QStringLiteral("立即创建备份"),
        QStringLiteral("QuickBackupButton"),
        QStringLiteral("secondary"));
    connect(backupButton, &QPushButton::clicked, this, &SettingPage::createQuickBackup);
    layout->addWidget(title);
    layout->addWidget(text);
    layout->addWidget(backupButton);
    return card;
}

QWidget *SettingPage::createHealthSection()
{
    auto *card = new QWidget;
    auto *layout = createCardLayout(card);
    layout->addWidget(createSectionTitle(QStringLiteral("系统健康")));
    const QList<QPair<QString, QString>> rows = {
        {QStringLiteral("设置存储"), QStringLiteral("正常")},
        {QStringLiteral("可用空间"), QStringLiteral("82%")},
        {QStringLiteral("数据格式"), QStringLiteral("v1")}
    };
    for (const auto &row : rows) {
        auto *line = new QHBoxLayout;
        line->addWidget(createSecondaryLabel(row.first));
        line->addStretch();
        auto *value = new QLabel(row.second);
        value->setObjectName(QStringLiteral("SettingHealthValue"));
        line->addWidget(value);
        layout->addLayout(line);
    }
    return card;
}

void SettingPage::connectSignals()
{
    // 每个 connect 都把“控件变化”转成持久化动作，是设置页最重要的数据流入口。
    connect(m_reminderToggle, &QCheckBox::toggled, this, [this](bool checked) {
        persist(checked ? QStringLiteral("已开启每日提醒") : QStringLiteral("已关闭每日提醒"));
    });
    connect(m_reminderTimeButton, &SettingTimeButton::timeChanged, this, [this]() {
        persist(QStringLiteral("提醒时间已更新"));
    });
    connect(m_notificationSoundToggle, &QCheckBox::toggled, this, [this](bool) {
        persist(QStringLiteral("提醒声音设置已保存"));
    });
    connect(m_aiSuggestionToggle, &QCheckBox::toggled, this, [this]() {
        persist(QStringLiteral("AI 建议设置已保存"));
    });
    // 隐私开关变化后立即保存，并刷新状态标签，让用户知道心理辅导是否可读取个人说明书。
    connect(m_counselingContextToggle, &QCheckBox::toggled, this, [this](bool checked) {
        persist(checked
            ? QStringLiteral("心理辅导已允许读取个人说明书摘要")
            : QStringLiteral("心理辅导已关闭个人说明书读取"));
        refreshDerivedStatus();
    });
    // API Key 不跟随 textChanged 自动保存；只有点击“确认”才写入 m_state 和 QSettings。
    connect(m_confirmApiKeyButton, &QPushButton::clicked, this, [this]() {
        // 先收集其他控件，避免用户同时改了模型或隐私开关时被旧状态覆盖。
        collectUiToState();
        // trim 去掉复制密钥时常见的首尾空格或换行。
        m_state.aiApiKey = m_aiApiKeyEdit->text().trimmed();
        // API Key 的持久化仍走 SettingsStore，保证所有设置键集中管理。
        m_store.save(m_state);
        emit settingsChanged();
        // 清空输入框也视为一次明确操作，反馈文案要和保存密钥区分开。
        showFeedback(m_state.aiApiKey.isEmpty()
            ? QStringLiteral("AI API Key 已清空")
            : QStringLiteral("AI API Key 已确认保存"));
        refreshDerivedStatus();
    });
    // 模型下拉框保存真实文本，例如 deepseek-chat 或 deepseek-reasoner。
    connect(m_aiModelCombo, &QComboBox::currentIndexChanged, this, [this]() {
        persist(QStringLiteral("AI 模型已保存"));
    });
    connect(m_autoBackupToggle, &QCheckBox::toggled, this, [this]() {
        persist(QStringLiteral("自动备份设置已保存"));
        scheduleAutomaticBackup();
    });
    connect(m_cloudSyncToggle, &QCheckBox::toggled, this, [this]() {
        persist(QStringLiteral("同步设置已保存"));
        refreshDerivedStatus();
    });
    connect(m_appearanceCombo, &QComboBox::currentIndexChanged, this, [this]() {
        // 主题切换除了保存索引，还要立即应用 QApplication 调色板和页面 QSS。
        persist(QStringLiteral("外观设置已保存"));
        applyAppearanceMode();
    });
    connect(m_startPageCombo, &QComboBox::currentIndexChanged, this, [this]() {
        persist(QStringLiteral("启动页面已保存"));
    });
    connect(m_aiScopeCombo, &QComboBox::currentIndexChanged, this, [this](int index) {
        // 当 AI 数据范围选择“关闭 AI 读取”时，AI 建议必须同步关闭，避免语义冲突。
        if (index == 2 && m_aiSuggestionToggle->isChecked()) {
            m_aiSuggestionToggle->blockSignals(true);
            m_aiSuggestionToggle->setChecked(false);
            m_aiSuggestionToggle->blockSignals(false);
        }
        persist(QStringLiteral("AI 数据范围已更新"));
        refreshDerivedStatus();
    });
    connect(m_retentionCombo, &QComboBox::currentIndexChanged, this, [this]() {
        persist(QStringLiteral("数据保留策略已保存"));
    });
}

void SettingPage::applyStateToUi()
{
    // 如果旧配置指向自定义声音但文件已经不存在，自动回退到内置声音，避免页面显示失效状态。
    if (m_state.reminderSoundIndex == 3
        && (m_state.reminderSoundPath.isEmpty()
            || !QFileInfo::exists(m_state.reminderSoundPath))) {
        m_state.reminderSoundIndex = 0;
        m_state.reminderSoundPath.clear();
        m_store.save(m_state);
    }
    const QList<QObject *> blockers = {
        m_reminderToggle,
        m_reminderTimeButton,
        m_notificationSoundToggle,
        m_soundCombo,
        m_aiSuggestionToggle,
        m_counselingContextToggle,
        m_aiApiKeyEdit,
        m_aiModelCombo,
        m_autoBackupToggle,
        m_cloudSyncToggle,
        m_appearanceCombo,
        m_startPageCombo,
        m_aiScopeCombo,
        m_retentionCombo
    };
    // 批量阻断信号：把保存值写回控件时不能触发 persist，否则初始化会反复写 QSettings。
    for (QObject *object : blockers) {
        object->blockSignals(true);
    }

    // 以下赋值是“SettingsState -> UI”的方向，页面首次打开和导入备份后都依赖它。
    m_reminderToggle->setChecked(m_state.reminderEnabled);
    m_reminderTimeButton->setTime(m_state.reminderTime);
    m_notificationSoundToggle->setChecked(m_state.notificationSound);
    m_soundCombo->setCurrentIndex(qBound(0, m_state.reminderSoundIndex, 3));
    m_aiSuggestionToggle->setChecked(m_state.aiSuggestionEnabled);
    m_counselingContextToggle->setChecked(m_state.counselingContextEnabled);
    // API Key 输入框显示已保存值；EchoMode::Password 会隐藏明文。
    m_aiApiKeyEdit->setText(m_state.aiApiKey);
    // DeepSeek 模型按保存的模型名查找下拉项，找不到时回退到第一个模型。
    const int modelIndex = m_aiModelCombo->findText(m_state.aiModel);
    m_aiModelCombo->setCurrentIndex(modelIndex >= 0 ? modelIndex : 0);
    m_autoBackupToggle->setChecked(m_state.autoBackupEnabled);
    m_cloudSyncToggle->setChecked(m_state.cloudSyncEnabled);
    m_appearanceCombo->setCurrentIndex(m_state.appearanceIndex);
    m_startPageCombo->setCurrentIndex(m_state.startPageIndex);
    m_aiScopeCombo->setCurrentIndex(m_state.aiScopeIndex);
    m_retentionCombo->setCurrentIndex(m_state.retentionIndex);

    for (QObject *object : blockers) {
        object->blockSignals(false);
    }

    // UI 赋值完成后再刷新派生状态、应用主题和安排自动备份，保证它们读取的是最新控件状态。
    refreshDerivedStatus();
    applyAppearanceMode();
    scheduleAutomaticBackup();
}

void SettingPage::collectUiToState()
{
    // 以下赋值是“UI -> SettingsState”的方向，persist 和备份导出都会先调用它。
    m_state.reminderEnabled = m_reminderToggle->isChecked();
    m_state.reminderTime = m_reminderTimeButton->time();
    m_state.notificationSound = m_notificationSoundToggle->isChecked();
    m_state.aiSuggestionEnabled = m_aiSuggestionToggle->isChecked();
    // 隐私开关写入 state 后，AI 请求层可以用它判断是否携带个人说明书摘要。
    m_state.counselingContextEnabled = m_counselingContextToggle->isChecked();
    // 模型直接保存 deepseek-chat/deepseek-reasoner 文本，减少后续 AI 层转换。
    m_state.aiModel = m_aiModelCombo->currentText();
    m_state.autoBackupEnabled = m_autoBackupToggle->isChecked();
    m_state.cloudSyncEnabled = m_cloudSyncToggle->isChecked();
    m_state.appearanceIndex = m_appearanceCombo->currentIndex();
    m_state.startPageIndex = m_startPageCombo->currentIndex();
    m_state.aiScopeIndex = m_aiScopeCombo->currentIndex();
    m_state.retentionIndex = m_retentionCombo->currentIndex();
}

void SettingPage::persist(const QString &feedback)
{
    // persist 是大多数设置控件共用的保存路径；API Key 例外，因为它需要确认按钮。
    collectUiToState();
    m_store.save(m_state);
    emit settingsChanged();
    showFeedback(feedback);
}

void SettingPage::refreshDerivedStatus()
{
    // 派生状态不是用户直接输入，而是根据 SettingsState 计算给用户看的说明文案。
    m_nameLabel->setText(m_state.profileName);
    QStringList meta;
    if (!m_state.profileOccupation.isEmpty()) {
        meta.append(m_state.profileOccupation);
    }
    if (!m_state.profileLocation.isEmpty()) {
        meta.append(m_state.profileLocation);
    }
    m_profileMetaLabel->setText(
        !meta.isEmpty() ? meta.join(QStringLiteral(" · ")) : m_state.profileBio);
    m_avatarLabel->setPixmap(profileAvatar(m_state.avatarPath, m_state.profileName, 68));

    const bool privacyEnabled = m_state.privacyLockEnabled && m_store.hasPrivacyPin();
    // 隐私锁既要有开关状态，也要真的存在 PIN 哈希，才算可用。
    m_privacyStateLabel->setText(privacyEnabled
        ? QStringLiteral("已开启，进入私密内容前需要 PIN 验证")
        : QStringLiteral("未开启，建议在共享电脑上启用"));

    m_syncBadgeLabel->setText(m_state.cloudSyncEnabled
        ? QStringLiteral("已同步")
        : QStringLiteral("仅本地"));
    if (!m_state.cloudSyncEnabled) {
        m_syncStatusLabel->setText(QStringLiteral("云端同步已关闭，本地数据不受影响"));
    } else if (m_state.lastSync.isValid()) {
        m_syncStatusLabel->setText(QStringLiteral("最后同步：%1").arg(
            m_state.lastSync.toString(QStringLiteral("yyyy-MM-dd HH:mm"))));
    } else {
        m_syncStatusLabel->setText(QStringLiteral("尚未执行手动同步"));
    }

    m_backupStatusLabel->setText(m_state.lastBackup.isValid()
        ? QStringLiteral("上次备份：%1").arg(
            m_state.lastBackup.toString(QStringLiteral("yyyy-MM-dd HH:mm")))
        : QStringLiteral("尚未创建备份，可导出或导入 JSON 文件"));

    const QStringList soundDescriptions = {
        QStringLiteral("清风：柔和双音，适合晚间复盘"),
        QStringLiteral("清铃：三段清亮提示，适合白天行动"),
        QStringLiteral("专注：沉稳低音，减少突然打扰")
    };
    m_soundNameLabel->setText(
        m_state.reminderSoundIndex == 3
            ? ReminderService::soundName(m_state)
            : soundDescriptions.value(
                qBound(0, m_state.reminderSoundIndex, 2),
                soundDescriptions.first()));
    m_soundNameLabel->setToolTip(m_state.reminderSoundPath);

    const QString dataDirectory = SettingsPaths::dataDirectory(m_state);
    const QString nativeDataDirectory = QDir::toNativeSeparators(dataDirectory);
    m_dataDirectoryLabel->setText(m_dataDirectoryLabel->fontMetrics().elidedText(
        nativeDataDirectory,
        Qt::ElideMiddle,
        430));
    m_dataDirectoryLabel->setToolTip(nativeDataDirectory);

    if (auto *syncButton = findChild<QPushButton *>(QStringLiteral("SyncNowButton"))) {
        syncButton->setEnabled(m_state.cloudSyncEnabled);
        syncButton->setToolTip(m_state.cloudSyncEnabled
            ? QStringLiteral("检查并保存当前同步状态")
            : QStringLiteral("开启同步后可执行"));
    }

    m_aiSuggestionToggle->setEnabled(m_state.aiScopeIndex != 2);
    // API Key 状态只告诉用户“真实 AI 是否已配置”，不在状态标签里展示密钥内容。
    const bool aiConfigured = !m_state.aiApiKey.trimmed().isEmpty();
    if (m_aiScopeValueLabel != nullptr) {
        m_aiScopeValueLabel->setText(aiConfigured
            ? QStringLiteral("真实 AI 已配置，按当前授权范围读取")
            : QStringLiteral("未填写 API Key 时使用本地引擎"));
    }
    // 当 AI 数据范围关闭时，心理辅导读取个人说明书的隐私开关也应禁用。
    m_counselingContextToggle->setEnabled(m_state.aiScopeIndex != 2);
}

void SettingPage::editProfile()
{
    SettingProfileDialog dialog(
        m_state.profileName,
        m_state.profileBio,
        m_state.profileOccupation,
        m_state.profileLocation,
        m_state.avatarPath,
        this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    m_state.profileName = dialog.nickname();
    m_state.profileBio = dialog.bio();
    m_state.profileOccupation = dialog.occupation();
    m_state.profileLocation = dialog.location();

    if (!dialog.selectedAvatarPath().isEmpty()
        && dialog.selectedAvatarPath() != m_state.avatarPath) {
        const QString avatarDirectory = SettingsPaths::profileDirectory(m_state);
        QDir().mkpath(avatarDirectory);
        const QString suffix = QFileInfo(dialog.selectedAvatarPath()).suffix().toLower();
        const QString destination = avatarDirectory + QStringLiteral("/avatar.%1")
            .arg(suffix.isEmpty() ? QStringLiteral("png") : suffix);
        QFile::remove(destination);
        if (QFile::copy(dialog.selectedAvatarPath(), destination)) {
            m_state.avatarPath = destination;
        } else {
            showFeedback(QStringLiteral("头像保存失败，其他资料已保存"), false);
        }
    }
    m_store.save(m_state);
    refreshDerivedStatus();
    showFeedback(QStringLiteral("个人资料已保存"));
}

void SettingPage::editAppearance()
{
    // 完整主题弹窗用于细调主题预设、自定义颜色和字号。
    SettingAppearanceDialog dialog(
        m_state.appearanceIndex,
        m_state.customAccentColor,
        m_state.customTextColor,
        m_state.fontSizeIndex,
        this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    m_state.appearanceIndex = dialog.themeIndex();
    m_state.customAccentColor = dialog.accentColor();
    m_state.customTextColor = dialog.textColor();
    m_state.fontSizeIndex = dialog.fontSizeIndex();
    m_store.save(m_state);
    m_appearanceCombo->blockSignals(true);
    m_appearanceCombo->setCurrentIndex(m_state.appearanceIndex);
    m_appearanceCombo->blockSignals(false);
    applyAppearanceMode();
    showFeedback(QStringLiteral("主题外观已应用"));
}

void SettingPage::cycleAppearanceTheme()
{
    // 一键切换只在三个预设主题间循环，不进入“自定义”主题，避免覆盖用户自定义色。
    m_state.appearanceIndex = (qBound(0, m_state.appearanceIndex, 2) + 1) % 3;
    // 直接保存后同步下拉框，再复用统一的 applyAppearanceMode 应用主题。
    m_store.save(m_state);
    m_appearanceCombo->blockSignals(true);
    m_appearanceCombo->setCurrentIndex(m_state.appearanceIndex);
    m_appearanceCombo->blockSignals(false);
    applyAppearanceMode();
    showFeedback(QStringLiteral("已切换外观主题"));
}

void SettingPage::chooseReminderSound()
{
    const QString selectedPath = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("选择提醒声音"),
        QFileInfo(m_state.reminderSoundPath).absolutePath(),
        QStringLiteral("音频文件 (*.wav *.mp3 *.ogg *.m4a *.flac);;所有文件 (*.*)"));
    if (selectedPath.isEmpty()) {
        m_soundCombo->blockSignals(true);
        m_soundCombo->setCurrentIndex(qBound(0, m_state.reminderSoundIndex, 3));
        m_soundCombo->blockSignals(false);
        return;
    }

    QString error;
    if (!SettingsPaths::ensureDataDirectories(m_state, &error)) {
        showFeedback(error, false);
        return;
    }
    const QFileInfo selectedFile(selectedPath);
    if (selectedFile.suffix().isEmpty()) {
        showFeedback(QStringLiteral("请选择带有有效扩展名的音频文件。"), false);
        return;
    }

    // 托管副本保留用户原始文件名；同名时添加编号，避免覆盖之前导入的声音。
    const QString soundDirectory = SettingsPaths::soundDirectory(m_state);
    const QString destination =
        QDir::cleanPath(selectedFile.absolutePath()).compare(
            QDir::cleanPath(soundDirectory),
            Qt::CaseInsensitive) == 0
        ? QDir::cleanPath(selectedPath)
        : SettingsPaths::availableFilePath(soundDirectory, selectedFile.fileName());
    if (QDir::cleanPath(selectedPath) != QDir::cleanPath(destination)) {
        if (!QFile::copy(selectedPath, destination)) {
            showFeedback(QStringLiteral("无法复制提醒声音，请检查文件权限。"), false);
            return;
        }
    }

    m_state.reminderSoundPath = destination;
    m_state.reminderSoundIndex = 3;
    m_soundCombo->blockSignals(true);
    m_soundCombo->setCurrentIndex(3);
    m_soundCombo->blockSignals(false);
    m_store.save(m_state);
    emit settingsChanged();
    refreshDerivedStatus();
    showFeedback(QStringLiteral("提醒声音“%1”已保存").arg(QFileInfo(destination).fileName()));
    previewReminderSound();
}

void SettingPage::previewReminderSound()
{
    if (m_reminderService->isPreviewing()) {
        stopReminderPreview();
        return;
    }
    QString error;
    if (!m_reminderService->playPreview(&error)) {
        showFeedback(
            error.isEmpty() ? QStringLiteral("无法播放提醒声音。") : error,
            false);
        return;
    }
    updatePreviewPopup(true);
}

void SettingPage::stopReminderPreview()
{
    m_reminderService->stopPreview();
    updatePreviewPopup(false);
}

void SettingPage::updatePreviewPopup(bool playing)
{
    if (m_soundPreviewPopup == nullptr) {
        m_soundPreviewPopup = new QFrame(window());
        m_soundPreviewPopup->setObjectName(QStringLiteral("SoundPreviewPopup"));
        m_soundPreviewPopup->setFixedSize(286, 86);
        m_soundPreviewPopup->setStyleSheet(UiTheme::themedStyle(
            QStringLiteral(
                "#SoundPreviewPopup{background:#FFFFFF;border:1px solid #BEDDC4;"
                "border-radius:10px;}"
                "#SoundPreviewTitle{color:#24352B;font-size:13px;font-weight:600;}"
                "#SoundPreviewStatus{color:#52675B;font-size:11px;}"),
            m_state));

        auto *popupLayout = new QHBoxLayout(m_soundPreviewPopup);
        popupLayout->setContentsMargins(14, 12, 12, 12);
        popupLayout->setSpacing(12);
        auto *textLayout = new QVBoxLayout;
        textLayout->setSpacing(3);
        m_previewSoundTitle = new QLabel;
        m_previewSoundTitle->setObjectName(QStringLiteral("SoundPreviewTitle"));
        auto *status = new QLabel(QStringLiteral("试听不会改变到点提醒开关"));
        status->setObjectName(QStringLiteral("SoundPreviewStatus"));
        textLayout->addWidget(m_previewSoundTitle);
        textLayout->addWidget(status);
        auto *action = createSettingButton(
            QStringLiteral("停止试听"),
            QStringLiteral("StopSoundPreviewButton"),
            QStringLiteral("primary"));
        action->setParent(m_soundPreviewPopup);
        connect(action, &QPushButton::clicked, this, [this, action]() {
            if (m_reminderService->isPreviewing()) {
                stopReminderPreview();
                action->setText(QStringLiteral("关闭"));
                return;
            }
            m_soundPreviewPopup->hide();
        });
        popupLayout->addLayout(textLayout, 1);
        popupLayout->addWidget(action);
    }

    auto *action = m_soundPreviewPopup->findChild<QPushButton *>(
        QStringLiteral("StopSoundPreviewButton"));
    m_previewSoundTitle->setText(
        playing
            ? QStringLiteral("正在试听：%1").arg(ReminderService::soundName(m_state))
            : QStringLiteral("试听已结束"));
    if (action != nullptr) {
        action->setText(playing ? QStringLiteral("停止试听") : QStringLiteral("关闭"));
    }
    if (!m_soundPreviewPopup->isVisible()) {
        QWidget *host = window();
        const QPoint anchor = m_previewSoundButton->mapTo(
            host,
            QPoint(m_previewSoundButton->width(), m_previewSoundButton->height()));
        const int x = qBound(
            12,
            anchor.x() - m_soundPreviewPopup->width(),
            qMax(12, host->width() - m_soundPreviewPopup->width() - 12));
        const int y = qBound(
            12,
            anchor.y() + 8,
            qMax(12, host->height() - m_soundPreviewPopup->height() - 12));
        m_soundPreviewPopup->move(x, y);
        m_soundPreviewPopup->show();
        m_soundPreviewPopup->raise();
    }
}

void SettingPage::handleSoundSelection(int index)
{
    const int normalizedIndex = qBound(0, index, 3);
    if (normalizedIndex == 3
        && (m_state.reminderSoundPath.isEmpty()
            || !QFileInfo::exists(m_state.reminderSoundPath))) {
        chooseReminderSound();
        return;
    }

    stopReminderPreview();
    m_state.reminderSoundIndex = normalizedIndex;
    m_store.save(m_state);
    emit settingsChanged();
    refreshDerivedStatus();
    showFeedback(QStringLiteral("提醒音色已切换为%1").arg(
        ReminderService::soundName(m_state)));
}

void SettingPage::chooseDataDirectory()
{
    const QString oldDirectory = SettingsPaths::dataDirectory(m_state);
    const QString selectedDirectory = QFileDialog::getExistingDirectory(
        this,
        QStringLiteral("选择文件存放位置"),
        oldDirectory,
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (selectedDirectory.isEmpty()
        || QDir::cleanPath(selectedDirectory) == QDir::cleanPath(oldDirectory)) {
        return;
    }

    SettingsState migratedState = m_state;
    migratedState.dataDirectory = QDir::cleanPath(selectedDirectory);
    QString error;
    if (!SettingsPaths::ensureDataDirectories(migratedState, &error)
        || !SettingsPaths::copyDirectoryContents(
            oldDirectory,
            SettingsPaths::dataDirectory(migratedState),
            &error)) {
        showFeedback(error, false);
        return;
    }

    // 旧版本可能把头像和备份存放在托管根目录之外，需要显式纳入新目录。
    if (!m_state.avatarPath.isEmpty() && QFileInfo::exists(m_state.avatarPath)) {
        const QString suffix = QFileInfo(m_state.avatarPath).suffix().toLower();
        const QString avatarDestination = QDir(SettingsPaths::profileDirectory(migratedState))
            .filePath(QStringLiteral("avatar.%1").arg(
                suffix.isEmpty() ? QStringLiteral("png") : suffix));
        if (QDir::cleanPath(m_state.avatarPath) != QDir::cleanPath(avatarDestination)) {
            QFile::remove(avatarDestination);
            if (!QFile::copy(m_state.avatarPath, avatarDestination)) {
                showFeedback(QStringLiteral("头像迁移失败，文件存放位置未更改。"), false);
                return;
            }
        }
        migratedState.avatarPath = avatarDestination;
    }
    if (!m_state.reminderSoundPath.isEmpty()
        && QFileInfo::exists(m_state.reminderSoundPath)) {
        const QString sourceSound = QDir::cleanPath(m_state.reminderSoundPath);
        const QString managedSoundRoot =
            QDir::cleanPath(SettingsPaths::soundDirectory(m_state));
        const QString newSoundRoot = SettingsPaths::soundDirectory(migratedState);
        const bool sourceIsManaged =
            QDir::cleanPath(QFileInfo(sourceSound).absolutePath()).compare(
                managedSoundRoot,
                Qt::CaseInsensitive) == 0;
        const QString soundDestination = sourceIsManaged
            ? QDir(newSoundRoot).filePath(QFileInfo(sourceSound).fileName())
            : SettingsPaths::availableFilePath(
                newSoundRoot,
                QFileInfo(sourceSound).fileName());
        if (QDir::cleanPath(m_state.reminderSoundPath) != QDir::cleanPath(soundDestination)) {
            // 托管目录已由整体迁移复制；目录外的旧文件才需要单独复制。
            if (!QFileInfo::exists(soundDestination)
                && !QFile::copy(m_state.reminderSoundPath, soundDestination)) {
                showFeedback(QStringLiteral("提醒声音迁移失败，文件存放位置未更改。"), false);
                return;
            }
        }
        migratedState.reminderSoundPath = soundDestination;
    }

    const QString legacyBackupDirectory = QDir(
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation))
        .filePath(QStringLiteral("序往备份"));
    if (!SettingsPaths::copyDirectoryContents(
            legacyBackupDirectory,
            SettingsPaths::backupDirectory(migratedState),
            &error)) {
        showFeedback(error, false);
        return;
    }

    m_state = migratedState;
    m_store.save(m_state);
    emit settingsChanged();
    refreshDerivedStatus();
    showFeedback(QStringLiteral("文件存放位置已更新，原文件已安全复制"));
}

void SettingPage::openDataDirectory()
{
    QString error;
    if (!SettingsPaths::ensureDataDirectories(m_state, &error)) {
        showFeedback(error, false);
        return;
    }
    if (!QDesktopServices::openUrl(
            QUrl::fromLocalFile(SettingsPaths::dataDirectory(m_state)))) {
        showFeedback(QStringLiteral("无法打开文件存放位置。"), false);
    }
}

void SettingPage::exportBackup()
{
    // 备份目录由 SettingsPaths 统一计算，用户更改数据目录后会自动落到新位置。
    const QString directory = SettingsPaths::backupDirectory(m_state);
    QDir().mkpath(directory);
    const QString suggested = directory + QStringLiteral("/序往设置备份-%1.json")
        .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmm")));
    const QString path = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("导出设置备份"),
        suggested,
        QStringLiteral("JSON 备份 (*.json)"));
    if (path.isEmpty()) {
        return;
    }

    // 导出前先收集 UI，确保刚改的 DeepSeek 模型、隐私开关、主题等都进入备份。
    collectUiToState();
    QString error;
    // JSON 具体写入交给 SettingsBackupService，页面只负责路径选择和用户反馈。
    if (!m_backupService.exportToFile(path, m_state, &error)) {
        showFeedback(error, false);
        return;
    }
    m_state.lastBackup = QDateTime::currentDateTime();
    m_store.save(m_state);
    refreshDerivedStatus();
    showFeedback(QStringLiteral("设置备份已导出"));
}

void SettingPage::importBackup()
{
    // 导入备份时从当前备份目录开始选择，降低用户寻找 JSON 文件的成本。
    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("导入设置备份"),
        SettingsPaths::backupDirectory(m_state),
        QStringLiteral("JSON 备份 (*.json)"));
    if (path.isEmpty()) {
        return;
    }

    // 以当前状态为底稿导入：备份中缺失的新字段会保留当前值，兼容旧备份格式。
    SettingsState imported = m_state;
    QString error;
    if (!m_backupService.importFromFile(path, &imported, &error)) {
        showFeedback(error, false);
        return;
    }
    // 隐私锁状态不随普通设置备份覆盖，避免导入别人备份时误开/误关 PIN 保护。
    imported.privacyLockEnabled = m_state.privacyLockEnabled;
    m_state = imported;
    m_store.save(m_state);
    // 导入后必须反灌控件，否则界面会继续显示旧模型、旧主题或旧隐私开关。
    applyStateToUi();
    emit settingsChanged();
    showFeedback(QStringLiteral("备份已导入并应用"));
}

void SettingPage::createQuickBackup()
{
    // 快速备份不弹出文件保存框，直接在托管备份目录生成带时间戳的 JSON。
    const QString directory = SettingsPaths::backupDirectory(m_state);
    QDir().mkpath(directory);
    const QString path = directory + QStringLiteral("/设置-%1.json")
        .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss")));

    // 同样先收集 UI，确保 API Key、DeepSeek 模型和隐私开关的最新值被写入。
    collectUiToState();
    QString error;
    if (!m_backupService.exportToFile(path, m_state, &error)) {
        showFeedback(error, false);
        return;
    }
    m_state.lastBackup = QDateTime::currentDateTime();
    m_store.save(m_state);
    refreshDerivedStatus();
    showFeedback(QStringLiteral("已在文件存放位置创建本地备份"));
}

void SettingPage::resetSettings()
{
    SettingConfirmDialog dialog(
        QStringLiteral("恢复默认设置"),
        QStringLiteral("将重置提醒、外观、同步和隐私偏好，但不会删除成长记录。"),
        QStringLiteral("恢复默认"),
        true,
        this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    m_store.reset();
    m_store.clearPrivacyPin();
    m_state = m_store.load();
    applyStateToUi();
    emit settingsChanged();
    showFeedback(QStringLiteral("设置已恢复默认"));
}

void SettingPage::togglePrivacyLock()
{
    if (!m_state.privacyLockEnabled) {
        SettingPinDialog dialog(true, this);
        if (dialog.exec() != QDialog::Accepted) {
            return;
        }
        m_store.setPrivacyPin(dialog.pin());
        m_state.privacyLockEnabled = true;
    } else {
        SettingPinDialog dialog(false, this);
        if (dialog.exec() != QDialog::Accepted) {
            return;
        }
        if (!m_store.verifyPrivacyPin(dialog.pin())) {
            showFeedback(QStringLiteral("PIN 不正确，隐私锁保持开启"), false);
            return;
        }
        m_store.clearPrivacyPin();
        m_state.privacyLockEnabled = false;
    }

    m_store.save(m_state);
    refreshDerivedStatus();
    showFeedback(m_state.privacyLockEnabled
        ? QStringLiteral("隐私锁已开启")
        : QStringLiteral("隐私锁已关闭"));
}

void SettingPage::syncNow()
{
    if (!m_state.cloudSyncEnabled) {
        showFeedback(QStringLiteral("请先开启同步"), false);
        return;
    }

    auto *button = findChild<QPushButton *>(QStringLiteral("SyncNowButton"));
    button->setEnabled(false);
    button->setText(QStringLiteral("正在同步…"));
    m_syncStatusLabel->setText(QStringLiteral("正在检查本地更改"));

    QTimer::singleShot(700, this, [this, button]() {
        m_state.lastSync = QDateTime::currentDateTime();
        m_store.save(m_state);
        button->setEnabled(true);
        button->setText(QStringLiteral("立即同步"));
        refreshDerivedStatus();
        showFeedback(QStringLiteral("同步完成"));
    });
}

void SettingPage::showVersionDetails()
{
    SettingVersionDialog dialog(this);
    dialog.exec();
}

void SettingPage::scheduleAutomaticBackup()
{
    if (m_backupTimer == nullptr) {
        m_backupTimer = new QTimer(this);
        m_backupTimer->setInterval(60 * 60 * 1000);
        connect(m_backupTimer, &QTimer::timeout, this, [this]() {
            if (!m_state.autoBackupEnabled) {
                return;
            }
            const bool backupDue = !m_state.lastBackup.isValid()
                || m_state.lastBackup.daysTo(QDateTime::currentDateTime()) >= 7;
            if (!backupDue) {
                return;
            }
            QString error;
            if (!writeAutomaticBackup(&error)) {
                showFeedback(error, false);
            }
        });
    }

    if (m_state.autoBackupEnabled) {
        m_backupTimer->start();
        const bool backupDue = !m_state.lastBackup.isValid()
            || m_state.lastBackup.daysTo(QDateTime::currentDateTime()) >= 7;
        if (backupDue) {
            QTimer::singleShot(0, this, [this]() {
                QString error;
                if (writeAutomaticBackup(&error)) {
                    showFeedback(QStringLiteral("已创建本周自动备份"));
                } else {
                    showFeedback(error, false);
                }
            });
        }
    } else {
        m_backupTimer->stop();
    }
}

bool SettingPage::writeAutomaticBackup(QString *errorMessage)
{
    const QString directory = SettingsPaths::automaticBackupDirectory(m_state);
    if (!QDir().mkpath(directory)) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("无法创建自动备份目录");
        }
        return false;
    }

    collectUiToState();
    const QString path = directory + QStringLiteral("/设置-%1.json")
        .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss")));
    if (!m_backupService.exportToFile(path, m_state, errorMessage)) {
        return false;
    }
    m_state.lastBackup = QDateTime::currentDateTime();
    m_store.save(m_state);
    refreshDerivedStatus();
    return true;
}

void SettingPage::applyAppearanceMode()
{
    // 先更新全局调色板和各页面样式，再重绘依赖主题色生成的头像与状态摘要。
    UiTheme::apply(*qApp, m_state);
    const QString baseStyle = property("uiThemeBaseStyle").toString();
    if (!baseStyle.isEmpty()) {
        setStyleSheet(UiTheme::themedStyle(baseStyle, m_state));
    }
    if (m_soundPreviewPopup != nullptr) {
        m_soundPreviewPopup->setStyleSheet(UiTheme::themedStyle(
            QStringLiteral(
                "#SoundPreviewPopup{background:#FFFFFF;border:1px solid #BEDDC4;"
                "border-radius:10px;}"
                "#SoundPreviewTitle{color:#24352B;font-size:13px;font-weight:600;}"
                "#SoundPreviewStatus{color:#52675B;font-size:11px;}"),
            m_state));
    }
    refreshDerivedStatus();
    emit appearanceChanged();
}

void SettingPage::showFeedback(const QString &message, bool success)
{
    m_feedbackLabel->setText(message);
    m_feedbackLabel->setProperty("success", success);
    m_feedbackLabel->style()->unpolish(m_feedbackLabel);
    m_feedbackLabel->style()->polish(m_feedbackLabel);
    m_feedbackLabel->setVisible(true);
    QTimer::singleShot(2600, m_feedbackLabel, [label = m_feedbackLabel]() {
        label->setVisible(false);
    });
}
