
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <commctrl.h>
#include "IPC.h"

#include <chrono>
#include <cstring>
#include <random>
#include <string>
#include <vector>
#include <sstream>
#include <algorithm>

namespace
{
    constexpr int ID_STATUS = 2001;
    constexpr int ID_POINTS_LIST = 2002;

    HWND gWindow = nullptr;
    HWND gStatus = nullptr;
    HWND gList = nullptr;
    HWND gManager = nullptr;
    HFONT gFont = nullptr;

    std::vector<PointData> gPoints;
    WorkParams gParams;

    bool WritePointsToClipboard(HWND owner, const std::vector<PointData>& points)
    {
        std::wostringstream stream;

        for (const auto& point : points)
            stream << point.x << L'\t' << point.y << L"\r\n";

        const std::wstring value = stream.str();
        const SIZE_T bytes = (value.size() + 1) * sizeof(wchar_t);

        if (!OpenClipboard(owner)) return false;
        if (!EmptyClipboard()) { CloseClipboard(); return false; }

        HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
        if (!memory) { CloseClipboard(); return false; }

        void* destination = GlobalLock(memory);
        if (!destination)
        {
            GlobalFree(memory);
            CloseClipboard();
            return false;
        }

        std::memcpy(destination, value.c_str(), bytes);
        GlobalUnlock(memory);

        if (!SetClipboardData(CF_UNICODETEXT, memory))
        {
            GlobalFree(memory);
            CloseClipboard();
            return false;
        }

        CloseClipboard();
        return true;
    }

    void GeneratePoints()
    {
        gPoints.clear();
        gPoints.reserve(static_cast<std::size_t>(gParams.nPoint));

        const auto seed =
            std::chrono::steady_clock::now().time_since_epoch().count();

        std::mt19937 generator(
            static_cast<unsigned int>(seed) ^
            gParams.runId ^
            GetTickCount()
        );

        std::uniform_int_distribution<int> xDistribution(
            gParams.xMin, gParams.xMax
        );

        std::uniform_int_distribution<int> yDistribution(
            gParams.yMin, gParams.yMax
        );

        for (int i = 0; i < gParams.nPoint; ++i)
            gPoints.push_back({
                xDistribution(generator),
                yDistribution(generator)
            });
    }

    void AddColumn(int index, const wchar_t* title, int width)
    {
        LVCOLUMNW column{};
        column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
        column.pszText = const_cast<LPWSTR>(title);
        column.cx = width;
        column.iSubItem = index;

        SendMessageW(
            gList,
            LVM_INSERTCOLUMNW,
            index,
            reinterpret_cast<LPARAM>(&column)
        );
    }

    void SetCell(int row, int column, const std::wstring& value)
    {
        LVITEMW item{};
        item.iSubItem = column;
        item.pszText = const_cast<LPWSTR>(value.c_str());

        SendMessageW(
            gList,
            LVM_SETITEMTEXTW,
            row,
            reinterpret_cast<LPARAM>(&item)
        );
    }

    void UpdateOutput(bool clipboardOk)
    {
        if (gStatus)
        {
            const std::wstring status =
                L"Створено точок: " + std::to_wstring(gPoints.size()) +
                (clipboardOk
                    ? L"    Дані записано до Clipboard"
                    : L"    Помилка запису Clipboard");

            SetWindowTextW(gStatus, status.c_str());
        }

        if (!gList) return;

        SendMessageW(gList, LVM_DELETEALLITEMS, 0, 0);

        for (std::size_t i = 0; i < gPoints.size(); ++i)
        {
            std::wstring number = std::to_wstring(i + 1);

            LVITEMW item{};
            item.mask = LVIF_TEXT;
            item.iItem = static_cast<int>(i);
            item.pszText = const_cast<LPWSTR>(number.c_str());

            const int row = static_cast<int>(SendMessageW(
                gList, LVM_INSERTITEMW, 0,
                reinterpret_cast<LPARAM>(&item)
            ));

            if (row >= 0)
            {
                SetCell(row, 1, std::to_wstring(gPoints[i].x));
                SetCell(row, 2, std::to_wstring(gPoints[i].y));
            }
        }
    }

    void LayoutControls(int width, int height)
    {
        if (gStatus)
            MoveWindow(gStatus, 10, 8, width - 20, 26, TRUE);

        if (!gList) return;

        MoveWindow(gList, 10, 40, width - 20, height - 50, TRUE);

        const int tableWidth = std::max(180, width - 20);
        const int numberWidth = 55;
        const int valueWidth = std::max(55, (tableWidth - numberWidth) / 2);

        SendMessageW(gList, LVM_SETCOLUMNWIDTH, 0, numberWidth);
        SendMessageW(gList, LVM_SETCOLUMNWIDTH, 1, valueWidth);
        SendMessageW(
            gList,
            LVM_SETCOLUMNWIDTH,
            2,
            std::max(55, tableWidth - numberWidth - valueWidth)
        );
    }

