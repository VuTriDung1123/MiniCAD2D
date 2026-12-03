#include "Commands/TransformShapeCommand.h"

#include <utility>

namespace Commands
{

TransformShapeCommand::TransformShapeCommand(Core::Document& document,
                                             std::vector<Entry> entries,
                                             QString label)
    : m_document(document)
    , m_entries(std::move(entries))
    , m_label(std::move(label))
{
}

std::unique_ptr<TransformShapeCommand> TransformShapeCommand::fromMatrix(
    Core::Document& document,
    const std::vector<std::shared_ptr<Core::Shape>>& shapes,
    const Core::Matrix3x3& matrix,
    const QString& label)
{
    std::vector<Entry> entries;
    entries.reserve(shapes.size());

    for (const std::shared_ptr<Core::Shape>& shape : shapes)
    {
        if (shape == nullptr)
        {
            continue;
        }
        Entry e;
        e.target = shape;
        e.beforeState = shape->clone();
        e.afterState = shape->clone();
        e.afterState->transform(matrix);
        entries.push_back(std::move(e));
    }

    return std::make_unique<TransformShapeCommand>(document, std::move(entries), label);
}

void TransformShapeCommand::execute()
{
    for (const Entry& entry : m_entries)
    {
        if (entry.target != nullptr && entry.afterState != nullptr)
        {
            entry.target->copyGeometryFrom(*entry.afterState);
        }
    }
    if (!m_entries.empty())
    {
        m_document.setDirty(true);
    }
}

void TransformShapeCommand::undo()
{
    for (const Entry& entry : m_entries)
    {
        if (entry.target != nullptr && entry.beforeState != nullptr)
        {
            entry.target->copyGeometryFrom(*entry.beforeState);
        }
    }
    if (!m_entries.empty())
    {
        m_document.setDirty(true);
    }
}

} // namespace Commands
