#include <windows.h>

#include "Manager.h"

int WINAPI wWinMain(
    HINSTANCE instance,
    HINSTANCE,
    PWSTR,
    int showCommand)
{
    Manager manager(instance);
    return manager.Run(showCommand);
}
