#pragma once

#include <windows.h>
#include <cstdint>

inline constexpr wchar_t LAB6_WINDOW_CLASS[] = L"Lab6ManagerWindow";
inline constexpr wchar_t OBJECT2_WINDOW_CLASS[] = L"Lab6Object2Window";
inline constexpr wchar_t OBJECT3_WINDOW_CLASS[] = L"Lab6Object3Window";

inline constexpr ULONG_PTR COPYDATA_PARAMS = 0x4C360001;
inline constexpr ULONG_PTR COPYDATA_POINTS = 0x4C360002;
inline constexpr UINT WM_APP_GRAPH_READY = WM_APP + 20;
inline constexpr UINT MAX_POINT_COUNT = 1000;

struct WorkParams
{
    int nPoint = 10;
    int xMin = -10;
    int xMax = 10;
    int yMin = -10;
    int yMax = 10;
    std::uint32_t runId = 0;
};

struct PointData
{
    int x = 0;
    int y = 0;
};

struct PointsPacketHeader
{
    WorkParams params;
    std::uint32_t count = 0;
};
