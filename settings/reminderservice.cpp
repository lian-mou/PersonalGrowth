#include "reminderservice.h"

#include "settingspaths.h"

#include <QAudioOutput>
#include <QAudioDevice>
#include <QDataStream>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMediaPlayer>
#include <QMediaDevices>
#include <QSoundEffect>
#include <QTimer>
#include <QUrl>
#include <QtMath>

#ifdef Q_OS_WIN
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#endif

namespace {

constexpr int SampleRate = 44100;
constexpr int ChannelCount = 1;
constexpr int BitsPerSample = 16;
constexpr int DurationMilliseconds = 1250;

/// 根据内置方案写入不同节奏和音高的 WAV，保证默认选择也有实际差异。
bool writeBuiltInReminderWave(
    const QString &filePath,
    int soundIndex,
    QString *errorMessage)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("无法创建内置提醒声音。");
        }
        return false;
    }

    const int sampleCount = SampleRate * DurationMilliseconds / 1000;
    const quint32 dataSize = sampleCount * ChannelCount * BitsPerSample / 8;
    QDataStream stream(&file);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream.writeRawData("RIFF", 4);
    stream << quint32(36 + dataSize);
    stream.writeRawData("WAVEfmt ", 8);
    stream << quint32(16) << quint16(1) << quint16(ChannelCount);
    stream << quint32(SampleRate);
    stream << quint32(SampleRate * ChannelCount * BitsPerSample / 8);
    stream << quint16(ChannelCount * BitsPerSample / 8) << quint16(BitsPerSample);
    stream.writeRawData("data", 4);
    stream << dataSize;

    for (int index = 0; index < sampleCount; ++index) {
        const qreal seconds = static_cast<qreal>(index) / SampleRate;
        qreal frequency = 659.25;
        qreal localTime = seconds;
        qreal noteLength = 0.48;
        if (soundIndex == 1) {
            const int note = qMin(2, static_cast<int>(seconds / 0.34));
            const qreal frequencies[] = {783.99, 987.77, 1174.66};
            frequency = frequencies[note];
            localTime = seconds - note * 0.34;
            noteLength = 0.27;
        } else if (soundIndex == 2) {
            frequency = seconds < 0.56 ? 440.00 : 554.37;
            localTime = seconds < 0.56 ? seconds : seconds - 0.62;
            noteLength = 0.52;
        } else {
            frequency = seconds < 0.48 ? 659.25 : 783.99;
            localTime = seconds < 0.48 ? seconds : seconds - 0.54;
        }
        const qreal attack = qMin<qreal>(1.0, qMax<qreal>(0.0, localTime) / 0.025);
        const qreal release = qMin<qreal>(
            1.0,
            qMax<qreal>(0.0, (noteLength - localTime) / 0.10));
        const qreal envelope = attack * release;
        const qint16 sample = static_cast<qint16>(
            23000.0 * envelope * qSin(2.0 * M_PI * frequency * seconds));
        stream << sample;
    }
    return stream.status() == QDataStream::Ok;
}

}

