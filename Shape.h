#pragma once

#include <windows.h>

// Типи геометричних об'єктів
enum ShapeType
{
    TYPE_POINT,
    TYPE_LINE,
    TYPE_RECT,
    TYPE_ELLIPSE,
    TYPE_LINE_CIRCLES,
    TYPE_CUBE
};

// Абстрактний базовий клас геометричної фігури
class Shape
{
public:
    virtual ~Shape() = default;

    virtual void Show(HDC hdc, bool selected = false) const = 0;
    virtual ShapeType GetType() const = 0;
    virtual POINT GetStartPoint() const = 0;
    virtual POINT GetEndPoint() const = 0;
};

// Крапка
class PointShape : public Shape
{
private:
    int x, y;

public:
    PointShape(int px, int py);

    void Show(HDC hdc, bool selected = false) const override;
    ShapeType GetType() const override { return TYPE_POINT; }
    POINT GetStartPoint() const override { return { x, y }; }
    POINT GetEndPoint() const override { return { x, y }; }
};

// Лінія
class LineShape : virtual public Shape
{
protected:
    int x1, y1, x2, y2;

public:
    LineShape(int px1, int py1, int px2, int py2);

    void Show(HDC hdc, bool selected = false) const override;
    ShapeType GetType() const override { return TYPE_LINE; }
    POINT GetStartPoint() const override { return { x1, y1 }; }
    POINT GetEndPoint() const override { return { x2, y2 }; }
};

// Прямокутник
class RectShape : virtual public Shape
{
protected:
    int centerX, centerY;
    int cornerX, cornerY;
    bool filled;

public:
    RectShape(
        int cx, int cy,
        int ex, int ey,
        bool fill = true
    );

    void Show(HDC hdc, bool selected = false) const override;
    ShapeType GetType() const override { return TYPE_RECT; }
    POINT GetStartPoint() const override { return { centerX, centerY }; }
    POINT GetEndPoint() const override { return { cornerX, cornerY }; }
};

// Еліпс
class EllipseShape : virtual public Shape
{
protected:
    int x1, y1, x2, y2;
    bool filled;
    COLORREF fillColor;

public:
    EllipseShape(
        int px1, int py1,
        int px2, int py2,
        bool fill = false,
        COLORREF color = RGB(255, 255, 255)
    );

    void Show(HDC hdc, bool selected = false) const override;
    ShapeType GetType() const override { return TYPE_ELLIPSE; }
    POINT GetStartPoint() const override { return { x1, y1 }; }
    POINT GetEndPoint() const override { return { x2, y2 }; }
};

// Лінія з кружечками — множинне успадкування
class LineWithCircles : public LineShape, public EllipseShape
{
public:
    LineWithCircles(POINT start, POINT end);

    void Show(HDC hdc, bool selected = false) const override;
    ShapeType GetType() const override { return TYPE_LINE_CIRCLES; }
    POINT GetStartPoint() const override { return { LineShape::x1, LineShape::y1 }; }
    POINT GetEndPoint() const override { return { LineShape::x2, LineShape::y2 }; }
};

// Каркас куба — множинне успадкування
class CubeShape : public RectShape, public LineShape
{
private:
    int left, top, right, bottom;
    int depth;
    POINT originalFirst;
    POINT originalSecond;

public:
    CubeShape(POINT first, POINT second);

    void Show(HDC hdc, bool selected = false) const override;
    ShapeType GetType() const override { return TYPE_CUBE; }
    POINT GetStartPoint() const override { return originalFirst; }
    POINT GetEndPoint() const override { return originalSecond; }
};

// Створення геометричної фігури
Shape* CreateShape(
    ShapeType type,
    POINT start,
    POINT end
);

// Попереднє відображення фігури під час малювання
void DrawShapePreview(
    HDC hdc,
    ShapeType type,
    POINT start,
    POINT current
);
