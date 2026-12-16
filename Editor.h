#pragma once

#ifndef _WIN32_IE
#define _WIN32_IE 0x0600
#endif

#include <windows.h>
#include <commctrl.h>

#include "Shape.h"

class MyEditor
{
private:
    static constexpr int MAX_SHAPES = 125;

    HWND hwnd = nullptr;
    HWND toolbar = nullptr;
    HINSTANCE hInstance = nullptr;
    HMENU mainMenu = nullptr;
    HIMAGELIST imageList = nullptr;

    // Статичний масив вказівників згідно з варіантом 25.
    Shape* pcshape[MAX_SHAPES] = {};
    int shapeCount = 0;

    ShapeType currentShape = TYPE_POINT;
    bool isDrawing = false;
    POINT startPoint = {};
    POINT currentPoint = {};

    HMENU CreateApplicationMenu();
    HIMAGELIST CreateToolbarImages();
    bool CreateToolbar();

    void AddShape(Shape* shape);
    void ClearShapes();
    void UpdateTitle();
    void Cleanup();

    LRESULT OnCreate();
    LRESULT OnCommand(WPARAM wParam);
    LRESULT OnNotify(LPARAM lParam);
    LRESULT OnLButtonDown(LPARAM lParam);
    LRESULT OnMouseMove(LPARAM lParam);
    LRESULT OnLButtonUp(LPARAM lParam);
    LRESULT OnPaint();
    LRESULT OnSize();

    LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam);

    // Статичний callback передає повідомлення методам об'єкта MyEditor.
    static LRESULT CALLBACK WindowProc(
        HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam
    );

public:
    int Run(HINSTANCE instance, int nCmdShow);
};