ReminderService::ReminderService(QObject *parent)
    : QObject(parent)
    , m_timer(new QTimer(this))
    , m_player(new QMediaPlayer(this))
    , m_audioOutput(new QAudioOutput(this))
    , m_soundEffect(new QSoundEffect(this))
    , m_playbackWatchdog(new QTimer(this))
{
    // 构造函数一次性准备所有播放后端：QMediaPlayer、QSoundEffect 和 Windows 原生 WAV 播放。
    // 使用短周期巡检而不是单个长定时器，避免分钟精度、睡眠唤醒和系统时间变化漏触发。
    m_timer->setInterval(1000);
    m_timer->setTimerType(Qt::PreciseTimer);
    m_audioOutput->setDevice(QMediaDevices::defaultAudioOutput());
    m_audioOutput->setMuted(false);
    m_audioOutput->setVolume(1.0F);
    m_player->setAudioOutput(m_audioOutput);
    m_soundEffect->setAudioDevice(QMediaDevices::defaultAudioOutput());
    m_soundEffect->setLoopCount(1);
    m_soundEffect->setVolume(1.0F);
    m_playbackWatchdog->setSingleShot(true);
    m_playbackWatchdog->setInterval(1500);

    connect(m_timer, &QTimer::timeout, this, &ReminderService::checkReminder);
    connect(m_playbackWatchdog, &QTimer::timeout, this, [this]() {
        if (m_pendingFilePath.isEmpty()) {
            return;
        }
        QString error;
        if (!playBuiltInFallback(&error)) {
            emit playbackFailed(error.isEmpty()
                ? QStringLiteral("音频设备没有开始播放提醒声音。")
                : error);
        } else {
            emit playbackFailed(QStringLiteral("自定义声音未能播放，已自动改用内置提示音。"));
        }
    });
    connect(m_player, &QMediaPlayer::errorOccurred, this, [this](
                QMediaPlayer::Error error,
                const QString &message) {
        if (error == QMediaPlayer::NoError) {
            return;
        }
        QString fallbackError;
        const QString defaultSound = ensureBuiltInSound(0, &fallbackError);
        const QString failedSound = m_player->source().toLocalFile();
        if (!m_fallbackAttempted
            && !defaultSound.isEmpty()
            && QDir::cleanPath(failedSound) != QDir::cleanPath(defaultSound)) {
            QString fallbackError;
            playBuiltInFallback(&fallbackError);
            emit playbackFailed(QStringLiteral("自定义声音无法播放，已改用内置提示音。"));
            return;
        }
        emit playbackFailed(
            !fallbackError.isEmpty()
                ? fallbackError
                : (message.isEmpty()
                    ? QStringLiteral("提醒声音播放失败。")
                    : message));
    });
    connect(
        m_player,
        &QMediaPlayer::playbackStateChanged,
        this,
        [this](QMediaPlayer::PlaybackState state) {
            if (state == QMediaPlayer::PlayingState && !m_pendingFilePath.isEmpty()) {
                confirmPlaybackStarted(m_pendingFilePath, m_pendingPreview);
            }
            if (state == QMediaPlayer::StoppedState) {
                if (m_previewMode) {
                    m_previewMode = false;
                    emit previewStateChanged(false);
                }
                if (m_reminderPlaybackActive) {
                    m_reminderPlaybackActive = false;
                    emit reminderPlaybackStateChanged(false);
                }
            }
        });
    connect(m_soundEffect, &QSoundEffect::playingChanged, this, [this]() {
        if (m_soundEffect->isPlaying() && !m_pendingFilePath.isEmpty()) {
            confirmPlaybackStarted(m_pendingFilePath, m_pendingPreview);
            return;
        }
        if (m_previewMode && !m_soundEffect->isPlaying()) {
            m_previewMode = false;
            emit previewStateChanged(false);
        }
        if (m_reminderPlaybackActive && !m_soundEffect->isPlaying()) {
            m_reminderPlaybackActive = false;
            emit reminderPlaybackStateChanged(false);
        }
    });
    connect(m_soundEffect, &QSoundEffect::statusChanged, this, [this]() {
        if (m_soundEffect->status() != QSoundEffect::Error) {
            return;
        }
        emit playbackFailed(QStringLiteral("内置提醒声音加载失败，请检查系统音频设备。"));
    });
    reload();
}

void ReminderService::reload()
{
    // 设置页保存提醒时间、声音或开关后会发 settingsChanged，主窗口再调用 reload。
    m_state = m_store.load();
    scheduleNext();
}

bool ReminderService::playPreview(QString *errorMessage)
{
    // 新试听开始前终止上一段音频，避免多个播放器同时占用输出设备。
    stopCurrentSound();
    // 试听前重新读取 QSettings，确保刚确认保存的声音或开关立即生效。
    m_state = m_store.load();
    const QString soundPath = effectiveSoundPath(errorMessage);
    m_previewMode = true;
    if (!soundPath.isEmpty() && playFile(soundPath, errorMessage)) {
        emit previewStateChanged(true);
        return true;
    }
    m_previewMode = false;
    return false;
}

void ReminderService::stopPreview()
{
    if (!m_previewMode) {
        return;
    }
    stopCurrentSound();
}

void ReminderService::stopCurrentSound()
{
    // 先记住旧状态，停止后才能准确发出 preview/reminder 状态变化信号。
    const bool previewWasActive = m_previewMode;
    const bool reminderWasActive = m_reminderPlaybackActive;

    // 递增播放代次，使旧音频注册的延迟完成回调不能影响下一次播放。
    ++m_playbackGeneration;
    m_previewMode = false;
    m_reminderPlaybackActive = false;
    m_pendingPreview = false;
    m_pendingFilePath.clear();
    m_playbackWatchdog->stop();
    m_player->stop();
    m_soundEffect->stop();
#ifdef Q_OS_WIN
    if (m_nativePlayback) {
        PlaySoundW(nullptr, nullptr, 0);
    }
#endif
    m_nativePlayback = false;

    if (previewWasActive) {
        emit previewStateChanged(false);
    }
    if (reminderWasActive) {
        emit reminderPlaybackStateChanged(false);
    }
}

bool ReminderService::isPreviewing() const
{
    // 加载本地媒体是异步过程，开始请求发出后即可允许用户立即停止。
    return m_previewMode;
}

bool ReminderService::isReminderPlaying() const
{
    return m_reminderPlaybackActive;
}

