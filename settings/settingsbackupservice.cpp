#include "settingsbackupservice.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

bool SettingsBackupService::exportToFile(
    const QString &filePath,
    const SettingsState &state,
    QString *errorMessage) const
{
    // root 是备份文件的顶层 JSON 对象；每个 insert 都对应一个可恢复的设置字段。
    QJsonObject root;
    // formatVersion 用来兼容未来备份格式变化，导入时会先检查版本。
    root.insert(QStringLiteral("formatVersion"), 1);
    root.insert(QStringLiteral("exportedAt"), QDateTime::currentDateTime().toString(Qt::ISODate));
    root.insert(QStringLiteral("profileName"), state.profileName);
    root.insert(QStringLiteral("profileBio"), state.profileBio);
    root.insert(QStringLiteral("profileOccupation"), state.profileOccupation);
    root.insert(QStringLiteral("profileLocation"), state.profileLocation);
    root.insert(QStringLiteral("reminderEnabled"), state.reminderEnabled);
    root.insert(QStringLiteral("reminderTime"), state.reminderTime.toString(QStringLiteral("HH:mm")));
    root.insert(QStringLiteral("notificationSound"), state.notificationSound);
    root.insert(QStringLiteral("reminderSoundIndex"), state.reminderSoundIndex);
    root.insert(QStringLiteral("reminderSoundPath"), state.reminderSoundPath);
    root.insert(QStringLiteral("aiSuggestionEnabled"), state.aiSuggestionEnabled);
    // 备份 DeepSeek 模型选择，让用户恢复后仍使用相同模型。
    root.insert(QStringLiteral("aiModel"), state.aiModel);
    // 备份心理辅导上下文隐私开关，但不备份 API Key，避免 JSON 文件泄露密钥。
    root.insert(QStringLiteral("counselingContextEnabled"), state.counselingContextEnabled);
    root.insert(QStringLiteral("autoBackupEnabled"), state.autoBackupEnabled);
    root.insert(QStringLiteral("cloudSyncEnabled"), state.cloudSyncEnabled);
    root.insert(QStringLiteral("appearanceIndex"), state.appearanceIndex);
    root.insert(QStringLiteral("customAccentColor"), state.customAccentColor);
    root.insert(QStringLiteral("customTextColor"), state.customTextColor);
    root.insert(QStringLiteral("fontSizeIndex"), state.fontSizeIndex);
    root.insert(QStringLiteral("startPageIndex"), state.startPageIndex);
    root.insert(QStringLiteral("aiScopeIndex"), state.aiScopeIndex);
    root.insert(QStringLiteral("retentionIndex"), state.retentionIndex);
    root.insert(QStringLiteral("dataDirectory"), state.dataDirectory);

    // QFile 打开失败通常是目录权限或路径无效，错误通过 errorMessage 返回给设置页展示。
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("无法写入备份文件，请检查目录权限。");
        }
        return false;
    }

    // 使用缩进格式便于用户直接打开 JSON 检查内容。
    const qint64 written = file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (written <= 0) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("备份文件写入失败。");
        }
        return false;
    }
    return true;
}

bool SettingsBackupService::importFromFile(
    const QString &filePath,
    SettingsState *state,
    QString *errorMessage) const
{
    // state 为空说明调用者没有提供接收对象，直接失败比崩溃更适合设置页反馈。
    if (state == nullptr) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("导入目标无效。");
        }
        return false;
    }

    // 从用户选择的 JSON 文件读取备份内容。
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("无法读取备份文件。");
        }
        return false;
    }

    // 解析失败或根节点不是对象，说明这不是本应用支持的设置备份。
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("备份文件格式不正确。");
        }
        return false;
    }

    // 只接受当前格式版本，避免把未来未知结构错误导入到当前 SettingsState。
    const QJsonObject root = document.object();
    if (root.value(QStringLiteral("formatVersion")).toInt() != 1) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("暂不支持此备份版本。");
        }
        return false;
    }

    // 以传入 state 为底稿导入，旧备份缺字段时保留当前默认值或现有值。
    SettingsState imported = *state;
    imported.profileName = root.value(QStringLiteral("profileName")).toString(imported.profileName);
    imported.profileBio = root.value(QStringLiteral("profileBio")).toString(imported.profileBio);
    imported.profileOccupation = root.value(
        QStringLiteral("profileOccupation")).toString(imported.profileOccupation);
    imported.profileLocation = root.value(
        QStringLiteral("profileLocation")).toString(imported.profileLocation);
    imported.reminderEnabled = root.value(QStringLiteral("reminderEnabled")).toBool(imported.reminderEnabled);
    imported.notificationSound = root.value(QStringLiteral("notificationSound")).toBool(imported.notificationSound);
    imported.reminderSoundIndex = root.value(
        QStringLiteral("reminderSoundIndex")).toInt(imported.reminderSoundIndex);
    imported.reminderSoundPath = root.value(
        QStringLiteral("reminderSoundPath")).toString(imported.reminderSoundPath);
    imported.aiSuggestionEnabled = root.value(QStringLiteral("aiSuggestionEnabled")).toBool(imported.aiSuggestionEnabled);
    // 恢复 DeepSeek 模型名；旧备份没有该字段时保持当前默认 deepseek-chat。
    imported.aiModel = root.value(QStringLiteral("aiModel")).toString(imported.aiModel);
    // 恢复隐私上下文开关；API Key 不从备份恢复，仍需用户在设置页确认保存。
    imported.counselingContextEnabled = root.value(
        QStringLiteral("counselingContextEnabled")).toBool(imported.counselingContextEnabled);
    imported.autoBackupEnabled = root.value(QStringLiteral("autoBackupEnabled")).toBool(imported.autoBackupEnabled);
    imported.cloudSyncEnabled = root.value(QStringLiteral("cloudSyncEnabled")).toBool(imported.cloudSyncEnabled);
    imported.appearanceIndex = root.value(QStringLiteral("appearanceIndex")).toInt(imported.appearanceIndex);
    imported.customAccentColor = root.value(
        QStringLiteral("customAccentColor")).toString(imported.customAccentColor);
    imported.customTextColor = root.value(
        QStringLiteral("customTextColor")).toString(imported.customTextColor);
    imported.fontSizeIndex = root.value(
        QStringLiteral("fontSizeIndex")).toInt(imported.fontSizeIndex);
    imported.startPageIndex = root.value(QStringLiteral("startPageIndex")).toInt(imported.startPageIndex);
    imported.aiScopeIndex = root.value(QStringLiteral("aiScopeIndex")).toInt(imported.aiScopeIndex);
    imported.retentionIndex = root.value(QStringLiteral("retentionIndex")).toInt(imported.retentionIndex);
    imported.dataDirectory = root.value(
        QStringLiteral("dataDirectory")).toString(imported.dataDirectory);

    // reminderTime 以 HH:mm 字符串保存，导入时先校验有效性再覆盖。
    const QTime importedTime = QTime::fromString(
        root.value(QStringLiteral("reminderTime")).toString(), QStringLiteral("HH:mm"));
    if (importedTime.isValid()) {
        imported.reminderTime = importedTime;
    }

    // 最后一次性写回调用方提供的 state，确保中途失败不会污染原状态。
    *state = imported;
    return true;
}
