#include <windows.h>
#include "IPC.h"

#include <algorithm>
#include <cwchar>
#include <utility>
#include <cmath>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    HWND gWindow = nullptr;
    HWND gManager = nullptr;

    WorkParams gParams;
    std::vector<PointData> gPoints;

    bool gHasData = false;
    HFONT gUiFont = nullptr;

    bool ReadPointsFromClipboard(HWND owner, std::vector<PointData>& points)
    {
        points.clear();

        if (!OpenClipboard(owner))
            return false;

        HANDLE clipboardData = GetClipboardData(CF_UNICODETEXT);
        if (!clipboardData)
        {
            CloseClipboard();
            return false;
        }

        const wchar_t* source =
            static_cast<const wchar_t*>(GlobalLock(clipboardData));

        if (!source)
        {
            CloseClipboard();
            return false;
        }

        std::wistringstream input(source);
        int x = 0, y = 0;

        while (input >> x >> y)
        {
            points.push_back({x, y});

            if (points.size() > MAX_POINT_COUNT)
                break;
        }

        GlobalUnlock(clipboardData);
        CloseClipboard();

        return !points.empty() && points.size() <= MAX_POINT_COUNT;
    }

    bool ValidatePointsPacket(
        const COPYDATASTRUCT* copyData,
        PointsPacketHeader& header,
        std::vector<PointData>& pointArray)
    {
        if (!copyData || copyData->dwData != COPYDATA_POINTS ||
            !copyData->lpData || copyData->cbData < sizeof(PointsPacketHeader))
            return false;

        std::memcpy(&header, copyData->lpData, sizeof(header));

        if (header.count < 2 || header.count > MAX_POINT_COUNT)
            return false;

        const std::size_t expectedSize =
            sizeof(PointsPacketHeader) +
            static_cast<std::size_t>(header.count) * sizeof(PointData);

        if (copyData->cbData != expectedSize)
            return false;

        pointArray.resize(header.count);

        const auto* source =
            static_cast<const unsigned char*>(copyData->lpData) +
            sizeof(PointsPacketHeader);

        std::memcpy(
            pointArray.data(),
            source,
            pointArray.size() * sizeof(PointData)
        );

        return true;
    }

    void SortPoints()
    {
        std::stable_sort(
            gPoints.begin(),
            gPoints.end(),
            [](const PointData& first, const PointData& second)
            {
                if (first.x != second.x)
                    return first.x < second.x;

                return first.y < second.y;
            }
        );
    }

    void DrawGraph(HDC dc, const RECT& client)
    {
        FillRect(dc, &client, reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1));
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(25, 25, 25));

        if (!gHasData || gPoints.size() < 2)
        {
            const wchar_t message[] =
                L"Очікування координат з Clipboard Windows...";

            TextOutW(
                dc, 18, 18, message,
                static_cast<int>(std::wcslen(message))
            );

            return;
        }

        const int width = client.right - client.left;
        const int height = client.bottom - client.top;

        const int left = 72;
        const int top = 48;
        const int right = width - 28;
        const int bottom = height - 62;

        if (right <= left || bottom <= top)
            return;

        const double xRange =
            static_cast<double>(gParams.xMax) - gParams.xMin;

        const double yRange =
            static_cast<double>(gParams.yMax) - gParams.yMin;

        if (xRange <= 0.0 || yRange <= 0.0)
            return;

        wchar_t heading[128] = {};

        std::swprintf(
            heading,
            128,
            L"Графік: y = f(x)    |    Кількість точок: %u",
            static_cast<unsigned>(gPoints.size())
        );

        TextOutW(
            dc, left, 12, heading,
            static_cast<int>(std::wcslen(heading))
        );

        HPEN gridPen = CreatePen(PS_SOLID, 1, RGB(225, 225, 225));
        HPEN axisPen = CreatePen(PS_SOLID, 2, RGB(40, 40, 40));
        HPEN graphPen = CreatePen(PS_SOLID, 2, RGB(35, 95, 190));
        HBRUSH pointBrush = CreateSolidBrush(RGB(190, 45, 45));

        HGDIOBJ oldPen = SelectObject(dc, gridPen);

        // Сітка та підписи значень осі X.
        for (int tick = 0; tick <= 5; ++tick)
        {
            const double fraction = tick / 5.0;
            const int px = left + static_cast<int>((right - left) * fraction);
            const int value = static_cast<int>(
                std::lround(gParams.xMin + xRange * fraction)
            );

            MoveToEx(dc, px, top, nullptr);
            LineTo(dc, px, bottom);

            wchar_t label[32] = {};
            std::swprintf(label, 32, L"%d", value);

            TextOutW(
                dc, px - 12, bottom + 10, label,
                static_cast<int>(std::wcslen(label))
            );
        }

        // Сітка та підписи значень осі Y.
        for (int tick = 0; tick <= 5; ++tick)
        {
            const double fraction = tick / 5.0;
            const int py = bottom - static_cast<int>((bottom - top) * fraction);
            const int value = static_cast<int>(
                std::lround(gParams.yMin + yRange * fraction)
            );

            MoveToEx(dc, left, py, nullptr);
            LineTo(dc, right, py);

            wchar_t label[32] = {};
            std::swprintf(label, 32, L"%d", value);

            TextOutW(
                dc, 12, py - 8, label,
                static_cast<int>(std::wcslen(label))
            );
        }

        // Осі координат.
        SelectObject(dc, axisPen);
        MoveToEx(dc, left, top, nullptr);
        LineTo(dc, left, bottom);
        LineTo(dc, right, bottom);

        TextOutW(dc, right - 8, bottom + 34, L"X", 1);
        TextOutW(dc, left - 28, top - 20, L"Y", 1);

        // Лінія графіка.
        SelectObject(dc, graphPen);

        bool firstPoint = true;

        for (const PointData& point : gPoints)
        {
            const double xFraction =
                (static_cast<double>(point.x) - gParams.xMin) / xRange;

            const double yFraction =
                (static_cast<double>(point.y) - gParams.yMin) / yRange;

            const int px = left + static_cast<int>(xFraction * (right - left));
            const int py = bottom - static_cast<int>(yFraction * (bottom - top));

            if (firstPoint)
            {
                MoveToEx(dc, px, py, nullptr);
                firstPoint = false;
            }
            else
            {
                LineTo(dc, px, py);
            }
        }

        // Позначення точок.
        HGDIOBJ oldBrush = SelectObject(dc, pointBrush);
        SelectObject(dc, axisPen);

        for (const PointData& point : gPoints)
        {
            const double xFraction =
                (static_cast<double>(point.x) - gParams.xMin) / xRange;

            const double yFraction =
                (static_cast<double>(point.y) - gParams.yMin) / yRange;

            const int px = left + static_cast<int>(xFraction * (right - left));
            const int py = bottom - static_cast<int>(yFraction * (bottom - top));

            Ellipse(dc, px - 4, py - 4, px + 5, py + 5);
        }

        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);

        DeleteObject(pointBrush);
        DeleteObject(graphPen);
        DeleteObject(axisPen);
        DeleteObject(gridPen);
    }

    LRESULT CALLBACK WindowProc(
        HWND window,
        UINT message,
        WPARAM wParam,
        LPARAM lParam)
    {
        switch (message)
        {
            case WM_CREATE:
                gWindow = window;

                gUiFont = CreateFontW(
                    -18, 0, 0, 0,
                    FW_NORMAL, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET,
                    OUT_DEFAULT_PRECIS,
                    CLIP_DEFAULT_PRECIS,
                    CLEARTYPE_QUALITY,
                    DEFAULT_PITCH | FF_DONTCARE,
                    L"Segoe UI"
                );

                return 0;

            case WM_COPYDATA:
            {
                const auto* copyData =
                    reinterpret_cast<const COPYDATASTRUCT*>(lParam);

                PointsPacketHeader header;
                std::vector<PointData> receivedPoints;

                if (!ValidatePointsPacket(copyData, header, receivedPoints))
                    return FALSE;

                gManager = reinterpret_cast<HWND>(wParam);
                gParams = header.params;
                gPoints = std::move(receivedPoints);

                // Object3 самостійно читає Clipboard Windows.
                std::vector<PointData> clipboardPoints;

                if (ReadPointsFromClipboard(window, clipboardPoints) &&
                    clipboardPoints.size() == gPoints.size())
                {
                    bool sameData = true;

                    for (std::size_t i = 0; i < gPoints.size(); ++i)
                    {
                        if (clipboardPoints[i].x != gPoints[i].x ||
                            clipboardPoints[i].y != gPoints[i].y)
                        {
                            sameData = false;
                            break;
                        }
                    }

                    if (sameData)
                        gPoints = std::move(clipboardPoints);
                }

                SortPoints();
                gHasData = true;
                InvalidateRect(window, nullptr, TRUE);

                if (gManager && IsWindow(gManager))
                {
                    PostMessageW(
                        gManager,
                        WM_APP_GRAPH_READY,
                        static_cast<WPARAM>(gPoints.size()),
                        static_cast<LPARAM>(gParams.runId)
                    );
                }

                return TRUE;
            }

            case WM_PAINT:
            {
                PAINTSTRUCT paint{};
                HDC dc = BeginPaint(window, &paint);

                RECT client{};
                GetClientRect(window, &client);

                HGDIOBJ oldFont = gUiFont
                    ? SelectObject(dc, gUiFont)
                    : nullptr;

                DrawGraph(dc, client);

                if (oldFont)
                    SelectObject(dc, oldFont);

                EndPaint(window, &paint);
                return 0;
            }

            case WM_CLOSE:
                DestroyWindow(window);
                return 0;

            case WM_DESTROY:
                gWindow = nullptr;

                if (gUiFont)
                {
                    DeleteObject(gUiFont);
                    gUiFont = nullptr;
                }

                PostQuitMessage(0);
                return 0;
        }

        return DefWindowProcW(window, message, wParam, lParam);
    }
}

int WINAPI wWinMain(
    HINSTANCE instance,
    HINSTANCE,
    PWSTR,
    int showCommand)
{
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    windowClass.hbrBackground =
        reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    windowClass.lpszClassName = OBJECT3_WINDOW_CLASS;

    if (!RegisterClassExW(&windowClass) &&
        GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return 1;

    HWND window = CreateWindowExW(
        0,
        OBJECT3_WINDOW_CLASS,
        L"Object3 — графік y=f(x)",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        650,
        480,
        nullptr,
        nullptr,
        instance,
        nullptr
    );

    if (!window)
        return 1;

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