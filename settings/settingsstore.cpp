#include "settingsstore.h"

#include <QCryptographicHash>
#include <QSettings>

namespace {

/// 所有模块使用同一组织名与应用名，确保设置数据落在统一位置。
QSettings applicationSettings()
{
    return QSettings(QStringLiteral("Sequence"), QStringLiteral("PersonalGrowthSystem"));
}

}

SettingsState SettingsStore::load() const
{
    // QSettings 会按组织名和应用名定位真实存储位置，测试中可通过 setPath 重定向到临时目录。
    const QSettings settings = applicationSettings();
    // 先构造默认状态；后续每个 value() 都把默认值作为兜底，保证新增字段兼容旧配置。
    SettingsState state;

    // 个人资料分组用于设置页展示头像、昵称、签名和身份信息。
    state.profileName = settings.value(
        QStringLiteral("profile/name"), state.profileName).toString();
    state.profileBio = settings.value(
        QStringLiteral("profile/bio"), state.profileBio).toString();
    state.profileOccupation = settings.value(
        QStringLiteral("profile/occupation"), state.profileOccupation).toString();
    state.profileLocation = settings.value(
        QStringLiteral("profile/location"), state.profileLocation).toString();
    state.avatarPath = settings.value(
        QStringLiteral("profile/avatarPath"), state.avatarPath).toString();
    state.reminderEnabled = settings.value(
        QStringLiteral("settings/reminderEnabled"), state.reminderEnabled).toBool();
    state.reminderTime = settings.value(
        QStringLiteral("settings/reminderTime"), state.reminderTime).toTime();
    state.notificationSound = settings.value(
        QStringLiteral("settings/notificationSound"), state.notificationSound).toBool();
    state.reminderSoundIndex = settings.value(
        QStringLiteral("settings/reminderSoundIndex"),
        state.reminderSoundIndex).toInt();
    state.reminderSoundPath = settings.value(
        QStringLiteral("settings/reminderSoundPath"), state.reminderSoundPath).toString();
    // 兼容旧版本：已有自定义声音但尚未保存来源索引时，自动迁移到“自定义”。
    if (!state.reminderSoundPath.isEmpty()
        && !settings.contains(QStringLiteral("settings/reminderSoundIndex"))) {
        state.reminderSoundIndex = 3;
    }
    state.aiSuggestionEnabled = settings.value(
        QStringLiteral("settings/aiSuggestion"), state.aiSuggestionEnabled).toBool();
    // API Key 只有在设置页点击“确认保存”后才写入；这里负责在下次启动时读回输入框。
    state.aiApiKey = settings.value(
        QStringLiteral("settings/aiApiKey"), state.aiApiKey).toString();
    // DeepSeek 模型以字符串保存，AI 引擎后续可直接读取模型名而不必理解下拉框索引。
    state.aiModel = settings.value(
        QStringLiteral("settings/aiModel"), state.aiModel).toString();
    // 心理辅导上下文开关是隐私边界：关闭时 AI 不应读取个人说明书或成长记录。
    state.counselingContextEnabled = settings.value(
        QStringLiteral("settings/counselingContextEnabled"),
        state.counselingContextEnabled).toBool();
    // 下面继续读取备份、同步、隐私锁、主题、启动页等常规设置。
    state.autoBackupEnabled = settings.value(
        QStringLiteral("settings/autoBackup"), state.autoBackupEnabled).toBool();
    state.cloudSyncEnabled = settings.value(
        QStringLiteral("settings/cloudSync"), state.cloudSyncEnabled).toBool();
    state.privacyLockEnabled = settings.value(
        QStringLiteral("settings/privacyLock"), state.privacyLockEnabled).toBool();
    state.appearanceIndex = settings.value(
        QStringLiteral("settings/appearance"), state.appearanceIndex).toInt();
    state.customAccentColor = settings.value(
        QStringLiteral("settings/customAccentColor"), state.customAccentColor).toString();
    state.customTextColor = settings.value(
        QStringLiteral("settings/customTextColor"), state.customTextColor).toString();
    state.fontSizeIndex = settings.value(
        QStringLiteral("settings/fontSizeIndex"), state.fontSizeIndex).toInt();
    state.startPageIndex = settings.value(
        QStringLiteral("settings/startPage"), state.startPageIndex).toInt();
    state.aiScopeIndex = settings.value(
        QStringLiteral("settings/aiScope"), state.aiScopeIndex).toInt();
    state.retentionIndex = settings.value(
        QStringLiteral("settings/retention"), state.retentionIndex).toInt();
    state.dataDirectory = settings.value(
        QStringLiteral("settings/dataDirectory"), state.dataDirectory).toString();
    state.lastSync = settings.value(QStringLiteral("settings/lastSync")).toDateTime();
    state.lastBackup = settings.value(QStringLiteral("settings/lastBackup")).toDateTime();
    return state;
}

