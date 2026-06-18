#include "startuppolicy.h"

StartupDestination chooseStartupDestination(
    bool,
    bool mainWindowScreenshotRequested)
{
    return mainWindowScreenshotRequested
        ? StartupDestination::MainWindow
        : StartupDestination::Authentication;
}
