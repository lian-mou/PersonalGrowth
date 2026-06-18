#ifndef SETTINGPAGE_H
#define SETTINGPAGE_H

#include "settings/settingsbackupservice.h"
#include "settings/settingsstore.h"

#include <QWidget>

class QLabel;
class QFrame;
class QLineEdit;
class QPushButton;
class QScrollArea;
class QTimer;
class QVBoxLayout;
class ReminderService;
class SettingComboBox;
class SettingToggle;
class SettingTimeButton;

/// 设置中心页面，负责布局、交互编排和用户反馈。
class SettingPage : public QWidget
{
    Q_OBJECT

public:
    explicit SettingPage(
        ReminderService *reminderService = nullptr,
        QWidget *parent = nullptr);

signals:
    void appearanceChanged();
    void settingsChanged();

private:
    // 搭建设置页的滚动容器、内容根节点和基础 QSS；只负责“长什么样”的初始骨架。
    void buildUi();
    // 搭建页面标题与顶部反馈条，后续保存 API Key、主题、备份等都会通过这里反馈。
    void buildHeader(QVBoxLayout *rootLayout);
    // 把设置内容拆成主列和侧列，便于资料、偏好、隐私、同步等功能分区展示。
    void buildColumns(QVBoxLayout *rootLayout);
    // 建立“用户操作 -> collectUiToState -> SettingsStore::save -> settingsChanged”的保存链路。
    void connectSignals();
    // 把 QSettings 中加载出的 SettingsState 反向灌入控件，页面初始化和导入备份后都会调用。
    void applyStateToUi();
    // 从控件读取当前值写回 m_state，是 QSettings 持久化前的统一收口。
    void collectUiToState();
    // 通用保存入口：收集 UI、保存设置、通知外部服务刷新并显示教学反馈。
    void persist(const QString &feedback);
    // 页面顶部反馈条，告诉用户 API Key、DeepSeek 模型、隐私开关、主题或备份是否已生效。
    void showFeedback(const QString &message, bool success = true);
    // 刷新派生文案和启用状态，例如隐私锁、AI 读取范围、备份时间、数据目录摘要。
    void refreshDerivedStatus();

    // 创建个人资料卡片：头像、昵称摘要和“编辑资料”入口。
    QWidget *createProfileSection();
    // 创建使用偏好卡片：提醒、声音、AI Key、DeepSeek 模型、隐私开关和主题切换。
    QWidget *createPreferenceSection();
    // 创建数据与隐私卡片：AI 数据范围、保留策略、数据目录、备份恢复和隐私锁。
    QWidget *createDataSection();
    // 创建同步状态卡片：云同步开关、同步状态和手动同步按钮。
    QWidget *createSyncSection();
    // 创建账户能力卡片：展示当前个人版能力说明入口。
    QWidget *createAccountSection();
    // 创建安全建议卡片：引导用户开启隐私锁并快速创建备份。
    QWidget *createSecuritySection();
    // 创建系统健康卡片：展示设置存储、空间、数据格式等摘要。
    QWidget *createHealthSection();
    // 创建下拉选择行，复用统一标题、说明、控件的布局模式。
    QWidget *createChoiceRow(
        const QString &title,
        const QString &description,
        SettingComboBox **comboBox,
        const QStringList &choices);
    // 创建开关行，复用 SettingToggle，适合隐私、AI、同步等二选一设置。
    QWidget *createToggleRow(
        const QString &title,
        const QString &description,
        SettingToggle **toggle);

