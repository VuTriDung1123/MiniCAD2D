#pragma once

#include "Core/Shape.h"

#include <QJsonObject>
#include <QString>
#include <memory>

namespace Core
{

class ShapeFactory
{
public:
    static constexpr int kMaxPolygonPoints = 100000;

    static std::shared_ptr<Shape> create(ShapeType type);
    static std::shared_ptr<Shape> createFromJson(const QJsonObject& obj, QString* errorOut = nullptr);
};

} // namespace Core
