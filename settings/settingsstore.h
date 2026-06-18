#ifndef SETTINGS_SETTINGSSTORE_H
#define SETTINGS_SETTINGSSTORE_H

#include <QDateTime>
#include <QString>
#include <QTime>

/// 设置页使用的稳定数据模型，避免界面控件直接散读 QSettings 键值。
struct SettingsState
{
    // 个人资料字段：设置页、主页问候和个人说明书摘要都可能读取这些展示信息。
    QString profileName = QStringLiteral("小序");
    QString profileBio = QStringLiteral("认真生活，也允许自己慢慢成长");
    QString profileOccupation;
    QString profileLocation;
    QString avatarPath;
    // 每日提醒字段：ReminderService 会根据这些值计算触发时间并播放声音。
    bool reminderEnabled = true;
    QTime reminderTime = QTime(21, 0);
    bool notificationSound = true;
    int reminderSoundIndex = 0;
    QString reminderSoundPath;
    // AI 建议总开关：控制是否在页面内展示或生成 AI 复盘建议。
    bool aiSuggestionEnabled = true;
    // 用户填写的 API Key：由设置页“确认保存”按钮写入，避免输入过程频繁持久化。
    QString aiApiKey;
    // 默认 DeepSeek 对话模型；设置页下拉框会在 deepseek-chat 和 deepseek-reasoner 间切换。
    QString aiModel = QStringLiteral("deepseek-chat");
    // 心理辅导隐私开关：为 false 时，AI 不应读取个人说明书或成长记录作为上下文。
    bool counselingContextEnabled = false;
    // 备份与同步偏好：页面负责保存开关，具体备份写入由 SettingsBackupService 完成。
    bool autoBackupEnabled = false;
    bool cloudSyncEnabled = true;
    // 隐私锁状态只表示是否开启；真正的 PIN 哈希单独保存在 QSettings 中。
    bool privacyLockEnabled = false;
    // 外观主题字段：appearanceIndex 选预设，自定义模式再读取主色、文字色和字号。
    int appearanceIndex = 0;
    QString customAccentColor = QStringLiteral("#4A7C63");
    QString customTextColor = QStringLiteral("#24352B");
    int fontSizeIndex = 1;
    // 启动页、AI 数据范围和本地数据保留策略都用索引保存，便于和下拉框同步。
    int startPageIndex = 0;
    int aiScopeIndex = 0;
    int retentionIndex = 0;
    // 托管数据目录为空时，SettingsPaths 会回退到“文档/序往数据”。
    QString dataDirectory;
    // 派生状态时间戳：用于设置页展示“最后同步/最后备份”。
    QDateTime lastSync;
    QDateTime lastBackup;
};

/// 集中管理设置持久化、默认值、PIN 哈希与状态校验。
class SettingsStore
{
public:
    SettingsState load() const;
    void save(const SettingsState &state) const;
    void reset() const;

    bool hasPrivacyPin() const;
    bool verifyPrivacyPin(const QString &pin) const;
    void setPrivacyPin(const QString &pin) const;
    void clearPrivacyPin() const;

private:
    QString hashPin(const QString &pin) const;
};

#endif // SETTINGS_SETTINGSSTORE_H
