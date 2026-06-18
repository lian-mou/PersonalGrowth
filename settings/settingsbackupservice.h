#ifndef SETTINGS_SETTINGSBACKUPSERVICE_H
#define SETTINGS_SETTINGSBACKUPSERVICE_H

#include "settingsstore.h"

#include <QString>

/// 负责设置备份文件的序列化与反序列化，不依赖任何界面控件。
class SettingsBackupService
{
public:
    // 把 SettingsState 写成 JSON 文件；注意当前实现备份 DeepSeek 模型和隐私开关，但不导出 API Key。
    bool exportToFile(
        const QString &filePath,
        const SettingsState &state,
        QString *errorMessage = nullptr) const;
    // 从 JSON 文件恢复 SettingsState；缺失字段保留调用方传入的当前值。
    bool importFromFile(
        const QString &filePath,
        SettingsState *state,
        QString *errorMessage = nullptr) const;
};

#endif // SETTINGS_SETTINGSBACKUPSERVICE_H
