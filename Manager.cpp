#include "Manager.h"
#include "resource.h"

#include <cwchar>
#include <cwctype>
#include <cerrno>
#include <climits>
#include <string>

namespace
{
    constexpr wchar_t MANAGER_TITLE[] = L"Lab6 — менеджер програм";
    constexpr int MANAGER_WIDTH = 450;
    constexpr int MANAGER_HEIGHT = 170;

    struct ParameterDialogData
    {
        WorkParams params;
    };

    bool ReadInteger(HWND dialog, int controlId, int& value)
    {
        wchar_t text[64] = {};
        GetDlgItemTextW(dialog, controlId, text, 64);

        wchar_t* end = nullptr;
        errno = 0;
        const long parsed = std::wcstol(text, &end, 10);

        if (end == text || errno == ERANGE)
            return false;

        while (*end && std::iswspace(*end))
            ++end;

        if (*end != L'\0' || parsed < INT_MIN || parsed > INT_MAX)
            return false;

        value = static_cast<int>(parsed);
        return true;
    }

    INT_PTR CALLBACK ParametersDialogProc(
        HWND dialog,
        UINT message,
        WPARAM wParam,
        LPARAM lParam)
    {
        auto* data = reinterpret_cast<ParameterDialogData*>(
            GetWindowLongPtrW(dialog, DWLP_USER)
        );

        if (message == WM_INITDIALOG)
        {
            data = reinterpret_cast<ParameterDialogData*>(lParam);
            SetWindowLongPtrW(
                dialog,
                DWLP_USER,
                reinterpret_cast<LONG_PTR>(data)
            );

            SetDlgItemTextW(dialog, IDC_NPOINT, L"15");
            SetDlgItemTextW(dialog, IDC_XMIN, L"-10");
            SetDlgItemTextW(dialog, IDC_XMAX, L"10");
            SetDlgItemTextW(dialog, IDC_YMIN, L"-10");
            SetDlgItemTextW(dialog, IDC_YMAX, L"10");
            return TRUE;
        }

        if (!data)
            return FALSE;

        if (message == WM_COMMAND)
        {
            if (LOWORD(wParam) == IDOK)
            {
                WorkParams values;

                if (!ReadInteger(dialog, IDC_NPOINT, values.nPoint) ||
                    !ReadInteger(dialog, IDC_XMIN, values.xMin) ||
                    !ReadInteger(dialog, IDC_XMAX, values.xMax) ||
                    !ReadInteger(dialog, IDC_YMIN, values.yMin) ||
                    !ReadInteger(dialog, IDC_YMAX, values.yMax))
                {
                    MessageBoxW(
                        dialog,
                        L"Введіть цілі числові значення в усі поля.",
                        L"Некоректні параметри",
                        MB_OK | MB_ICONWARNING
                    );
                    return TRUE;
                }

                if (values.nPoint < 2 || values.nPoint > static_cast<int>(MAX_POINT_COUNT))
                {
                    MessageBoxW(
                        dialog,
                        L"Кількість точок повинна бути від 2 до 1000.",
                        L"Некоректна кількість точок",
                        MB_OK | MB_ICONWARNING
                    );
                    return TRUE;
                }

                if (values.xMin >= values.xMax || values.yMin >= values.yMax)
                {
                    MessageBoxW(
                        dialog,
                        L"Мінімальне значення повинно бути меншим за максимальне.",
                        L"Некоректні діапазони",
                        MB_OK | MB_ICONWARNING
                    );
                    return TRUE;
                }

                data->params = values;
                EndDialog(dialog, IDOK);
                return TRUE;
            }

            if (LOWORD(wParam) == IDCANCEL)
            {
                EndDialog(dialog, IDCANCEL);
                return TRUE;
            }
        }

        return FALSE;
    }
}

Manager::Manager(HINSTANCE applicationInstance)
    : instance(applicationInstance)
{
}

bool Manager::RegisterWindowClass()
{
    WNDCLASSEXW windowClass = {};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    windowClass.lpszClassName = LAB6_WINDOW_CLASS;

    return RegisterClassExW(&windowClass) != 0 ||
        GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}

