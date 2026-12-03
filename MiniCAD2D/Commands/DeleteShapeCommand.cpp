#include "Commands/DeleteShapeCommand.h"

#include <utility>

namespace Commands
{

DeleteShapeCommand::DeleteShapeCommand(Core::Document& document,
                                       std::vector<std::shared_ptr<Core::Shape>> shapes)
    : m_document(document)
    , m_shapes(std::move(shapes))
{
}

void DeleteShapeCommand::execute()
{
    for (const std::shared_ptr<Core::Shape>& shape : m_shapes)
    {
        if (shape != nullptr)
        {
            m_document.removeShape(shape->id());
        }
    }
}

void DeleteShapeCommand::undo()
{
    for (const std::shared_ptr<Core::Shape>& shape : m_shapes)
    {
        if (shape != nullptr && m_document.findShape(shape->id()) == nullptr)
        {
            m_document.addShape(shape);
        }
    }
}

QString DeleteShapeCommand::description() const
{
    return QString("Delete %1 shape(s)").arg(m_shapes.size());
}

} // namespace Commands
