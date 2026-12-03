#include "Core/Document.h"

#include <algorithm>

namespace Core
{

Document::Document()
{
    ensureDefaultLayer();
}

void Document::clear()
{
    m_shapes.clear();
    m_layers.clear();
    m_name = "Drawing_1";
    m_filePath.clear();
    m_dirty = false;
    m_nextShapeSeq = 1;
    m_activeLayerName = "0";
    ensureDefaultLayer();
}

QString Document::generateNextShapeId()
{
    while (true)
    {
        const QString candidate = QString("shp_%1").arg(m_nextShapeSeq++, 3, 10, QChar('0'));
        if (findShape(candidate) == nullptr)
        {
            return candidate;
        }
    }
}

void Document::addShape(const std::shared_ptr<Shape>& shape)
{
    if (shape == nullptr)
    {
        return;
    }
    if (shape->id().isEmpty())
    {
        shape->setId(generateNextShapeId());
    }
    if (shape->layer().isEmpty())
    {
        shape->setLayer(m_activeLayerName);
    }
    else if (findLayer(shape->layer()) == nullptr)
    {
        Layer autoLayer;
        autoLayer.name = shape->layer();
        m_layers.push_back(autoLayer);
    }

    m_shapes.push_back(shape);
    m_dirty = true;
}

bool Document::removeShape(const QString& id)
{
    auto it = std::find_if(m_shapes.begin(), m_shapes.end(), [&id](const std::shared_ptr<Shape>& s) {
        return s != nullptr && s->id() == id;
    });
    if (it == m_shapes.end())
    {
        return false;
    }
    m_shapes.erase(it);
    m_dirty = true;
    return true;
}

std::shared_ptr<Shape> Document::findShape(const QString& id) const
{
    auto it = std::find_if(m_shapes.begin(), m_shapes.end(), [&id](const std::shared_ptr<Shape>& s) {
        return s != nullptr && s->id() == id;
    });
    return it != m_shapes.end() ? *it : nullptr;
}

bool Document::addLayer(const Layer& layer)
{
    if (layer.name.trimmed().isEmpty() || findLayer(layer.name) != nullptr)
    {
        return false;
    }
    m_layers.push_back(layer);
    m_dirty = true;
    return true;
}

bool Document::removeLayer(const QString& name)
{
    // Never remove default layer "0"
    if (name == "0")
    {
        return false;
    }

    auto it = std::find_if(m_layers.begin(), m_layers.end(), [&name](const Layer& l) {
        return l.name == name;
    });
    if (it == m_layers.end())
    {
        return false;
    }

    // Reassign any shapes on the removed layer to default layer "0"
    for (const std::shared_ptr<Shape>& shape : m_shapes)
    {
        if (shape != nullptr && shape->layer() == name)
        {
            shape->setLayer("0");
        }
    }

    m_layers.erase(it);
    if (m_activeLayerName == name)
    {
        m_activeLayerName = "0";
    }
    m_dirty = true;
    return true;
}

bool Document::setLayerVisible(const QString& name, bool visible)
{
    Layer* layer = findLayer(name);
    if (layer == nullptr)
    {
        return false;
    }
    layer->visible = visible;
    m_dirty = true;
    return true;
}

bool Document::setLayerLocked(const QString& name, bool locked)
{
    Layer* layer = findLayer(name);
    if (layer == nullptr)
    {
        return false;
    }
    layer->locked = locked;
    m_dirty = true;
    return true;
}

bool Document::setLayerColor(const QString& name, const QColor& color)
{
    Layer* layer = findLayer(name);
    if (layer == nullptr || !color.isValid())
    {
        return false;
    }
    layer->color = color;
    m_dirty = true;
    return true;
}

Layer* Document::findLayer(const QString& name)
{
    auto it = std::find_if(m_layers.begin(), m_layers.end(), [&name](const Layer& l) {
        return l.name == name;
    });
    return it != m_layers.end() ? &(*it) : nullptr;
}

const Layer* Document::findLayer(const QString& name) const
{
    auto it = std::find_if(m_layers.begin(), m_layers.end(), [&name](const Layer& l) {
        return l.name == name;
    });
    return it != m_layers.end() ? &(*it) : nullptr;
}

bool Document::isLayerVisible(const QString& name) const
{
    const Layer* layer = findLayer(name);
    return layer == nullptr || layer->visible;
}

bool Document::isLayerLocked(const QString& name) const
{
    const Layer* layer = findLayer(name);
    return layer != nullptr && layer->locked;
}

void Document::setActiveLayerName(const QString& name)
{
    if (findLayer(name) != nullptr)
    {
        m_activeLayerName = name;
    }
}

void Document::ensureDefaultLayer()
{
    if (findLayer("0") == nullptr)
    {
        Layer defaultLayer;
        defaultLayer.name = "0";
        defaultLayer.color = QColor("#FFFFFF");
        defaultLayer.visible = true;
        defaultLayer.locked = false;
        m_layers.push_back(defaultLayer);
    }
}

} // namespace Core
