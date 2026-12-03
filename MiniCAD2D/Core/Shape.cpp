#include "Core/Shape.h"

#include <algorithm>
#include <cmath>

namespace Core
{

QPen ShapeStyle::toPen() const
{
    QPen pen(color);
    pen.setWidthF(std::max(0.5, lineweight));
    pen.setCosmetic(true);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    pen.setStyle(linetype == LineType::Dashed ? Qt::DashLine : Qt::SolidLine);
    return pen;
}

QJsonObject ShapeStyle::toJson() const
{
    QJsonObject obj;
    obj["color"] = color.name(QColor::HexRgb).toUpper();
    obj["lineweight"] = lineweight;
    obj["linetype"] = lineTypeToString(linetype);
    return obj;
}

ShapeStyle ShapeStyle::fromJson(const QJsonObject& obj)
{
    ShapeStyle style;
    if (obj.contains("color") && obj["color"].isString())
    {
        const QColor parsed(obj["color"].toString());
        if (parsed.isValid())
        {
            style.color = parsed;
        }
    }
    if (obj.contains("lineweight") && obj["lineweight"].isDouble())
    {
        const double lw = obj["lineweight"].toDouble();
        if (std::isfinite(lw) && lw > 0.0 && lw <= 50.0)
        {
            style.lineweight = lw;
        }
    }
    if (obj.contains("linetype") && obj["linetype"].isString())
    {
        style.linetype = lineTypeFromString(obj["linetype"].toString());
    }
    return style;
}

QString shapeTypeToString(ShapeType type)
{
    switch (type)
    {
    case ShapeType::Line:
        return "Line";
    case ShapeType::Rectangle:
        return "Rectangle";
    case ShapeType::Circle:
        return "Circle";
    case ShapeType::Polygon:
        return "Polygon";
    }
    return "Unknown";
}

bool shapeTypeFromString(const QString& text, ShapeType& outType)
{
    if (text.compare("Line", Qt::CaseInsensitive) == 0)
    {
        outType = ShapeType::Line;
        return true;
    }
    if (text.compare("Rectangle", Qt::CaseInsensitive) == 0)
    {
        outType = ShapeType::Rectangle;
        return true;
    }
    if (text.compare("Circle", Qt::CaseInsensitive) == 0)
    {
        outType = ShapeType::Circle;
        return true;
    }
    if (text.compare("Polygon", Qt::CaseInsensitive) == 0)
    {
        outType = ShapeType::Polygon;
        return true;
    }
    return false;
}

QString lineTypeToString(LineType type)
{
    return type == LineType::Dashed ? "Dashed" : "Continuous";
}

LineType lineTypeFromString(const QString& text)
{
    if (text.compare("Dashed", Qt::CaseInsensitive) == 0)
    {
        return LineType::Dashed;
    }
    return LineType::Continuous;
}

void Shape::move(double dx, double dy)
{
    transform(Matrix3x3::translation(dx, dy));
}

void Shape::rotate(double angleDegrees)
{
    rotateAround(center(), angleDegrees);
}

void Shape::rotateAround(const QPointF& pivot, double angleDegrees)
{
    transform(Matrix3x3::rotationAround(pivot, angleDegrees));
}

void Shape::scale(double sx, double sy)
{
    scaleAround(center(), sx, sy);
}

void Shape::scaleAround(const QPointF& pivot, double sx, double sy)
{
    transform(Matrix3x3::scalingAround(pivot, sx, sy));
}

double Shape::distanceToSegment(const QPointF& p, const QPointF& a, const QPointF& b)
{
    const double abx = b.x() - a.x();
    const double aby = b.y() - a.y();
    const double lenSq = abx * abx + aby * aby;

    if (lenSq <= 1e-12)
    {
        return std::hypot(p.x() - a.x(), p.y() - a.y());
    }

    double t = ((p.x() - a.x()) * abx + (p.y() - a.y()) * aby) / lenSq;
    t = std::clamp(t, 0.0, 1.0);
    const double projX = a.x() + t * abx;
    const double projY = a.y() + t * aby;
    return std::hypot(p.x() - projX, p.y() - projY);
}

QJsonObject Shape::buildBaseJson(const QJsonObject& geometry) const
{
    QJsonObject root;
    root["id"] = m_id;
    root["type"] = typeName();
    root["layer"] = m_layer;
    root["style"] = m_style.toJson();
    root["geometry"] = geometry;
    return root;
}

void Shape::copyBasePropertiesTo(Shape& target) const
{
    target.m_id = m_id;
    target.m_layer = m_layer;
    target.m_style = m_style;
}

} // namespace Core
