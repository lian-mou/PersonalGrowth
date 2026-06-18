#include "settingspaths.h"

#include "settingsstore.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

namespace {

/// 递归复制托管目录，保留源文件以避免迁移中断造成数据丢失。
bool copyDirectory(
    const QString &sourceDirectory,
    const QString &destinationDirectory,
    QString *errorMessage)
{
    const QDir source(sourceDirectory);
    if (!source.exists()) {
        return true;
    }
    if (!QDir().mkpath(destinationDirectory)) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("无法创建新的文件存放目录。");
        }
        return false;
    }

    const QFileInfoList entries = source.entryInfoList(
        QDir::NoDotAndDotDot | QDir::Files | QDir::Dirs);
    for (const QFileInfo &entry : entries) {
        const QString destination = QDir(destinationDirectory).filePath(entry.fileName());
        if (entry.isDir()) {
            if (!copyDirectory(entry.absoluteFilePath(), destination, errorMessage)) {
                return false;
            }
            continue;
        }
        if (QFileInfo::exists(destination) && !QFile::remove(destination)) {
            if (errorMessage != nullptr) {
                *errorMessage = QStringLiteral("无法覆盖已有文件：%1").arg(destination);
            }
            return false;
        }
        if (!QFile::copy(entry.absoluteFilePath(), destination)) {
            if (errorMessage != nullptr) {
                *errorMessage = QStringLiteral("无法迁移文件：%1").arg(entry.fileName());
            }
            return false;
        }
    }
    return true;
}

}

QString SettingsPaths::defaultDataDirectory()
{
    // 默认数据目录放在用户文档目录下，便于用户手动找到备份和导入文件。
    return QDir(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation))
        .filePath(QStringLiteral("序往数据"));
}

QString SettingsPaths::dataDirectory(const SettingsState &state)
{
    // 用户未配置目录时使用默认目录；cleanPath 统一处理多余分隔符。
    const QString configured = QDir::cleanPath(state.dataDirectory.trimmed());
    return configured.isEmpty() || configured == QStringLiteral(".")
        ? defaultDataDirectory()
        : configured;
}

QString SettingsPaths::profileDirectory(const SettingsState &state)
{
    return QDir(dataDirectory(state)).filePath(QStringLiteral("profile"));
}

QString SettingsPaths::soundDirectory(const SettingsState &state)
{
    return QDir(dataDirectory(state)).filePath(QStringLiteral("sounds"));
}

QString SettingsPaths::backupDirectory(const SettingsState &state)
{
    return QDir(dataDirectory(state)).filePath(QStringLiteral("backups"));
}

QString SettingsPaths::automaticBackupDirectory(const SettingsState &state)
{
    return QDir(backupDirectory(state)).filePath(QStringLiteral("automatic"));
}

QString SettingsPaths::availableFilePath(
    const QString &directory,
    const QString &originalFileName)
{
    const QFileInfo originalInfo(originalFileName);
    const QString completeSuffix = originalInfo.completeSuffix();
    QString baseName = originalInfo.completeBaseName().trimmed();
    if (baseName.isEmpty()) {
        baseName = QStringLiteral("提醒声音");
    }

    const QDir targetDirectory(directory);
    const QString normalizedName = completeSuffix.isEmpty()
        ? baseName
        : QStringLiteral("%1.%2").arg(baseName, completeSuffix);
    QString candidate = targetDirectory.filePath(normalizedName);
    for (int copyIndex = 2; QFileInfo::exists(candidate); ++copyIndex) {
        const QString numberedName = completeSuffix.isEmpty()
            ? QStringLiteral("%1 (%2)").arg(baseName).arg(copyIndex)
            : QStringLiteral("%1 (%2).%3")
                .arg(baseName)
                .arg(copyIndex)
                .arg(completeSuffix);
        candidate = targetDirectory.filePath(numberedName);
    }
    return candidate;
}

bool SettingsPaths::ensureDataDirectories(
    const SettingsState &state,
    QString *errorMessage)
{
    // 设置页涉及多个托管子目录，统一创建可以减少各功能重复判断。
    const QStringList directories = {
        dataDirectory(state),
        profileDirectory(state),
        soundDirectory(state),
        backupDirectory(state),
        automaticBackupDirectory(state)
    };
    for (const QString &directory : directories) {
        if (!QDir().mkpath(directory)) {
            if (errorMessage != nullptr) {
                *errorMessage = QStringLiteral("无法创建文件存放目录：%1").arg(directory);
            }
            return false;
        }
    }
    return true;
}

bool SettingsPaths::copyDirectoryContents(
    const QString &sourceDirectory,
    const QString &destinationDirectory,
    QString *errorMessage)
{
    // 复制前转成绝对清理路径，避免相对路径比较误判。
    const QString source = QDir::cleanPath(QFileInfo(sourceDirectory).absoluteFilePath());
    const QString destination =
        QDir::cleanPath(QFileInfo(destinationDirectory).absoluteFilePath());
    if (source == destination) {
        return true;
    }
    if (destination.startsWith(source + QDir::separator(), Qt::CaseInsensitive)) {
        // 禁止把旧目录复制到自己的子目录，否则递归复制可能无限增长。
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("新位置不能位于当前文件目录内部。");
        }
        return false;
    }
    return copyDirectory(source, destination, errorMessage);
}
