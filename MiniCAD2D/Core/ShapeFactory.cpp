#include "Core/ShapeFactory.h"

#include "Core/Circle.h"
#include "Core/Line.h"
#include "Core/Polygon.h"
#include "Core/Rectangle.h"

#include <QJsonArray>
#include <array>
#include <cmath>
#include <vector>

namespace Core
{

namespace
{

bool readFiniteDouble(const QJsonObject& obj, const QString& key, double& outValue)
{
    if (!obj.contains(key) || !obj[key].isDouble())
    {
        return false;
    }
    const double v = obj[key].toDouble();
    if (!std::isfinite(v))
    {
        return false;
    }
    outValue = v;
    return true;
}

bool readPointObject(const QJsonObject& obj, QPointF& outPoint)
{
    double x = 0.0;
    double y = 0.0;
    if (!readFiniteDouble(obj, "x", x) || !readFiniteDouble(obj, "y", y))
    {
        return false;
    }
    outPoint = QPointF(x, y);
    return true;
}

void setError(QString* errorOut, const QString& message)
{
    if (errorOut != nullptr)
    {
        *errorOut = message;
    }
}

} // namespace

std::shared_ptr<Shape> ShapeFactory::create(ShapeType type)
{
    switch (type)
    {
    case ShapeType::Line:
        return std::make_shared<Line>();
    case ShapeType::Rectangle:
        return std::make_shared<Rectangle>();
    case ShapeType::Circle:
        return std::make_shared<Circle>();
    case ShapeType::Polygon:
        return std::make_shared<Polygon>();
    }
    return nullptr;
}

std::shared_ptr<Shape> ShapeFactory::createFromJson(const QJsonObject& obj, QString* errorOut)
{
    if (!obj.contains("type") || !obj["type"].isString())
    {
        setError(errorOut, "Missing or invalid 'type' field.");
        return nullptr;
    }

    ShapeType shapeType = ShapeType::Line;
    if (!shapeTypeFromString(obj["type"].toString(), shapeType))
    {
        setError(errorOut, "Unsupported shape type: " + obj["type"].toString());
        return nullptr;
    }

    if (!obj.contains("geometry") || !obj["geometry"].isObject())
    {
        setError(errorOut, "Missing or invalid 'geometry' object.");
        return nullptr;
    }

    const QJsonObject geom = obj["geometry"].toObject();
    std::shared_ptr<Shape> shape;

    switch (shapeType)
    {
    case ShapeType::Line:
    {
        double x1 = 0.0;
        double y1 = 0.0;
        double x2 = 0.0;
        double y2 = 0.0;
        if (!readFiniteDouble(geom, "x1", x1) || !readFiniteDouble(geom, "y1", y1) ||
            !readFiniteDouble(geom, "x2", x2) || !readFiniteDouble(geom, "y2", y2))
        {
            setError(errorOut, "Invalid Line geometry coordinates.");
            return nullptr;
        }
        shape = std::make_shared<Line>(QPointF(x1, y1), QPointF(x2, y2));
        break;
    }
    case ShapeType::Rectangle:
    {
        if (geom.contains("corners") && geom["corners"].isArray())
        {
            const QJsonArray arr = geom["corners"].toArray();
            if (arr.size() != 4)
            {
                setError(errorOut, "Rectangle 'corners' must contain exactly 4 points.");
                return nullptr;
            }
            std::array<QPointF, 4> corners;
            for (int i = 0; i < 4; ++i)
            {
                if (!arr[i].isObject() || !readPointObject(arr[i].toObject(), corners[static_cast<size_t>(i)]))
                {
                    setError(errorOut, "Invalid Rectangle corner point.");
                    return nullptr;
                }
            }
            shape = std::make_shared<Rectangle>(corners);
        }
        else
        {
            double x = 0.0;
            double y = 0.0;
            double w = 0.0;
            double h = 0.0;
            if (!readFiniteDouble(geom, "x", x) || !readFiniteDouble(geom, "y", y) ||
                !readFiniteDouble(geom, "width", w) || !readFiniteDouble(geom, "height", h))
            {
                setError(errorOut, "Invalid Rectangle geometry.");
                return nullptr;
            }
            shape = std::make_shared<Rectangle>(QPointF(x, y), QPointF(x + w, y + h));
        }
        break;
    }
    case ShapeType::Circle:
    {
        double cx = 0.0;
        double cy = 0.0;
        double radius = 0.0;
        if (!readFiniteDouble(geom, "cx", cx) || !readFiniteDouble(geom, "cy", cy) ||
            !readFiniteDouble(geom, "radius", radius) || radius < 0.0)
        {
            setError(errorOut, "Invalid Circle geometry.");
            return nullptr;
        }
        shape = std::make_shared<Circle>(QPointF(cx, cy), radius);
        break;
    }
    case ShapeType::Polygon:
    {
        if (!geom.contains("points") || !geom["points"].isArray())
        {
            setError(errorOut, "Missing Polygon 'points' array.");
            return nullptr;
        }
        const QJsonArray arr = geom["points"].toArray();
        if (arr.size() < 2 || arr.size() > kMaxPolygonPoints)
        {
            setError(errorOut, "Invalid Polygon point count.");
            return nullptr;
        }
        std::vector<QPointF> pts;
        pts.reserve(static_cast<size_t>(arr.size()));
        for (const QJsonValue& val : arr)
        {
            QPointF pt;
            if (!val.isObject() || !readPointObject(val.toObject(), pt))
            {
                setError(errorOut, "Invalid Polygon vertex.");
                return nullptr;
            }
            pts.push_back(pt);
        }
        const bool closed = geom.contains("closed") && geom["closed"].isBool()
                                ? geom["closed"].toBool()
                                : true;
        shape = std::make_shared<Polygon>(pts, closed);
        break;
    }
    }

    if (shape == nullptr)
    {
        setError(errorOut, "Failed to instantiate shape.");
        return nullptr;
    }

    if (obj.contains("id") && obj["id"].isString())
    {
        shape->setId(obj["id"].toString());
    }
    if (obj.contains("layer") && obj["layer"].isString() && !obj["layer"].toString().isEmpty())
    {
        shape->setLayer(obj["layer"].toString());
    }
    if (obj.contains("style") && obj["style"].isObject())
    {
        shape->setStyle(ShapeStyle::fromJson(obj["style"].toObject()));
    }

    return shape;
}

} // namespace Core
