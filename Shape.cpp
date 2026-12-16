#include "Shape.h"

#include <cstdlib>
#include <new>

// Нормалізація координат для фігур, що задаються двома кутами.
static void NormalizeBounds(
    int x1, int y1,
    int x2, int y2,
    int& left, int& top,
    int& right, int& bottom)
{
    left = (x1 < x2) ? x1 : x2;
    top = (y1 < y2) ? y1 : y2;
    right = (x1 > x2) ? x1 : x2;
    bottom = (y1 > y2) ? y1 : y2;
}

// Розрахунок меж прямокутника, який будується від центру.
static void GetRectBounds(
    POINT center,
    POINT corner,
    int& left, int& top,
    int& right, int& bottom)
{
    int dx = std::abs(corner.x - center.x);
    int dy = std::abs(corner.y - center.y);

    left = center.x - dx;
    right = center.x + dx;
    top = center.y - dy;
    bottom = center.y + dy;
}

// Крапка
PointShape::PointShape(int px, int py) : x(px), y(py)
{
}

void PointShape::Show(HDC hdc) const
{
    SetPixelV(hdc, x, y, RGB(0, 0, 0));
}

// Лінія
LineShape::LineShape(int px1, int py1, int px2, int py2)
    : x1(px1), y1(py1), x2(px2), y2(py2)
{
}

void LineShape::Show(HDC hdc) const
{
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    if (!pen)
        return;

    HGDIOBJ oldPen = SelectObject(hdc, pen);
    MoveToEx(hdc, x1, y1, nullptr);
    LineTo(hdc, x2, y2);
    SelectObject(hdc, oldPen);

    DeleteObject(pen);
}

// Прямокутник: початкова точка є центром.
RectShape::RectShape(int cx, int cy, int ex, int ey)
    : centerX(cx), centerY(cy), cornerX(ex), cornerY(ey)
{
}

void RectShape::Show(HDC hdc) const
{
    int left, top, right, bottom;

    GetRectBounds(
        { centerX, centerY }, { cornerX, cornerY },
        left, top, right, bottom
    );

    HPEN pen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    HBRUSH brush = CreateSolidBrush(RGB(255, 255, 255));

    if (!pen || !brush)
    {
        if (pen) DeleteObject(pen);
        if (brush) DeleteObject(brush);
        return;
    }

    HGDIOBJ oldPen = SelectObject(hdc, pen);
    HGDIOBJ oldBrush = SelectObject(hdc, brush);
    Rectangle(hdc, left, top, right, bottom);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);

    DeleteObject(brush);
    DeleteObject(pen);
}

// Еліпс: задається двома протилежними кутами.
EllipseShape::EllipseShape(int px1, int py1, int px2, int py2)
    : x1(px1), y1(py1), x2(px2), y2(py2)
{
}

void EllipseShape::Show(HDC hdc) const
{
    int left, top, right, bottom;
    NormalizeBounds(x1, y1, x2, y2, left, top, right, bottom);

    HPEN pen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    if (!pen)
        return;

    HGDIOBJ oldPen = SelectObject(hdc, pen);
    HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Ellipse(hdc, left, top, right, bottom);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);

    DeleteObject(pen);
}

// Створення об'єкта потрібного похідного класу.
Shape* CreateShape(ShapeType type, POINT start, POINT end)
{
    switch (type)
    {
        case TYPE_POINT:
            return new (std::nothrow) PointShape(start.x, start.y);

        case TYPE_LINE:
            return new (std::nothrow) LineShape(
                start.x, start.y, end.x, end.y
            );

        case TYPE_RECT:
            return new (std::nothrow) RectShape(
                start.x, start.y, end.x, end.y
            );

        case TYPE_ELLIPSE:
            return new (std::nothrow) EllipseShape(
                start.x, start.y, end.x, end.y
            );
    }

    return nullptr;
}

// Червоний суцільний гумовий слід для варіанта 25.
void DrawShapePreview(
    HDC hdc,
    ShapeType type,
    POINT start,
    POINT current)
{
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(255, 0, 0));
    if (!pen)
        return;

    HGDIOBJ oldPen = SelectObject(hdc, pen);
    HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));

    int left, top, right, bottom;

    switch (type)
    {
        case TYPE_POINT:
            SetPixelV(hdc, start.x, start.y, RGB(255, 0, 0));
            break;

        case TYPE_LINE:
            MoveToEx(hdc, start.x, start.y, nullptr);
            LineTo(hdc, current.x, current.y);
            break;

        case TYPE_RECT:
            GetRectBounds(start, current, left, top, right, bottom);
            Rectangle(hdc, left, top, right, bottom);
            break;

        case TYPE_ELLIPSE:
            NormalizeBounds(
                start.x, start.y, current.x, current.y,
                left, top, right, bottom
            );
            Ellipse(hdc, left, top, right, bottom);
            break;
    }

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(pen);
}