int Manager::Run(int showCommand)
{
    if (!RegisterWindowClass())
        return 1;

    window = CreateWindowExW(
        0,
        LAB6_WINDOW_CLASS,
        MANAGER_TITLE,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        MANAGER_WIDTH,
        MANAGER_HEIGHT,
        nullptr,
        nullptr,
        instance,
        this
    );

    if (!window)
        return 1;

    ShowWindow(window, showCommand);
    UpdateWindow(window);

    MSG message = {};
    while (GetMessageW(&message, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    return static_cast<int>(message.wParam);
}

void Manager::CreateApplicationMenu()
{
    HMENU menu = CreateMenu();
    HMENU taskMenu = CreatePopupMenu();

    if (!menu || !taskMenu)
    {
        if (menu) DestroyMenu(menu);
        if (taskMenu) DestroyMenu(taskMenu);
        return;
    }

    AppendMenuW(taskMenu, MF_STRING, ID_MENU_RUN, L"Нова побудова...");
    AppendMenuW(taskMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(taskMenu, MF_STRING, ID_MENU_EXIT, L"Вихід");
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(taskMenu), L"Робота");

    SetMenu(window, menu);
}

void Manager::OpenParametersDialog()
{
    ParameterDialogData data;

    const INT_PTR result = DialogBoxParamW(
        instance,
        MAKEINTRESOURCEW(IDD_PARAMS),
        window,
        ParametersDialogProc,
        reinterpret_cast<LPARAM>(&data)
    );

    if (result == IDOK)
        RunWork(data.params);
}

std::wstring Manager::GetExecutableDirectory() const
{
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, path, MAX_PATH);

    std::wstring fullPath(path);
    const std::size_t separator = fullPath.find_last_of(L"\\/");

    if (separator == std::wstring::npos)
        return L".";

    return fullPath.substr(0, separator + 1);
}

HWND Manager::EnsureComponent(const wchar_t* windowClass, const wchar_t* exeName)
{
    HWND component = FindWindowW(windowClass, nullptr);
    if (component)
    {
        ShowWindow(component, SW_RESTORE);
        return component;
    }

    const std::wstring executablePath = GetExecutableDirectory() + exeName;

    STARTUPINFOW startupInfo = {};
    startupInfo.cb = sizeof(startupInfo);
    PROCESS_INFORMATION processInfo = {};

    if (!CreateProcessW(
        executablePath.c_str(),
        nullptr,
        nullptr,
        nullptr,
        FALSE,
        0,
        nullptr,
        GetExecutableDirectory().c_str(),
        &startupInfo,
        &processInfo))
    {
        std::wstring error = L"Не вдалося запустити файл:\n" + executablePath;
        MessageBoxW(window, error.c_str(), L"Помилка запуску", MB_OK | MB_ICONERROR);
        return nullptr;
    }

    CloseHandle(processInfo.hThread);
    CloseHandle(processInfo.hProcess);

    // Чекаємо, доки дочірня програма створить головне вікно.
    for (int attempt = 0; attempt < 100; ++attempt)
    {
        component = FindWindowW(windowClass, nullptr);
        if (component)
            return component;

        Sleep(50);
    }

    MessageBoxW(
        window,
        L"Програму запущено, але її головне вікно не знайдено.",
        L"Помилка взаємодії",
        MB_OK | MB_ICONERROR
    );

    return nullptr;
}

void Manager::PositionWindows()
{
    if (!object2Window || !object3Window)
        return;

    RECT workArea = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);

    const int workWidth = workArea.right - workArea.left;
    const int workHeight = workArea.bottom - workArea.top;

    const int leftWidth = 470;
    const int rightWidth = (workWidth > 1120) ? 620 : workWidth - leftWidth - 35;
    const int componentHeight = (workHeight > 650) ? 455 : workHeight - 205;
    const int top = workArea.top + 25;

    SetWindowPos(
        object2Window,
        HWND_TOP,
        workArea.left + 10,
        top,
        leftWidth,
        componentHeight,
        SWP_SHOWWINDOW
    );

    SetWindowPos(
        object3Window,
        HWND_TOP,
        workArea.left + leftWidth + 20,
        top,
        rightWidth,
        componentHeight,
        SWP_SHOWWINDOW
    );

    SetWindowPos(
        window,
        HWND_TOP,
        workArea.left + 10,
        workArea.bottom - MANAGER_HEIGHT - 5,
        MANAGER_WIDTH,
        MANAGER_HEIGHT,
        SWP_SHOWWINDOW
    );

    SetForegroundWindow(window);
}

