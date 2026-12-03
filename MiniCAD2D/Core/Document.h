#pragma once

#include "Core/Layer.h"
#include "Core/Shape.h"

#include <QString>
#include <cstdint>
#include <memory>
#include <vector>

namespace Core
{

class Document
{
public:
    Document();

    void clear();

    const QString& name() const { return m_name; }
    void setName(const QString& name) { m_name = name; }

    const QString& filePath() const { return m_filePath; }
    void setFilePath(const QString& path) { m_filePath = path; }

    bool isDirty() const { return m_dirty; }
    void setDirty(bool dirty) { m_dirty = dirty; }

    // Shape management (owns shapes via std::shared_ptr)
    QString generateNextShapeId();
    void addShape(const std::shared_ptr<Shape>& shape);
    bool removeShape(const QString& id);
    std::shared_ptr<Shape> findShape(const QString& id) const;
    const std::vector<std::shared_ptr<Shape>>& shapes() const { return m_shapes; }

    // Layer management
    const std::vector<Layer>& layers() const { return m_layers; }
    bool addLayer(const Layer& layer);
    bool removeLayer(const QString& name);
    bool setLayerVisible(const QString& name, bool visible);
    bool setLayerLocked(const QString& name, bool locked);
    bool setLayerColor(const QString& name, const QColor& color);
    Layer* findLayer(const QString& name);
    const Layer* findLayer(const QString& name) const;
    bool isLayerVisible(const QString& name) const;
    bool isLayerLocked(const QString& name) const;

    const QString& activeLayerName() const { return m_activeLayerName; }
    void setActiveLayerName(const QString& name);

private:
    void ensureDefaultLayer();

    QString m_name = "Drawing_1";
    QString m_filePath;
    bool m_dirty = false;

    std::vector<Layer> m_layers;
    QString m_activeLayerName = "0";

    std::vector<std::shared_ptr<Shape>> m_shapes;
    uint64_t m_nextShapeSeq = 1;
};

} // namespace Core
