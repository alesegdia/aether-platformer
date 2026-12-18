#include "troidgen/Geometry.h"

#include "troidgen/FloatMath.h"

namespace troidgen {

Vec2::Vec2(float x_, float y_)
    : x(x_)
    , y(y_)
{
}

void Vec2::Set(float x_, float y_)
{
    x = x_;
    y = y_;
}

void Vec2::Set(const Vec2& other)
{
    x = other.x;
    y = other.y;
}

Vec2 Vec2::Add(const Vec2& other) const
{
    return Vec2(x + other.x, y + other.y);
}

Vec2 Vec2::Sub(const Vec2& other) const
{
    return Vec2(x - other.x, y - other.y);
}

float Vec2::Distance(const Vec2& other) const
{
    // Original: (float) Math.sqrt(Math.pow(x - o.x, 2) + Math.pow(y - o.y, 2)). The differences are
    // float; squaring a float in double is exact, so d * d equals Math.pow(d, 2).
    const double dx = static_cast<double>(x - other.x);
    const double dy = static_cast<double>(y - other.y);
    return fmath::SqrtToFloat(dx * dx + dy * dy);
}

float Vec2::Mod() const
{
    const float xx = x * x;
    const float yy = y * y;
    const float k = xx + yy;
    return fmath::SqrtToFloat(static_cast<double>(k));
}

void Vec2::Nor()
{
    x /= Mod();
    y /= Mod();
}

void Vec2::Scale(float factor)
{
    x *= factor;
    y *= factor;
}

bool Vec2::operator==(const Vec2& other) const
{
    return x == other.x && y == other.y;
}

bool Vec2::operator!=(const Vec2& other) const
{
    return !(*this == other);
}

Rect::Rect(float x, float y, float width, float height)
    : position(x, y)
    , size(width, height)
{
}

float Rect::X1() const
{
    return position.x;
}

float Rect::Y1() const
{
    return position.y;
}

float Rect::X2() const
{
    return position.x + size.x;
}

float Rect::Y2() const
{
    return position.y + size.y;
}

bool Rect::CollideWith(const Rect& other) const
{
    return X1() < other.X2() && X2() > other.X1() && Y1() < other.Y2() && Y2() > other.Y1();
}

bool Rect::IsTouching(const Rect& other) const
{
    const bool tl = X1() == other.X2() && Y1() == other.Y2();
    const bool br = X2() == other.X1() && Y2() == other.Y1();

    const bool bl = X1() == other.X2() && Y2() == other.Y1();
    const bool tr = X2() == other.X1() && Y1() == other.Y2();

    const bool apart = other.X1() - X2() > 0.f || X1() - other.X2() > 0.f || other.Y1() - Y2() > 0.f
        || Y1() - other.Y2() > 0.f;

    return !apart && !tl && !br && !bl && !tr;
}

}
