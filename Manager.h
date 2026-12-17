#pragma once

#include <windows.h>
#include <string>

#include "IPC.h"

class Manager
{
public:
    explicit Manager(HINSTANCE instance);
    int Run(int showCommand);

private:
    HINSTANCE instance = nullptr;
    HWND window = nullptr;
    HWND statusLabel = nullptr;
    HWND object2Window = nullptr;
    HWND object3Window = nullptr;
    std::uint32_t runCounter = 0;

    bool RegisterWindowClass();
    void CreateApplicationMenu();
    void OpenParametersDialog();
    void RunWork(const WorkParams& input);
    HWND EnsureComponent(const wchar_t* windowClass, const wchar_t* exeName);
    std::wstring GetExecutableDirectory() const;
    void PositionWindows();
    void SetStatus(const std::wstring& message);
    void CloseComponents();

    LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK WindowProc(
        HWND window, UINT message, WPARAM wParam, LPARAM lParam);
};
