#include "auth/authstore.h"
#include "auth/startuppolicy.h"
#include "auth/authwindow.h"
#include "mainwindow.h"
#include "settings/settingsstore.h"
#include "ui/theme.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QTimer>

// 程序入口负责应用主题、认证入口与主窗口之间的生命周期切换。
int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    const QString testSettingsDirectory = qEnvironmentVariable(
        "PERSONALGROWTH_TEST_SETTINGS_DIR");
    if (!testSettingsDirectory.isEmpty()) {
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(
            QSettings::IniFormat,
            QSettings::UserScope,
            testSettingsDirectory);
        SettingsState state;
        state.appearanceIndex = qBound(
            0,
            qEnvironmentVariableIntValue("PERSONALGROWTH_TEST_THEME"),
            3);
        state.startPageIndex = qBound(
            0,
            qEnvironmentVariableIntValue("PERSONALGROWTH_TEST_START_PAGE"),
            3);
        SettingsStore().save(state);
        const QString rememberedUsername = qEnvironmentVariable(
            "PERSONALGROWTH_TEST_REMEMBERED_USERNAME");
        if (!rememberedUsername.isEmpty()) {
            QSettings settings(
                QStringLiteral("Sequence"),
                QStringLiteral("PersonalGrowthSystem"));
            settings.setValue(QStringLiteral("auth/session/remember"), true);
            settings.setValue(
                QStringLiteral("auth/session/username"),
                rememberedUsername);
            settings.sync();
        }
    }
    // 调用 apply 完成本步骤对应的数据处理或界面更新。
    UiTheme::apply(a);
    const QString screenshotPath = qEnvironmentVariable(
        "PERSONALGROWTH_WINDOW_SCREENSHOT");
    const QString authScreenshotPath = qEnvironmentVariable(
        "PERSONALGROWTH_AUTH_SCREENSHOT");
    const QString startupScreenshotPath = qEnvironmentVariable(
        "PERSONALGROWTH_STARTUP_SCREENSHOT");
    AuthStore authStore;
    AuthWindow authWindow;
    MainWindow w;
    const auto showApplication = [&authWindow, &w](const AuthUser &) {
        authWindow.hide();
        w.show();
        w.raise();
        w.activateWindow();
    };
    QObject::connect(&authWindow, &AuthWindow::authenticated, &w, showApplication);
    QObject::connect(&w, &MainWindow::logoutRequested, &authWindow, [&]() {
        authStore.clearSession();
        w.hide();
        authWindow.prepareForLogin();
        authWindow.show();
        authWindow.raise();
        authWindow.activateWindow();
    });
    const StartupDestination destination = chooseStartupDestination(
        authStore.hasRememberedSession(),
        !screenshotPath.isEmpty());
    if (destination == StartupDestination::MainWindow) {
        showApplication(authStore.rememberedUser());
    } else {
        authWindow.show();
    }
    if (!startupScreenshotPath.isEmpty()) {
        QWidget *startupWindow = destination == StartupDestination::MainWindow
            ? static_cast<QWidget *>(&w)
            : static_cast<QWidget *>(&authWindow);
        QTimer::singleShot(
            250,
            startupWindow,
            [&a, startupWindow, startupScreenshotPath]() {
                QDir().mkpath(QFileInfo(startupScreenshotPath).absolutePath());
                startupWindow->grab().save(startupScreenshotPath);
                a.quit();
            });
    }
    if (!authScreenshotPath.isEmpty()) {
        w.hide();
        authWindow.show();
        QTimer::singleShot(250, &authWindow, [&a, &authWindow, authScreenshotPath]() {
            QDir().mkpath(QFileInfo(authScreenshotPath).absolutePath());
            authWindow.grab().save(authScreenshotPath);
            a.quit();
        });
    }
    if (!screenshotPath.isEmpty()) {
        QTimer::singleShot(250, &w, [&a, &w, screenshotPath]() {
            QDir().mkpath(QFileInfo(screenshotPath).absolutePath());
            w.grab().save(screenshotPath);
            a.quit();
        });
    }
    // 将当前计算或创建结果返回给调用方。
    return QCoreApplication::exec();
}