QString ReminderService::effectiveSoundPath(QString *errorMessage) const
{
    // 自定义声音存在时优先使用；如果文件被删除，就回退到内置提示音。
    if (m_state.reminderSoundIndex == 3
        && !m_state.reminderSoundPath.trimmed().isEmpty()
        && QFileInfo::exists(m_state.reminderSoundPath)) {
        return m_state.reminderSoundPath;
    }
    if (m_state.reminderSoundIndex == 3) {
        return ensureBuiltInSound(0, errorMessage);
    }
    return ensureBuiltInSound(qBound(0, m_state.reminderSoundIndex, 2), errorMessage);
}

QString ReminderService::soundName(const SettingsState &state)
{
    const QStringList names = {
        QStringLiteral("清风"),
        QStringLiteral("清铃"),
        QStringLiteral("专注")
    };
    if (state.reminderSoundIndex == 3) {
        return !state.reminderSoundPath.isEmpty()
            ? QStringLiteral("自定义：%1").arg(QFileInfo(state.reminderSoundPath).fileName())
            : QStringLiteral("自定义声音未选择");
    }
    return names.value(qBound(0, state.reminderSoundIndex, 2), names.first());
}

QDateTime ReminderService::nextTrigger(
    const SettingsState &state,
    const QDateTime &now)
{
    // 提醒关闭、时间无效或当前时间无效时，不安排下一次触发。
    if (!state.reminderEnabled || !state.reminderTime.isValid() || !now.isValid()) {
        return {};
    }
    QDateTime next(now.date(), state.reminderTime, now.timeZone());
    if (next <= now) {
        next = next.addDays(1);
    }
    return next;
}

void ReminderService::scheduleNext()
{
    m_timer->stop();
    m_lastCheck = QDateTime::currentDateTime();
    if (!m_state.reminderEnabled || !m_state.reminderTime.isValid()) {
        return;
    }
    m_timer->start();
    // 当前分钟刚被用户选中时立即检查，不要求等待到下一分钟或第二天。
    QTimer::singleShot(0, this, &ReminderService::checkReminder);
}

void ReminderService::checkReminder()
{
    // 每次检查使用当前系统时间，能够处理电脑睡眠唤醒后的时间跳变。
    const QDateTime now = QDateTime::currentDateTime();
    if (!m_state.reminderEnabled || !m_state.reminderTime.isValid()) {
        m_lastCheck = now;
        return;
    }

    const QDateTime scheduledToday(now.date(), m_state.reminderTime, now.timeZone());
    const bool withinScheduledMinute =
        now.time().hour() == m_state.reminderTime.hour()
        && now.time().minute() == m_state.reminderTime.minute();
    const bool crossedWhileInactive =
        m_lastCheck.isValid()
        && m_lastCheck < scheduledToday
        && now >= scheduledToday
        && m_lastCheck.secsTo(now) <= 12 * 60 * 60;
    const QString triggerKey = QStringLiteral("%1/%2")
        .arg(now.date().toString(Qt::ISODate))
        .arg(m_state.reminderTime.toString(QStringLiteral("HH:mm")));

    m_lastCheck = now;
    // 不在目标分钟、没有跨过目标时间，或本分钟已经触发过，就直接返回。
    if ((!withinScheduledMinute && !crossedWhileInactive)
        || triggerKey == m_lastTriggerKey) {
        return;
    }

    m_lastTriggerKey = triggerKey;
    playConfiguredSound();
    emit reminderTriggered();
}

void ReminderService::playConfiguredSound()
{
    // 到点前重新读取一次设置，避免页面之外的设置更新使用旧声音状态。
    stopCurrentSound();
    // 到点播放前重新读取一次设置，避免设置页刚改声音但服务仍使用旧状态。
    m_state = m_store.load();
    if (!m_state.notificationSound) {
        return;
    }
    m_previewMode = false;
    QString error;
    const QString soundPath = effectiveSoundPath(&error);
    if (soundPath.isEmpty() || !playFile(soundPath, &error)) {
        emit playbackFailed(error);
    }
}

bool ReminderService::playFile(const QString &filePath, QString *errorMessage)
{
    // 文件不存在时立即失败，调用方可以选择回退或把错误展示给用户。
    if (!QFileInfo::exists(filePath)) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("提醒声音文件不存在。");
        }
        return false;
    }
    m_player->stop();
    m_soundEffect->stop();
    m_playbackWatchdog->stop();
#ifdef Q_OS_WIN
    if (m_nativePlayback) {
        PlaySoundW(nullptr, nullptr, 0);
        m_nativePlayback = false;
    }