    // 打开资料弹窗并保存昵称、签名、职业、城市和头像托管副本。
    void editProfile();
    // 导出 JSON 设置备份；教学重点是先 collectUiToState，再序列化 SettingsState。
    void exportBackup();
    // 导入 JSON 设置备份；成功后 applyStateToUi，让界面和持久化状态重新对齐。
    void importBackup();
    // 在托管备份目录立即写一份时间戳备份，不需要用户选择文件。
    void createQuickBackup();
    // 恢复默认设置，同时清理隐私 PIN；不删除成长记录。
    void resetSettings();
    // 开关隐私锁：开启时设置 PIN，关闭时验证 PIN，PIN 哈希由 SettingsStore 管理。
    void togglePrivacyLock();
    // 模拟同步动作，更新最后同步时间；真实云同步接入前保留反馈链路。
    void syncNow();
    // 打开版本与能力说明弹窗，说明本地优先、隐私和 AI 控制能力。
    void showVersionDetails();
    // 打开外观编辑弹窗，保存主题索引、自定义主色、文字色和字号。
    void editAppearance();
    // 一键切换外观主题：在预设主题间循环，然后复用 applyAppearanceMode。
    void cycleAppearanceTheme();
    // 导入自定义提醒声音，复制到托管目录并切换为“自定义”。
    void chooseReminderSound();
    // 试听当前提醒声音，成功后弹出悬浮试听条。
    void previewReminderSound();
    // 停止试听，避免试听和正式提醒声音叠加。
    void stopReminderPreview();
    // 根据 ReminderService 播放状态更新试听悬浮条标题和按钮文案。
    void updatePreviewPopup(bool playing);
    // 处理提醒声音下拉框变化，自定义缺失时引导用户导入文件。
    void handleSoundSelection(int index);
    // 更改托管数据目录并复制旧目录内容，避免头像、声音、备份丢失。
    void chooseDataDirectory();
    // 打开当前托管数据目录，方便用户检查备份、头像和声音文件。
    void openDataDirectory();
    // 根据自动备份开关安排定时检查，到期后写入自动备份。
    void scheduleAutomaticBackup();
    // 真正写入自动备份文件；返回 bool 便于页面反馈失败原因。
    bool writeAutomaticBackup(QString *errorMessage = nullptr);
    // 应用外观主题到 QApplication、当前页面和试听浮层，并发出 appearanceChanged。
    void applyAppearanceMode();

    // SettingsStore 负责读写 QSettings，页面不直接散落读写键值。
    SettingsStore m_store;
    // SettingsBackupService 负责 JSON 备份序列化和反序列化。
    SettingsBackupService m_backupService;
    // m_state 是界面控件和 QSettings 之间的中间数据模型。
    SettingsState m_state;

    QLabel *m_nameLabel = nullptr;
    QLabel *m_avatarLabel = nullptr;
    QLabel *m_profileMetaLabel = nullptr;
    QLabel *m_feedbackLabel = nullptr;
    QLabel *m_syncStatusLabel = nullptr;
    QLabel *m_syncBadgeLabel = nullptr;
    QLabel *m_privacyStateLabel = nullptr;
    QLabel *m_backupStatusLabel = nullptr;
    QLabel *m_soundNameLabel = nullptr;
    QLabel *m_dataDirectoryLabel = nullptr;
    QLabel *m_aiScopeValueLabel = nullptr;
    // API Key 输入框：只在用户确认保存时进入 SettingsState，避免输入中途反复写 QSettings。
    QLineEdit *m_aiApiKeyEdit = nullptr;
    SettingTimeButton *m_reminderTimeButton = nullptr;
    SettingComboBox *m_appearanceCombo = nullptr;
    SettingComboBox *m_soundCombo = nullptr;
    // DeepSeek 模型选择框：保存为索引，后续 AI 引擎可根据索引映射具体模型名。
    SettingComboBox *m_aiModelCombo = nullptr;
    SettingComboBox *m_startPageCombo = nullptr;
    SettingComboBox *m_aiScopeCombo = nullptr;
    SettingComboBox *m_retentionCombo = nullptr;
    SettingToggle *m_reminderToggle = nullptr;
    SettingToggle *m_notificationSoundToggle = nullptr;
    SettingToggle *m_aiSuggestionToggle = nullptr;
    // AI 隐私开关：控制心理辅导是否允许读取个人说明书与成长记录作为上下文。
    SettingToggle *m_counselingContextToggle = nullptr;
    SettingToggle *m_autoBackupToggle = nullptr;
    SettingToggle *m_cloudSyncToggle = nullptr;
    // API Key 确认按钮：用户点击后才持久化密钥并给出明确反馈。
    QPushButton *m_confirmApiKeyButton = nullptr;
    QPushButton *m_previewSoundButton = nullptr;
    QFrame *m_soundPreviewPopup = nullptr;
    QLabel *m_previewSoundTitle = nullptr;
    QTimer *m_backupTimer = nullptr;
    ReminderService *m_reminderService = nullptr;
};

#endif // SETTINGPAGE_H
