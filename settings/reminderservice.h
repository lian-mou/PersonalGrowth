#ifndef SETTINGS_REMINDERSERVICE_H
#define SETTINGS_REMINDERSERVICE_H

#include "settingsstore.h"

#include <QObject>

class QAudioOutput;
class QMediaPlayer;
class QSoundEffect;
class QTimer;

/// 应用级每日提醒服务，独立于设置页生命周期负责调度和音频播放。
class ReminderService final : public QObject
{
    Q_OBJECT

public:
    explicit ReminderService(QObject *parent = nullptr);

    // 重新从 QSettings 读取提醒设置，并根据启用状态安排下一次检查。
    void reload();
    // 设置页试听入口：读取当前声音配置并播放，但不会触发正式提醒浮层。
    bool playPreview(QString *errorMessage = nullptr);
    // 停止试听声音，只影响 previewMode。
    void stopPreview();
    // 停止当前任何声音，包括试听和正式提醒；主窗口“停止声音”按钮会调用它。
    void stopCurrentSound();
    // 返回试听是否处于请求或播放状态，便于设置页切换“试听/停止”按钮。
    bool isPreviewing() const;
    // 返回正式提醒声音是否处于播放状态，便于主窗口浮层更新按钮。
    bool isReminderPlaying() const;
    // 计算当前应该播放的声音文件路径，自定义缺失时回退内置 WAV。
    QString effectiveSoundPath(QString *errorMessage = nullptr) const;
    // 把声音配置转换成用户可读名称，设置页和主窗口提醒浮层共用。
    static QString soundName(const SettingsState &state);

    // 根据当前时间和设置时间计算下一次触发点，测试用它验证跨天逻辑。
    static QDateTime nextTrigger(
        const SettingsState &state,
        const QDateTime &now = QDateTime::currentDateTime());

signals:
    // 到点提醒已触发；主窗口收到后显示提醒浮层。
    void reminderTriggered();
    // 播放失败或回退时发出，设置页会显示反馈。
    void playbackFailed(const QString &message);
    // 某个声音文件开始播放，测试用它确认没有静默失败。
    void soundPlaybackStarted(const QString &filePath, bool preview);
    // 试听播放状态变化，设置页试听浮层根据它更新。
    void previewStateChanged(bool playing);
    // 正式提醒播放状态变化，主窗口提醒浮层根据它更新。
    void reminderPlaybackStateChanged(bool playing);

private:
    // 根据设置启停 1 秒巡检定时器。
    void scheduleNext();
    // 每秒检查是否进入提醒分钟，并避免同一分钟重复触发。
    void checkReminder();
    // 正式提醒播放入口：重新读取设置、检查声音开关、播放文件。
    void playConfiguredSound();
    // 播放指定文件，WAV 优先使用轻量播放路径，其他格式使用 QMediaPlayer。
    bool playFile(const QString &filePath, QString *errorMessage = nullptr);
    // 自定义音频无法播放时回退到内置 WAV，保证到点提醒不静默失败。
    bool playBuiltInFallback(QString *errorMessage = nullptr);
    // 播放器确认开始后统一发信号，并关闭 watchdog。
    void confirmPlaybackStarted(const QString &filePath, bool preview);
    // 生成或返回内置 WAV 文件路径。
    QString ensureBuiltInSound(int soundIndex, QString *errorMessage = nullptr) const;

    // ReminderService 自己读取 QSettings，不依赖 SettingPage 生命周期。
    SettingsStore m_store;
    SettingsState m_state;
    QTimer *m_timer = nullptr;
    QMediaPlayer *m_player = nullptr;
    QAudioOutput *m_audioOutput = nullptr;
    QSoundEffect *m_soundEffect = nullptr;
    QTimer *m_playbackWatchdog = nullptr;
    bool m_fallbackAttempted = false;
    bool m_previewMode = false;
    bool m_reminderPlaybackActive = false;
    bool m_pendingPreview = false;
    bool m_nativePlayback = false;
    quint64 m_playbackGeneration = 0;
    QString m_pendingFilePath;
    QDateTime m_lastCheck;
    QString m_lastTriggerKey;
};

#endif // SETTINGS_REMINDERSERVICE_H
