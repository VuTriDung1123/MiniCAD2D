#include "Core/Layer.h"

namespace Core
{

QJsonObject Layer::toJson() const
{
    QJsonObject obj;
    obj["name"] = name;
    obj["color"] = color.name(QColor::HexRgb).toUpper();
    obj["visible"] = visible;
    obj["locked"] = locked;
    return obj;
}

Layer Layer::fromJson(const QJsonObject& obj)
{
    Layer layer;
    if (obj.contains("name") && obj["name"].isString() && !obj["name"].toString().trimmed().isEmpty())
    {
        layer.name = obj["name"].toString().trimmed();
    }
    if (obj.contains("color") && obj["color"].isString())
    {
        const QColor parsed(obj["color"].toString());
        if (parsed.isValid())
        {
            layer.color = parsed;
        }
    }
    if (obj.contains("visible") && obj["visible"].isBool())
    {
        layer.visible = obj["visible"].toBool();
    }
    if (obj.contains("locked") && obj["locked"].isBool())
    {
        layer.locked = obj["locked"].toBool();
    }
    return layer;
}

} // namespace Core