    bool SendPointsToManager()
    {
        if (!gManager || !IsWindow(gManager)) return false;

        PointsPacketHeader header{};
        header.params = gParams;
        header.count = static_cast<std::uint32_t>(gPoints.size());

        std::vector<unsigned char> packet(
            sizeof(header) + gPoints.size() * sizeof(PointData)
        );

        std::memcpy(packet.data(), &header, sizeof(header));

        if (!gPoints.empty())
            std::memcpy(
                packet.data() + sizeof(header),
                gPoints.data(),
                gPoints.size() * sizeof(PointData)
            );

        COPYDATASTRUCT data{};
        data.dwData = COPYDATA_POINTS;
        data.cbData = static_cast<DWORD>(packet.size());
        data.lpData = packet.data();

        return SendMessageW(
            gManager,
            WM_COPYDATA,
            reinterpret_cast<WPARAM>(gWindow),
            reinterpret_cast<LPARAM>(&data)
        ) != FALSE;
    }

    LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
    {
        switch (message)
        {
            case WM_CREATE:
            {
                gWindow = window;

                gFont = CreateFontW(
                    -17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI"
                );

                gStatus = CreateWindowExW(
                    0, L"STATIC", L"Очікування параметрів від Lab6...",
                    WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE,
                    10, 8, 450, 26, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_STATUS)),
                    GetModuleHandleW(nullptr), nullptr
                );

                gList = CreateWindowExW(
                    WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                    WS_CHILD | WS_VISIBLE | LVS_REPORT |
                        LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                    10, 40, 450, 380, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_POINTS_LIST)),
                    GetModuleHandleW(nullptr), nullptr
                );

                if (gFont)
                {
                    if (gStatus)
                        SendMessageW(gStatus, WM_SETFONT,
                            reinterpret_cast<WPARAM>(gFont), TRUE);

                    if (gList)
                        SendMessageW(gList, WM_SETFONT,
                            reinterpret_cast<WPARAM>(gFont), TRUE);
                }

                if (gList)
                {
                    SendMessageW(
                        gList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                        LVS_EX_FULLROWSELECT |
                            LVS_EX_GRIDLINES |
                            LVS_EX_DOUBLEBUFFER
                    );

                    AddColumn(0, L"№", 55);
                    AddColumn(1, L"X", 180);
                    AddColumn(2, L"Y", 180);
                }

                RECT rc{};
                GetClientRect(window, &rc);
                LayoutControls(rc.right, rc.bottom);

                return 0;
            }

            case WM_SIZE:
                LayoutControls(LOWORD(lParam), HIWORD(lParam));
                return 0;

            case WM_COPYDATA:
            {
                const auto* data =
                    reinterpret_cast<const COPYDATASTRUCT*>(lParam);

                if (!data || data->dwData != COPYDATA_PARAMS ||
                    data->cbData != sizeof(WorkParams) || !data->lpData)
                    return FALSE;

                const auto* params =
                    static_cast<const WorkParams*>(data->lpData);

                if (params->nPoint < 2 ||
                    params->nPoint > static_cast<int>(MAX_POINT_COUNT) ||
                    params->xMin >= params->xMax ||
                    params->yMin >= params->yMax)
                    return FALSE;

                gManager = reinterpret_cast<HWND>(wParam);
                gParams = *params;

                GeneratePoints();

                const bool clipboardOk =
                    WritePointsToClipboard(window, gPoints);

                UpdateOutput(clipboardOk);

                return SendPointsToManager() ? TRUE : FALSE;
            }

            case WM_CLOSE:
                DestroyWindow(window);
                return 0;

            case WM_DESTROY:
                gWindow = gStatus = gList = nullptr;

                if (gFont)
                {
                    DeleteObject(gFont);
                    gFont = nullptr;
                }

                PostQuitMessage(0);
                return 0;
        }

        return DefWindowProcW(window, message, wParam, lParam);
    }
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand)
{
    INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_LISTVIEW_CLASSES};
    InitCommonControlsEx(&controls);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = OBJECT2_WINDOW_CLASS;

    if (!RegisterClassExW(&wc) &&
        GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return 1;

    HWND window = CreateWindowExW(
        0, OBJECT2_WINDOW_CLASS, L"Object2 — генератор координат",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 480, 520,
        nullptr, nullptr, instance, nullptr
    );

    if (!window) return 1;

    ShowWindow(window, showCommand);
    UpdateWindow(window);

    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    return static_cast<int>(message.wParam);
}