void Manager::RunWork(const WorkParams& input)
{
    SetStatus(L"Запуск Object2 та Object3...");

    object2Window = EnsureComponent(OBJECT2_WINDOW_CLASS, L"Object2.exe");
    if (!object2Window)
    {
        SetStatus(L"Не вдалося запустити Object2.");
        return;
    }

    object3Window = EnsureComponent(OBJECT3_WINDOW_CLASS, L"Object3.exe");
    if (!object3Window)
    {
        SetStatus(L"Не вдалося запустити Object3.");
        return;
    }

    PositionWindows();

    WorkParams params = input;
    params.runId = ++runCounter;

    COPYDATASTRUCT copyData = {};
    copyData.dwData = COPYDATA_PARAMS;
    copyData.cbData = sizeof(params);
    copyData.lpData = &params;

    SetStatus(L"Передавання параметрів до Object2...");

    const LRESULT result = SendMessageW(
        object2Window,
        WM_COPYDATA,
        reinterpret_cast<WPARAM>(window),
        reinterpret_cast<LPARAM>(&copyData)
    );

    if (!result)
        SetStatus(L"Object2 не зміг виконати завдання.");
    else
        SetStatus(L"Очікування результату від Object3...");
}

void Manager::SetStatus(const std::wstring& message)
{
    if (statusLabel && IsWindow(statusLabel))
        SetWindowTextW(statusLabel, message.c_str());
}

void Manager::CloseComponents()
{
    if (object2Window && IsWindow(object2Window))
        SendMessageW(object2Window, WM_CLOSE, 0, 0);

    if (object3Window && IsWindow(object3Window))
        SendMessageW(object3Window, WM_CLOSE, 0, 0);

    object2Window = nullptr;
    object3Window = nullptr;
}

LRESULT Manager::HandleMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
        case WM_CREATE:
            CreateApplicationMenu();
            statusLabel = CreateWindowExW(
                0,
                L"STATIC",
                L"Оберіть Робота → Нова побудова, щоб почати.",
                WS_CHILD | WS_VISIBLE,
                12, 18, 410, 45,
                window,
                nullptr,
                instance,
                nullptr
            );
            return 0;

        case WM_COMMAND:
            switch (LOWORD(wParam))
            {
                case ID_MENU_RUN:
                    OpenParametersDialog();
                    return 0;

                case ID_MENU_EXIT:
                    SendMessageW(window, WM_CLOSE, 0, 0);
                    return 0;
            }
            break;

        case WM_COPYDATA:
        {
            auto* data = reinterpret_cast<COPYDATASTRUCT*>(lParam);
            if (!data || data->dwData != COPYDATA_POINTS || !object3Window)
                return FALSE;

            SetStatus(L"Object2 передав координати. Передавання до Object3...");

            // Передаємо той самий пакет даних наступній програмі.
            const LRESULT accepted = SendMessageW(
                object3Window,
                WM_COPYDATA,
                reinterpret_cast<WPARAM>(window),
                reinterpret_cast<LPARAM>(data)
            );

            if (!accepted)
                SetStatus(L"Object3 не прийняв масив координат.");

            return accepted;
        }

        case WM_APP_GRAPH_READY:
        {
            wchar_t text[160] = {};
            std::swprintf(
                text,
                160,
                L"Готово: Object3 побудував графік за %u точками. Можна запускати повторно.",
                static_cast<unsigned>(wParam)
            );
            SetStatus(text);
            return 0;
        }

        case WM_CLOSE:
            CloseComponents();
            DestroyWindow(window);
            return 0;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcW(window, message, wParam, lParam);
}

LRESULT CALLBACK Manager::WindowProc(
    HWND window,
    UINT message,
    WPARAM wParam,
    LPARAM lParam)
{
    Manager* self = reinterpret_cast<Manager*>(
        GetWindowLongPtrW(window, GWLP_USERDATA)
    );

    if (message == WM_NCCREATE)
    {
        auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<Manager*>(create->lpCreateParams);
        self->window = window;
        SetWindowLongPtrW(
            window,
            GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(self)
        );
    }

    if (self)
        return self->HandleMessage(message, wParam, lParam);

    return DefWindowProcW(window, message, wParam, lParam);
}
