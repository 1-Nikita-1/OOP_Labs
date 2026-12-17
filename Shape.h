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


// Абстрактний базовий клас
class Shape
{
public:
    virtual ~Shape() = default;
    virtual void Show(HDC hdc) const = 0;
};


// Клас крапки
class PointShape : public Shape
{
private:
    int x, y;

public:
    PointShape(int px, int py);
    void Show(HDC hdc) const override;
};


// Клас лінії
class LineShape : virtual public Shape
{
protected:
    int x1, y1, x2, y2;

public:
    LineShape(int px1, int py1, int px2, int py2);
    void Show(HDC hdc) const override;
};


// Клас прямокутника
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

    void Show(HDC hdc) const override;
};


// Клас еліпса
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

    void Show(HDC hdc) const override;
};


// Лінія з кружечками
// Множинне успадкування
class LineWithCircles : public LineShape, public EllipseShape
{
public:
    LineWithCircles(POINT start, POINT end);
    void Show(HDC hdc) const override;
};


// Каркас куба
// Множинне успадкування
class CubeShape : public RectShape, public LineShape
{
private:
    int left, top, right, bottom;
    int depth;

public:
    CubeShape(POINT first, POINT second);
    void Show(HDC hdc) const override;
};


// Створення геометричної фігури
Shape* CreateShape(
    ShapeType type,
    POINT start,
    POINT end
);


// Попереднє відображення фігури
void DrawShapePreview(
    HDC hdc,
    ShapeType type,
    POINT start,
    POINT current
);