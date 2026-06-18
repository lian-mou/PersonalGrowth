#ifndef AUTH_STARTUPPOLICY_H
#define AUTH_STARTUPPOLICY_H

enum class StartupDestination
{
    Authentication,
    MainWindow
};

StartupDestination chooseStartupDestination(
    bool hasRememberedIdentity,
    bool mainWindowScreenshotRequested);

#endif // AUTH_STARTUPPOLICY_H
