#pragma once

#ifndef _WIN32_IE
#define _WIN32_IE 0x0600
#endif

#include <windows.h>

// Дані одного рядка таблиці. Модуль таблиці не залежить від Shape або MyEditor.
struct ObjectTableRow
{
    wchar_t number[16] = {};
    wchar_t type[64] = {};
    wchar_t coordinates[96] = {};
};

enum ObjectTableEvent
{
    TABLE_ROW_SELECTED,
    TABLE_DELETE_REQUESTED
};

using ObjectTableCallback = void (*)(
    void* context,
    ObjectTableEvent event,
    int rowIndex
);

// Немодальне діалогове вікно зі списком геометричних об'єктів.
class ObjectTable
{
private:
    HWND dialog = nullptr;
    HWND listView = nullptr;
    HWND deleteButton = nullptr;
    HWND closeButton = nullptr;
    HWND owner = nullptr;
    HINSTANCE instance = nullptr;

    ObjectTableCallback callback = nullptr;
    void* callbackContext = nullptr;

    static INT_PTR CALLBACK DialogProc(
        HWND window,
        UINT message,
        WPARAM wParam,
        LPARAM lParam
    );

    void OnInitDialog();
    void Layout();
    void Notify(ObjectTableEvent event, int rowIndex);

public:
    ObjectTable() = default;
    ~ObjectTable();

    ObjectTable(const ObjectTable&) = delete;
    ObjectTable& operator=(const ObjectTable&) = delete;

    bool Create(
        HINSTANCE hInstance,
        HWND parent,
        ObjectTableCallback eventCallback,
        void* context
    );

    void Show();
    void Hide();
    void Toggle();
    void Destroy();
    bool IsVisible() const;

    void Refresh(const ObjectTableRow* rows, int count);
    bool PreTranslateMessage(MSG* message) const;
};
