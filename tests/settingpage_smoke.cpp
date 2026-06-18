#include "settingpage.h"
#include "settings/settingsbackupservice.h"
#include "settings/settingcontrols.h"
#include "settings/settingdialogs.h"
#include "settings/reminderservice.h"
#include "settings/settingspaths.h"
#include "settings/settingsstore.h"
#include "ui/theme.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QEventLoop>
#include <QFileInfo>
#include <QFont>
#include <QFrame>
#include <QElapsedTimer>
#include <QLineEdit>
#include <QImage>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTimer>
#include <QWheelEvent>
#include <QtTest/QTest>
#include <QtTest/QSignalSpy>

namespace {

/// 统一输出失败原因，让命令行测试能直接定位产品行为。
bool require(bool condition, const char *message)
{
    if (!condition) {
        qCritical("%s", message);
        return false;
    }
    return true;
}

/// 检查业务按钮同时具备稳定定位名和视觉角色属性。
bool verifyButton(
    SettingPage &page,
    const QString &objectName,
    const QString &expectedRole)
{
    auto *button = page.findChild<QPushButton *>(objectName);
    return require(button != nullptr, qPrintable(objectName + QStringLiteral(" is missing")))
        && require(button->property("settingRole").toString() == expectedRole,
                   qPrintable(objectName + QStringLiteral(" has no visual role")))
        && require(button->minimumHeight() >= 36,
                   qPrintable(objectName + QStringLiteral(" is too small")));
}

/// 按指定文件名保存一个完整弹窗，用于 Windows 中文视觉验收。
bool saveDialogPreview(
    QDialog &dialog,
    const QString &directory,
    const QString &fileName)
{
    if (directory.isEmpty()) {
        return true;
    }
    dialog.show();
    QApplication::processEvents();
    QDir().mkpath(directory);
    return require(
        dialog.grab().save(directory + QLatin1Char('/') + fileName),
        qPrintable(fileName + QStringLiteral(" screenshot failed")));
}

}

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QFont font(QStringLiteral("Microsoft YaHei UI"));
    font.setPixelSize(13);
    application.setFont(font);

    // 使用临时设置目录，测试不会读取或污染用户真实数据。
    QTemporaryDir settingsDirectory;
    if (!require(settingsDirectory.isValid(), "temporary settings directory is unavailable")) {
        return 1;
    }
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(
        QSettings::IniFormat,
        QSettings::UserScope,
        settingsDirectory.path());

    bool passed = true;

    // 验证设置模型可以完整保存并恢复。
    SettingsStore store;
    const QString avatarPath = settingsDirectory.filePath(QStringLiteral("avatar.png"));
    QImage avatarImage(96, 96, QImage::Format_ARGB32_Premultiplied);
    avatarImage.fill(QColor(QStringLiteral("#477C91")));
    passed &= require(avatarImage.save(avatarPath), "test avatar could not be created");
    SettingsState saved;
    saved.profileName = QStringLiteral("测试用户");
    saved.profileBio = QStringLiteral("持续记录真实变化");
    saved.profileOccupation = QStringLiteral("产品设计师");
    saved.profileLocation = QStringLiteral("杭州");
    saved.avatarPath = avatarPath;
    saved.appearanceIndex = 2;
    saved.customAccentColor = QStringLiteral("#336699");
    saved.customTextColor = QStringLiteral("#202A33");
    saved.fontSizeIndex = 2;
    saved.reminderEnabled = false;
    saved.notificationSound = false;
    saved.reminderSoundIndex = 2;
    saved.reminderSoundPath = settingsDirectory.filePath(QStringLiteral("reminder.wav"));
    saved.dataDirectory = settingsDirectory.filePath(QStringLiteral("managed-data"));
    saved.aiScopeIndex = 2;
    saved.startPageIndex = 3;
    store.save(saved);
    const SettingsState loaded = store.load();
    passed &= require(loaded.profileName == saved.profileName, "profile was not persisted");
    passed &= require(loaded.profileBio == saved.profileBio, "profile bio was not persisted");
    passed &= require(
        loaded.profileOccupation == saved.profileOccupation,
        "profile occupation was not persisted");
    passed &= require(loaded.appearanceIndex == 2, "appearance preset was not persisted");
    passed &= require(loaded.fontSizeIndex == 2, "font size was not persisted");
    passed &= require(loaded.avatarPath == avatarPath, "avatar path was not persisted");
    passed &= require(
        loaded.reminderSoundPath == saved.reminderSoundPath,
        "reminder sound path was not persisted");
    passed &= require(
        loaded.reminderSoundIndex == saved.reminderSoundIndex,
        "reminder sound preset was not persisted");
    passed &= require(
        loaded.dataDirectory == saved.dataDirectory,
        "data directory was not persisted");

    SettingsState customTheme = saved;
    customTheme.appearanceIndex = 3;
    customTheme.customAccentColor = QStringLiteral("#336699");
    customTheme.customTextColor = QStringLiteral("#202A33");
    const QString themed = UiTheme::themedStyle(
        QStringLiteral("color:#24352B;background:#4A7C63;"),
        customTheme);
    passed &= require(
        themed.contains(QStringLiteral("#202a33"), Qt::CaseInsensitive)
            && themed.contains(QStringLiteral("#336699"), Qt::CaseInsensitive),
        "custom theme colors were not applied");
    SettingsState blueTheme;
    blueTheme.appearanceIndex = 1;
    const QString navigationTheme = UiTheme::themedStyle(
        QStringLiteral(
            "#LeftSideBar{background:#2D5A3D;}"
            "#MenuButton:checked{background:#467A58;}"
            "#RecentPanel{background:#386B4B;}"
            "#Page{background:#F3F8F3;color:#315A42;}"),
        blueTheme);
    passed &= require(
        !navigationTheme.contains(QStringLiteral("#467A58"), Qt::CaseInsensitive)
            && !navigationTheme.contains(QStringLiteral("#386B4B"), Qt::CaseInsensitive)
            && !navigationTheme.contains(QStringLiteral("#315A42"), Qt::CaseInsensitive),
        "navigation or page colors stayed green after theme mapping");
    passed &= require(!loaded.reminderEnabled, "reminder state was not persisted");
    passed &= require(loaded.aiScopeIndex == 2, "AI scope was not persisted");
    passed &= require(loaded.startPageIndex == 3, "start page was not persisted");

    // PIN 必须以哈希形式保存，验证逻辑仍需可用。
    store.setPrivacyPin(QStringLiteral("0123"));
    passed &= require(store.verifyPrivacyPin(QStringLiteral("0123")), "PIN verification failed");
    passed &= require(
        !QSettings(QStringLiteral("Sequence"), QStringLiteral("PersonalGrowthSystem"))
             .value(QStringLiteral("settings/privacyPinHash"))
             .toString()
             .contains(QStringLiteral("0123")),
        "PIN was stored as plain text");

    // 验证备份服务能完成无界面的导出与导入。
    SettingsBackupService backupService;
    const QString backupPath = settingsDirectory.filePath(QStringLiteral("settings.json"));
    QString backupError;
    passed &= require(
        backupService.exportToFile(backupPath, saved, &backupError),
        qPrintable(backupError));
    SettingsState imported;
    passed &= require(
        backupService.importFromFile(backupPath, &imported, &backupError),
        qPrintable(backupError));
    passed &= require(imported.profileName == saved.profileName, "backup profile mismatch");
    passed &= require(imported.profileBio == saved.profileBio, "backup profile bio mismatch");
    passed &= require(
        imported.customAccentColor == saved.customAccentColor,
        "backup custom color mismatch");
    passed &= require(imported.aiScopeIndex == saved.aiScopeIndex, "backup AI scope mismatch");
    passed &= require(
        imported.reminderSoundPath == saved.reminderSoundPath,
        "backup reminder sound path mismatch");
    passed &= require(
        imported.reminderSoundIndex == saved.reminderSoundIndex,
        "backup reminder sound preset mismatch");
    passed &= require(
        imported.dataDirectory == saved.dataDirectory,
        "backup data directory mismatch");

    // 导入声音必须保留原始文件名，同名文件则使用可辨识编号而不是固定重命名。
    {
        const QString soundDirectory =
            settingsDirectory.filePath(QStringLiteral("named-sounds"));
        QDir().mkpath(soundDirectory);
        const QString originalName = QStringLiteral("晨间钢琴.m4a");
        const QString firstDestination =
            SettingsPaths::availableFilePath(soundDirectory, originalName);
        passed &= require(
            QFileInfo(firstDestination).fileName() == originalName,
            "first imported sound did not preserve its original file name");
        QFile firstImportedSound(firstDestination);
        passed &= require(
            firstImportedSound.open(QIODevice::WriteOnly)
                && firstImportedSound.write("audio") > 0,
            "named sound collision fixture could not be created");
        firstImportedSound.close();
        const QString secondDestination =
            SettingsPaths::availableFilePath(soundDirectory, originalName);
        passed &= require(
            QFileInfo(secondDestination).fileName()
                == QStringLiteral("晨间钢琴 (2).m4a"),
            "duplicate imported sound did not receive a numbered original name");
    }

    SettingsState reminderState;
    reminderState.reminderEnabled = true;
    reminderState.reminderTime = QTime(21, 0);
    const QDateTime beforeReminder(QDate(2026, 6, 15), QTime(20, 59, 30));
    const QDateTime afterReminder(QDate(2026, 6, 15), QTime(21, 0, 30));
    passed &= require(
        ReminderService::nextTrigger(reminderState, beforeReminder)
            == QDateTime(QDate(2026, 6, 15), QTime(21, 0)),
        "same-day reminder trigger calculation failed");
    passed &= require(
        ReminderService::nextTrigger(reminderState, afterReminder)
            == QDateTime(QDate(2026, 6, 16), QTime(21, 0)),
        "next-day reminder trigger calculation failed");

    // 页面渲染使用默认产品状态，避免测试数据污染视觉验收截图。
    store.reset();
    store.clearPrivacyPin();
    SettingsState renderState;
    renderState.dataDirectory = settingsDirectory.filePath(QStringLiteral("render-data"));
    const int requestedTheme = qEnvironmentVariableIntValue("SETTINGPAGE_THEME_INDEX");
    if (requestedTheme >= 0 && requestedTheme <= 3) {
        renderState.appearanceIndex = requestedTheme;
    }
    if (qEnvironmentVariableIsSet("SETTINGPAGE_REMINDER_DISABLED")) {
        renderState.reminderEnabled = false;
        renderState.notificationSound = true;
    }
    store.save(renderState);

    // 使用当前分钟模拟真实到点，必须同时触发业务提醒和实际音频播放入口。
    {
        SettingsState triggerState = renderState;
        triggerState.reminderEnabled = true;
        triggerState.notificationSound = true;
        triggerState.reminderTime = QTime::currentTime();
        triggerState.reminderSoundIndex = 0;
        store.save(triggerState);

        ReminderService triggerService;
        QSignalSpy reminderSpy(&triggerService, &ReminderService::reminderTriggered);
        QSignalSpy playbackSpy(&triggerService, &ReminderService::soundPlaybackStarted);
        QSignalSpy playbackStateSpy(
            &triggerService,
            &ReminderService::reminderPlaybackStateChanged);
        QElapsedTimer waitTimer;
        waitTimer.start();
        while ((reminderSpy.isEmpty() || playbackSpy.isEmpty())
               && waitTimer.elapsed() < 2500) {
            application.processEvents(QEventLoop::AllEvents, 50);
            QTest::qWait(20);
        }
        passed &= require(
            !reminderSpy.isEmpty(),
            "scheduled reminder did not trigger in the configured minute");
        passed &= require(
            !playbackSpy.isEmpty(),
            "scheduled reminder did not start audio playback");
        passed &= require(
            triggerService.isReminderPlaying(),
            "scheduled reminder was not exposed as active playback");

        // 正式提醒必须能被界面停止，不能只支持试听声音的关闭操作。
        triggerService.stopCurrentSound();
        application.processEvents();
        passed &= require(
            !triggerService.isReminderPlaying(),
            "scheduled reminder kept playing after stopCurrentSound");
        passed &= require(
            !playbackStateSpy.isEmpty()
                && !playbackStateSpy.last().at(0).toBool(),
            "scheduled reminder did not publish its stopped state");

        QTest::qWait(1200);
        application.processEvents();
        passed &= require(
            reminderSpy.count() == 1 && playbackSpy.count() == 1,
            "scheduled reminder repeated within the same minute");
    }

    // 自定义音频无法解码时必须回退到内置 WAV，确保到点提醒不会静默失败。
    {
        const QString brokenCustomSound =
            settingsDirectory.filePath(QStringLiteral("broken-reminder.m4a"));
        QFile brokenFile(brokenCustomSound);
        passed &= require(
            brokenFile.open(QIODevice::WriteOnly)
                && brokenFile.write("not-a-valid-audio-file") > 0,
            "broken custom sound fixture could not be created");
        brokenFile.close();

        SettingsState fallbackState = renderState;
        fallbackState.reminderEnabled = true;
        fallbackState.notificationSound = true;
        fallbackState.reminderTime = QTime::currentTime();
        fallbackState.reminderSoundIndex = 3;
        fallbackState.reminderSoundPath = brokenCustomSound;
        store.save(fallbackState);

        ReminderService fallbackService;
        QSignalSpy fallbackPlayback(
            &fallbackService,
            &ReminderService::soundPlaybackStarted);
        QElapsedTimer fallbackTimer;
        fallbackTimer.start();
        while (fallbackPlayback.isEmpty() && fallbackTimer.elapsed() < 3500) {
            application.processEvents(QEventLoop::AllEvents, 50);
            QTest::qWait(20);
        }
        const QString fallbackPath = fallbackPlayback.isEmpty()
            ? QString()
            : fallbackPlayback.first().at(0).toString();
        passed &= require(
            fallbackPath.endsWith(QStringLiteral("built-in-0.wav")),
            "invalid custom sound did not fall back to a playable built-in sound");
    }
    store.save(renderState);

    // 内置声音必须生成真实 WAV 文件，避免提醒再次退化为不可靠的系统蜂鸣。
    ReminderService reminderService;
    QString reminderSoundError;
    const QString defaultSoundPath = reminderService.effectiveSoundPath(
        &reminderSoundError);
    passed &= require(
        !defaultSoundPath.isEmpty()
            && QFileInfo(defaultSoundPath).exists()
            && QFileInfo(defaultSoundPath).size() > 44,
        qPrintable(reminderSoundError.isEmpty()
            ? QStringLiteral("default reminder sound was not generated")
            : reminderSoundError));
    passed &= require(
        reminderService.playPreview(&reminderSoundError),
        qPrintable(reminderSoundError.isEmpty()
            ? QStringLiteral("reminder preview did not start")
            : reminderSoundError));

    // 创建真实页面并验证常规窗口尺寸下的结构与交互控件。
    SettingPage page;
    page.resize(992, 696);
    page.show();
    application.processEvents();

    passed &= verifyButton(page, QStringLiteral("EditProfileButton"), QStringLiteral("secondary"));
    passed &= verifyButton(page, QStringLiteral("ImportDataButton"), QStringLiteral("ghost"));
    passed &= verifyButton(page, QStringLiteral("ExportDataButton"), QStringLiteral("primary"));
    passed &= verifyButton(page, QStringLiteral("PrivacyLockButton"), QStringLiteral("secondary"));
    passed &= verifyButton(page, QStringLiteral("ResetSettingsButton"), QStringLiteral("danger"));
    passed &= verifyButton(page, QStringLiteral("SyncNowButton"), QStringLiteral("primary"));
    passed &= verifyButton(page, QStringLiteral("QuickBackupButton"), QStringLiteral("secondary"));
    passed &= verifyButton(page, QStringLiteral("AccountPlanButton"), QStringLiteral("secondary"));
    passed &= verifyButton(
        page,
        QStringLiteral("ChooseReminderSoundButton"),
        QStringLiteral("secondary"));
    passed &= verifyButton(
        page,
        QStringLiteral("PreviewReminderSoundButton"),
        QStringLiteral("ghost"));
    passed &= verifyButton(
        page,
        QStringLiteral("OpenDataDirectoryButton"),
        QStringLiteral("ghost"));
    passed &= verifyButton(
        page,
        QStringLiteral("ChooseDataDirectoryButton"),
        QStringLiteral("secondary"));

    auto *reminder = page.findChild<QCheckBox *>(QStringLiteral("ReminderToggle"));
    auto *notificationSound = page.findChild<QCheckBox *>(
        QStringLiteral("NotificationSoundToggle"));
    auto *soundCombo = page.findChild<SettingComboBox *>(
        QStringLiteral("ReminderSoundCombo"));
    auto *aiSuggestion = page.findChild<QCheckBox *>(QStringLiteral("AiSuggestionToggle"));
    auto *timeButton = page.findChild<SettingTimeButton *>(QStringLiteral("ReminderTimeButton"));
    auto *appearance = page.findChild<SettingComboBox *>(QStringLiteral("AppearanceCombo"));
    auto *startPage = page.findChild<SettingComboBox *>(QStringLiteral("StartPageCombo"));
    auto *aiScope = page.findChild<SettingComboBox *>(QStringLiteral("AiScopeCombo"));
    auto *retention = page.findChild<SettingComboBox *>(QStringLiteral("RetentionCombo"));
    auto *profileAvatar = page.findChild<QLabel *>(QStringLiteral("SettingAvatar"));
    auto *soundName = page.findChild<QLabel *>(QStringLiteral("ReminderSoundName"));
    auto *dataDirectory = page.findChild<QLabel *>(QStringLiteral("DataDirectoryLabel"));
    passed &= require(
        reminder != nullptr && notificationSound != nullptr
            && soundCombo != nullptr && timeButton != nullptr,
        "reminder controls are missing");
    passed &= require(
        appearance != nullptr && startPage != nullptr && aiScope != nullptr && retention != nullptr,
        "choice controls are missing");
    passed &= require(
        soundName != nullptr && dataDirectory != nullptr,
        "sound or data directory status is missing");
    passed &= require(
        dataDirectory != nullptr
            && dataDirectory->toolTip()
                == QDir::toNativeSeparators(SettingsPaths::dataDirectory(renderState)),
        "configured data directory is not displayed");

    if (aiSuggestion != nullptr && aiScope != nullptr) {
        aiSuggestion->setChecked(true);
        aiScope->setCurrentIndex(2);
        application.processEvents();
        passed &= require(!aiSuggestion->isChecked(), "AI suggestion stayed on with AI access disabled");
        passed &= require(!aiSuggestion->isEnabled(), "AI suggestion must disable with AI access disabled");
        passed &= require(
            !store.load().aiSuggestionEnabled && store.load().aiScopeIndex == 2,
            "AI access dependency was not persisted");
        aiScope->setCurrentIndex(0);
    }

    // 可选输出默认产品状态下的完整内容截图。
    const QString outputPath = qEnvironmentVariable("SETTINGPAGE_SCREENSHOT");
    if (!outputPath.isEmpty()) {
        QWidget *content = page.findChild<QWidget *>(QStringLiteral("SettingContent"));
        passed &= require(content != nullptr, "setting content is missing");
        if (content != nullptr) {
            QDir().mkpath(QFileInfo(outputPath).absolutePath());
            passed &= require(content->grab().save(outputPath), "full setting screenshot failed");
        }
    }

    // 可选输出试听悬浮条打开时的整页截图，验证覆盖层位置和控制按钮。
    const QString previewScreenshot = qEnvironmentVariable(
        "SETTINGPAGE_PREVIEW_SCREENSHOT");
    if (!previewScreenshot.isEmpty()) {
        auto *previewButton = page.findChild<QPushButton *>(
            QStringLiteral("PreviewReminderSoundButton"));
        passed &= require(previewButton != nullptr, "preview button is missing");
        if (previewButton != nullptr) {
            QTest::mouseClick(previewButton, Qt::LeftButton);
            QTest::qWait(80);
            QDir().mkpath(QFileInfo(previewScreenshot).absolutePath());
            passed &= require(
                page.grab().save(previewScreenshot),
                "preview popup screenshot failed");
            auto *stopButton = page.findChild<QPushButton *>(
                QStringLiteral("StopSoundPreviewButton"));
            if (stopButton != nullptr) {
                stopButton->click();
            }
        }
    }

    // 关闭每日提醒后仍允许预先配置时间和声音，重新开启时无需重复设置。
    if (reminder != nullptr && timeButton != nullptr) {
        // 点击轨道左侧验证完整开关区域都可响应，而非只能点击白色圆点。
        reminder->setChecked(true);
        QTest::mouseClick(reminder, Qt::LeftButton, Qt::NoModifier, QPoint(5, 13));
        application.processEvents();
        passed &= require(!reminder->isChecked(), "toggle track click did not change state");
        passed &= require(
            notificationSound->isChecked(),
            "notification sound preference was lost after reminder was disabled");
        passed &= require(
            store.load().notificationSound,
            "notification sound preference was not preserved");
        passed &= require(
            notificationSound->isEnabled(),
            "notification sound switch cannot be edited while reminder is off");
        QTest::mouseClick(
            notificationSound,
            Qt::LeftButton,
            Qt::NoModifier,
            QPoint(5, notificationSound->height() / 2));
        application.processEvents();
        passed &= require(
            !notificationSound->isChecked() && !store.load().notificationSound,
            "notification sound switch did not move to the off state");
        passed &= require(timeButton->isEnabled(), "reminder time must remain editable");
        passed &= require(!store.load().reminderEnabled, "reminder toggle was not persisted");

        // 真实打开时间弹窗、修改数值并保存，验证按钮文字和设置存储同步更新。
        QTimer::singleShot(0, [&application]() {
            auto *dialog = qobject_cast<SettingTimeDialog *>(application.activeModalWidget());
            if (dialog == nullptr) {
                return;
            }
            auto *hour = dialog->findChild<SettingSpinBox *>(
                QStringLiteral("ReminderHourSpin"));
            auto *minute = dialog->findChild<SettingSpinBox *>(
                QStringLiteral("ReminderMinuteSpin"));
            auto *save = dialog->findChild<QPushButton *>(QStringLiteral("TimeSaveButton"));
            if (hour != nullptr && minute != nullptr && save != nullptr) {
                hour->setValue(8);
                minute->setValue(35);
                save->click();
            }
        });
        QTest::mouseClick(timeButton, Qt::LeftButton);
        application.processEvents();
        passed &= require(timeButton->time() == QTime(8, 35), "time dialog did not update time");
        passed &= require(
            store.load().reminderTime == QTime(8, 35),
            "updated reminder time was not persisted");
    }

    if (soundCombo != nullptr) {
        soundCombo->setCurrentIndex(1);
        application.processEvents();
        passed &= require(
            store.load().reminderSoundIndex == 1,
            "built-in reminder sound selection was not persisted");
        ReminderService soundService;
        QString soundError;
        const QString secondSound = soundService.effectiveSoundPath(&soundError);
        passed &= require(
            secondSound.contains(QStringLiteral("built-in-1.wav"))
                && QFileInfo(secondSound).size() > 44,
            qPrintable(soundError.isEmpty()
                ? QStringLiteral("selected built-in sound was not generated")
                : soundError));
        QFile firstSoundFile(defaultSoundPath);
        QFile secondSoundFile(secondSound);
        passed &= require(
            firstSoundFile.open(QIODevice::ReadOnly)
                && secondSoundFile.open(QIODevice::ReadOnly)
                && firstSoundFile.readAll() != secondSoundFile.readAll(),
            "built-in reminder sounds contain identical audio");
        passed &= require(
            soundService.playPreview(&soundError) && soundService.isPreviewing(),
            "reminder preview did not enter playing state");
        soundService.stopPreview();
        application.processEvents();
        passed &= require(
            !soundService.isPreviewing(),
            "reminder preview did not stop");

        auto *previewButton = page.findChild<QPushButton *>(
            QStringLiteral("PreviewReminderSoundButton"));
        passed &= require(previewButton != nullptr, "preview button is missing");
        if (previewButton != nullptr) {
            QTest::mouseClick(previewButton, Qt::LeftButton);
            application.processEvents();
            auto *previewPopup = page.findChild<QFrame *>(
                QStringLiteral("SoundPreviewPopup"));
            auto *stopButton = page.findChild<QPushButton *>(
                QStringLiteral("StopSoundPreviewButton"));
            passed &= require(
                previewPopup != nullptr && previewPopup->isVisible()
                    && stopButton != nullptr,
                "sound preview popup did not open");
            if (stopButton != nullptr) {
                QTest::mouseClick(stopButton, Qt::LeftButton);
                application.processEvents();
                passed &= require(
                    stopButton->text() == QStringLiteral("关闭"),
                    "sound preview popup did not enter the stopped state");
            }
        }
    }

    // 页面滚动时，光标经过下拉框也不能误改当前选择。
    if (appearance != nullptr) {
        const QString forestStyle = page.styleSheet();
        const QImage avatarBeforeTheme = profileAvatar != nullptr
            ? profileAvatar->pixmap().toImage()
            : QImage();
        const int alternateTheme = appearance->currentIndex() == 1 ? 2 : 1;
        appearance->setCurrentIndex(alternateTheme);
        application.processEvents();
        passed &= require(
            page.styleSheet() != forestStyle,
            "appearance preset did not change page theme");
        passed &= require(
            store.load().appearanceIndex == alternateTheme,
            "appearance preset was not persisted");
        if (notificationSound != nullptr) {
            notificationSound->blockSignals(true);
            notificationSound->setChecked(false);
            notificationSound->blockSignals(false);
            const QImage toggleImage = notificationSound->grab().toImage();
            const QColor actualTrack = toggleImage.pixelColor(
                toggleImage.width() - 8,
                toggleImage.height() / 2);
            const QColor accent = notificationSound->palette().color(QPalette::Highlight);
            const QColor surface = notificationSound->palette().color(QPalette::Base);
            const QColor expectedTrack = QColor::fromRgbF(
                accent.redF() * 0.18 + surface.redF() * 0.82,
                accent.greenF() * 0.18 + surface.greenF() * 0.82,
                accent.blueF() * 0.18 + surface.blueF() * 0.82);
            passed &= require(
                qAbs(actualTrack.red() - expectedTrack.red()) <= 3
                    && qAbs(actualTrack.green() - expectedTrack.green()) <= 3
                    && qAbs(actualTrack.blue() - expectedTrack.blue()) <= 3,
                "unchecked toggle track did not follow the active theme");
        }
        if (profileAvatar != nullptr && !avatarBeforeTheme.isNull()) {
            const QImage avatarAfterTheme = profileAvatar->pixmap().toImage();
            passed &= require(
                avatarAfterTheme.pixelColor(8, avatarAfterTheme.height() / 2)
                    != avatarBeforeTheme.pixelColor(8, avatarBeforeTheme.height() / 2),
                "default avatar background did not refresh with the active theme");
        }
        appearance->setCurrentIndex(0);
        QWheelEvent wheel(
            QPointF(appearance->rect().center()),
            QPointF(appearance->mapToGlobal(appearance->rect().center())),
            QPoint(),
            QPoint(0, -120),
            Qt::NoButton,
            Qt::NoModifier,
            Qt::ScrollUpdate,
            false);
        QApplication::sendEvent(appearance, &wheel);
        passed &= require(appearance->currentIndex() == 0, "combo box changed by mouse wheel");
    }

    // 为所有设置弹窗生成独立预览，确保它们使用同一产品视觉体系。
    // 截图模式可指定弹窗主题，用于验证颜色选择器完整继承当前外观方案。
    if (qEnvironmentVariableIsSet("SETTING_DIALOG_THEME_INDEX")) {
        SettingsState dialogThemeState = store.load();
        dialogThemeState.appearanceIndex =
            qBound(0, qEnvironmentVariableIntValue("SETTING_DIALOG_THEME_INDEX"), 3);
        store.save(dialogThemeState);
        UiTheme::apply(application, dialogThemeState);
    }
    const QString dialogDirectory = qEnvironmentVariable("SETTING_DIALOG_SCREENSHOT_DIR");
    SettingProfileDialog profileDialog(
        QStringLiteral("小序"),
        QStringLiteral("认真生活，也允许自己慢慢成长"),
        QStringLiteral("设计师"),
        QStringLiteral("杭州"),
        avatarPath);
    passed &= require(
        profileDialog.findChild<QLineEdit *>(QStringLiteral("GrowthStageEdit")) == nullptr,
        "growth stage field should be removed");
    passed &= require(
        profileDialog.findChild<QLineEdit *>(QStringLiteral("ProfileBioEdit")) != nullptr,
        "profile bio field is missing");
    passed &= require(
        profileDialog.findChild<QPushButton *>(QStringLiteral("RemoveAvatarButton")) == nullptr,
        "redundant nickname avatar button still exists");
    auto *avatarPanel = profileDialog.findChild<QFrame *>(
        QStringLiteral("ProfileAvatarPanel"));
    auto *chooseAvatarButton = profileDialog.findChild<QPushButton *>(
        QStringLiteral("ChooseAvatarButton"));
    passed &= require(
        avatarPanel != nullptr && chooseAvatarButton != nullptr,
        "profile avatar panel or upload action is missing");
    if (avatarPanel != nullptr && chooseAvatarButton != nullptr) {
        const QPoint buttonCenter = chooseAvatarButton->mapTo(
            avatarPanel,
            chooseAvatarButton->rect().center());
        passed &= require(
            qAbs(buttonCenter.y() - avatarPanel->rect().center().y()) <= 2,
            "avatar upload action is not vertically centered");
    }
    const auto profileLabels = profileDialog.findChildren<QLabel *>();
    bool hasRedundantAvatarHint = false;
    for (const QLabel *label : profileLabels) {
        hasRedundantAvatarHint |= label->text().contains(QStringLiteral("未上传头像"));
    }
    passed &= require(
        !hasRedundantAvatarHint,
        "redundant default-avatar explanation still exists");
    auto *avatarPreview = profileDialog.findChild<QLabel *>(
        QStringLiteral("ProfileAvatarPreview"));
    passed &= require(
        avatarPreview != nullptr && !avatarPreview->pixmap().isNull(),
        "uploaded avatar preview is missing");
    passed &= saveDialogPreview(
        profileDialog, dialogDirectory, QStringLiteral("profile-dialog.png"));
    SettingAppearanceDialog appearanceDialog(
        3,
        QStringLiteral("#4A7C63"),
        QStringLiteral("#24352B"),
        1);
    passed &= saveDialogPreview(
        appearanceDialog, dialogDirectory, QStringLiteral("appearance-dialog.png"));
    SettingColorDialog colorDialog(
        QColor(QStringLiteral("#7C2D63")),
        QStringLiteral("选择主色"));
    auto *hexEdit = colorDialog.findChild<QLineEdit *>(QStringLiteral("ColorHexEdit"));
    auto *colorConfirm = colorDialog.findChild<QPushButton *>(
        QStringLiteral("ColorConfirmButton"));
    const auto presetButtons = colorDialog.findChildren<QPushButton *>(
        QStringLiteral("ColorPresetButton"));
    passed &= require(
        hexEdit != nullptr && colorConfirm != nullptr && presetButtons.size() == 8,
        "custom color picker controls are incomplete");
    if (hexEdit != nullptr) {
        hexEdit->setText(QStringLiteral("#336699"));
        QMetaObject::invokeMethod(hexEdit, "editingFinished", Qt::DirectConnection);
        passed &= require(
            colorDialog.selectedColor() == QColor(QStringLiteral("#336699")),
            "HEX input did not update the selected color");
        // 功能断言完成后恢复主色，确保视觉验收图表达真实的主色选择场景。
        hexEdit->setText(QStringLiteral("#7C2D63"));
        QMetaObject::invokeMethod(hexEdit, "editingFinished", Qt::DirectConnection);
    }
    passed &= saveDialogPreview(
        colorDialog, dialogDirectory, QStringLiteral("color-dialog.png"));
    SettingTimeDialog timeDialog(QTime(21, 0));
    auto *minuteSpin = timeDialog.findChild<SettingSpinBox *>(
        QStringLiteral("ReminderMinuteSpin"));
    passed &= require(minuteSpin != nullptr, "minute spin box is missing");
    if (minuteSpin != nullptr) {
        const int beforeWheel = minuteSpin->value();
        QWheelEvent wheel(
            QPointF(minuteSpin->rect().center()),
            QPointF(minuteSpin->mapToGlobal(minuteSpin->rect().center())),
            QPoint(),
            QPoint(0, 120),
            Qt::NoButton,
            Qt::NoModifier,
            Qt::ScrollUpdate,
            false);
        QApplication::sendEvent(minuteSpin, &wheel);
        passed &= require(
            minuteSpin->value() == beforeWheel,
            "spin box changed by mouse wheel");
    }
    passed &= saveDialogPreview(
        timeDialog, dialogDirectory, QStringLiteral("time-dialog.png"));
    SettingPinDialog pinDialog(true);
    passed &= saveDialogPreview(
        pinDialog, dialogDirectory, QStringLiteral("pin-dialog.png"));
    SettingConfirmDialog confirmDialog(
        QStringLiteral("恢复默认设置"),
        QStringLiteral("将重置提醒、外观、同步和隐私偏好，但不会删除成长记录。"),
        QStringLiteral("恢复默认"),
        true);
    passed &= saveDialogPreview(
        confirmDialog, dialogDirectory, QStringLiteral("confirm-dialog.png"));
    SettingVersionDialog versionDialog;
    passed &= saveDialogPreview(
        versionDialog, dialogDirectory, QStringLiteral("version-dialog.png"));

    return passed ? 0 : 1;
}
