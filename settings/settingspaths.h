#ifndef SETTINGS_SETTINGSPATHS_H
#define SETTINGS_SETTINGSPATHS_H

#include <QString>

struct SettingsState;

/// 统一解析应用托管文件的目录，避免头像、声音和备份各自使用硬编码路径。
namespace SettingsPaths {

// 默认托管目录；当用户没有选择数据目录时，所有头像、声音、备份都落在这里。
QString defaultDataDirectory();
// 根据 SettingsState 解析最终数据目录，负责处理空字符串和相对路径兜底。
QString dataDirectory(const SettingsState &state);
// 头像等个人资料文件存放目录。
QString profileDirectory(const SettingsState &state);
// 提醒声音和内置 WAV 文件存放目录。
QString soundDirectory(const SettingsState &state);
// 手动备份文件存放目录。
QString backupDirectory(const SettingsState &state);
// 自动备份文件存放目录。
QString automaticBackupDirectory(const SettingsState &state);
// 为导入文件生成不覆盖旧文件的可用路径，同名时追加编号。
QString availableFilePath(
    const QString &directory,
    const QString &originalFileName);
// 创建设置页需要的所有托管目录。
bool ensureDataDirectories(const SettingsState &state, QString *errorMessage = nullptr);
// 复制目录内容，用于用户更改文件存放位置时迁移头像、声音和备份。
bool copyDirectoryContents(
    const QString &sourceDirectory,
    const QString &destinationDirectory,
    QString *errorMessage = nullptr);

}

#endif // SETTINGS_SETTINGSPATHS_H