#endif
    m_fallbackAttempted = false;
    m_pendingPreview = m_previewMode;
    m_pendingFilePath = filePath;
    // 播放代次用于取消旧的延迟回调，避免上一段声音结束时误改新状态。
    const quint64 playbackGeneration = ++m_playbackGeneration;

    if (QFileInfo(filePath).suffix().compare(QStringLiteral("wav"), Qt::CaseInsensitive) == 0) {
#ifdef Q_OS_WIN
        // Windows 下 WAV 使用 PlaySoundW，启动更直接，也方便内置 WAV 在测试中稳定播放。
        const std::wstring nativePath = QDir::toNativeSeparators(filePath).toStdWString();
        if (PlaySoundW(
                nativePath.c_str(),
                nullptr,
                SND_FILENAME | SND_ASYNC | SND_NODEFAULT)) {
            m_nativePlayback = true;
            confirmPlaybackStarted(filePath, m_pendingPreview);
            const bool preview = m_pendingPreview;
            QTimer::singleShot(
                DurationMilliseconds + 100,
                this,
                [this, playbackGeneration, preview]() {
                    if (playbackGeneration != m_playbackGeneration || !m_nativePlayback) {
                        return;
                    }
                    m_nativePlayback = false;
                    if (preview && m_previewMode) {
                        m_previewMode = false;
                        emit previewStateChanged(false);
                    }
                    if (!preview && m_reminderPlaybackActive) {
                        m_reminderPlaybackActive = false;
                        emit reminderPlaybackStateChanged(false);
                    }
                });
            return true;
        }
#endif
        m_soundEffect->setSource(QUrl::fromLocalFile(filePath));
        m_soundEffect->play();
    } else {
        // 非 WAV 文件交给 QMediaPlayer，支持 mp3、m4a、ogg、flac 等用户导入格式。
        m_player->setSource(QUrl::fromLocalFile(filePath));
        m_player->play();
    }
    m_playbackWatchdog->start();
    return true;
}

bool ReminderService::playBuiltInFallback(QString *errorMessage)
{
    // 防止同一次失败链路无限递归回退。
    if (m_fallbackAttempted) {
        return false;
    }
    m_fallbackAttempted = true;
    const QString fallbackPath = ensureBuiltInSound(0, errorMessage);
    if (fallbackPath.isEmpty()) {
        return false;
    }
    m_player->stop();
    m_soundEffect->stop();
    m_pendingFilePath = fallbackPath;
#ifdef Q_OS_WIN
    const std::wstring nativePath =
        QDir::toNativeSeparators(fallbackPath).toStdWString();
    if (PlaySoundW(
            nativePath.c_str(),
            nullptr,
            SND_FILENAME | SND_ASYNC | SND_NODEFAULT)) {
        m_nativePlayback = true;
        confirmPlaybackStarted(fallbackPath, m_pendingPreview);
        const bool preview = m_pendingPreview;
        const quint64 playbackGeneration = ++m_playbackGeneration;
        QTimer::singleShot(
            DurationMilliseconds + 100,
            this,
            [this, playbackGeneration, preview]() {
                if (playbackGeneration != m_playbackGeneration || !m_nativePlayback) {
                    return;
                }
                m_nativePlayback = false;
                if (preview && m_previewMode) {
                    m_previewMode = false;
                    emit previewStateChanged(false);
                }
                if (!preview && m_reminderPlaybackActive) {
                    m_reminderPlaybackActive = false;
                    emit reminderPlaybackStateChanged(false);
                }
            });
        return true;
    }
#endif
    m_soundEffect->setSource(QUrl::fromLocalFile(fallbackPath));
    m_soundEffect->play();
    m_playbackWatchdog->start();
    return true;
}

void ReminderService::confirmPlaybackStarted(
    const QString &filePath,
    bool preview)
{
    // 播放已经确认开始，watchdog 不再需要继续等待。
    m_playbackWatchdog->stop();
    m_pendingFilePath.clear();
    if (!preview && !m_reminderPlaybackActive) {
        m_reminderPlaybackActive = true;
        emit reminderPlaybackStateChanged(true);
    }
    emit soundPlaybackStarted(filePath, preview);
}

QString ReminderService::ensureBuiltInSound(
    int soundIndex,
    QString *errorMessage) const
{
    // soundIndex 只允许 0、1、2，对应设置页里的三个内置音色。
    const int normalizedIndex = qBound(0, soundIndex, 2);
    const QString directory = SettingsPaths::soundDirectory(m_state);
    if (!QDir().mkpath(directory)) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("无法创建提醒声音目录。");
        }
        return {};
    }
    const QString path = QDir(directory).filePath(
        QStringLiteral("built-in-%1.wav").arg(normalizedIndex));
    if (QFileInfo(path).size() > 44) {
        return path;
    }
    return writeBuiltInReminderWave(path, normalizedIndex, errorMessage)
        ? path
        : QString();
}