void SettingsStore::save(const SettingsState &state) const
{
    // save 是唯一写入 QSettings 的集中出口，设置页不直接散写键值，便于教学和维护。
    QSettings settings = applicationSettings();
    // 个人资料放在 profile 分组；reset() 只清 settings 分组时会保留资料。
    settings.setValue(QStringLiteral("profile/name"), state.profileName);
    settings.setValue(QStringLiteral("profile/bio"), state.profileBio);
    settings.setValue(QStringLiteral("profile/occupation"), state.profileOccupation);
    settings.setValue(QStringLiteral("profile/location"), state.profileLocation);
    settings.setValue(QStringLiteral("profile/avatarPath"), state.avatarPath);
    settings.setValue(QStringLiteral("settings/reminderEnabled"), state.reminderEnabled);
    settings.setValue(QStringLiteral("settings/reminderTime"), state.reminderTime);
    settings.setValue(QStringLiteral("settings/notificationSound"), state.notificationSound);
    settings.setValue(QStringLiteral("settings/reminderSoundIndex"), state.reminderSoundIndex);
    settings.setValue(QStringLiteral("settings/reminderSoundPath"), state.reminderSoundPath);
    settings.setValue(QStringLiteral("settings/aiSuggestion"), state.aiSuggestionEnabled);
    // API Key 由设置页确认按钮写入 m_state 后保存；这里不做校验，只负责持久化。
    settings.setValue(QStringLiteral("settings/aiApiKey"), state.aiApiKey);
    // DeepSeek 模型名直接落盘，例如 deepseek-chat 或 deepseek-reasoner。
    settings.setValue(QStringLiteral("settings/aiModel"), state.aiModel);
    // 隐私上下文开关落盘后，AI 页面可读取它来决定是否带入个人成长数据。
    settings.setValue(
        QStringLiteral("settings/counselingContextEnabled"),
        state.counselingContextEnabled);
    settings.setValue(QStringLiteral("settings/autoBackup"), state.autoBackupEnabled);
    settings.setValue(QStringLiteral("settings/cloudSync"), state.cloudSyncEnabled);
    settings.setValue(QStringLiteral("settings/privacyLock"), state.privacyLockEnabled);
    settings.setValue(QStringLiteral("settings/appearance"), state.appearanceIndex);
    settings.setValue(QStringLiteral("settings/customAccentColor"), state.customAccentColor);
    settings.setValue(QStringLiteral("settings/customTextColor"), state.customTextColor);
    settings.setValue(QStringLiteral("settings/fontSizeIndex"), state.fontSizeIndex);
    settings.setValue(QStringLiteral("settings/startPage"), state.startPageIndex);
    settings.setValue(QStringLiteral("settings/aiScope"), state.aiScopeIndex);
    settings.setValue(QStringLiteral("settings/retention"), state.retentionIndex);
    settings.setValue(QStringLiteral("settings/dataDirectory"), state.dataDirectory);
    settings.setValue(QStringLiteral("settings/lastSync"), state.lastSync);
    settings.setValue(QStringLiteral("settings/lastBackup"), state.lastBackup);
    // sync() 强制刷新到底层存储，确保用户刚保存的 API Key、主题或隐私开关不会停留在内存中。
    settings.sync();
}

void SettingsStore::reset() const
{
    // 只清空 settings 分组：主题、提醒、AI Key、DeepSeek 模型、隐私开关等都会恢复默认。
    QSettings settings = applicationSettings();
    settings.beginGroup(QStringLiteral("settings"));
    settings.remove(QString());
    settings.endGroup();
    settings.sync();
}

bool SettingsStore::hasPrivacyPin() const
{
    // 隐私锁 PIN 单独用哈希保存，页面状态 privacyLockEnabled 只负责 UI 语义。
    return !applicationSettings().value(
        QStringLiteral("settings/privacyPinHash")).toString().isEmpty();
}

bool SettingsStore::verifyPrivacyPin(const QString &pin) const
{
    // 验证时只比较 SHA-256 哈希，不把明文 PIN 与配置文件内容直接比较。
    const QString storedHash = applicationSettings().value(
        QStringLiteral("settings/privacyPinHash")).toString();
    return !storedHash.isEmpty() && storedHash == hashPin(pin);
}

void SettingsStore::setPrivacyPin(const QString &pin) const
{
    // 开启隐私锁时写入哈希，避免在 QSettings 中留下四位 PIN 明文。
    QSettings settings = applicationSettings();
    settings.setValue(QStringLiteral("settings/privacyPinHash"), hashPin(pin));
    settings.sync();
}

void SettingsStore::clearPrivacyPin() const
{
    // 关闭隐私锁时删除哈希；下一次 hasPrivacyPin() 会返回 false。
    QSettings settings = applicationSettings();
    settings.remove(QStringLiteral("settings/privacyPinHash"));
    settings.sync();
}

QString SettingsStore::hashPin(const QString &pin) const
{
    // SHA-256 用于教学演示“不可逆保存”，真实高安全场景还应加入盐和 KDF。
    const QByteArray digest = QCryptographicHash::hash(
        pin.toUtf8(), QCryptographicHash::Sha256);
    return QString::fromLatin1(digest.toHex());
}
