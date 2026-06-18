#include "auth/startuppolicy.h"

#include <iostream>

namespace {

bool require(bool condition, const char *message)
{
    if (!condition) {
        std::cerr << message << '\n';
    }
    return condition;
}

}

int main()
{
    bool passed = true;
    passed &= require(
        chooseStartupDestination(false, false) == StartupDestination::Authentication,
        "fresh startup did not require authentication");
    passed &= require(
        chooseStartupDestination(true, false) == StartupDestination::Authentication,
        "remembered identity bypassed authentication");
    passed &= require(
        chooseStartupDestination(false, true) == StartupDestination::MainWindow,
        "main-window screenshot mode no longer reaches the main window");
    return passed ? 0 : 1;
}
