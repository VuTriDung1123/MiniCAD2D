#include "Commands/AddShapeCommand.h"

#include <utility>

namespace Commands
{

AddShapeCommand::AddShapeCommand(Core::Document& document, std::shared_ptr<Core::Shape> shape)
    : m_document(document)
    , m_shape(std::move(shape))
{
}

void AddShapeCommand::execute()
{
    if (m_shape != nullptr && m_document.findShape(m_shape->id()) == nullptr)
    {
        m_document.addShape(m_shape);
    }
}

void AddShapeCommand::undo()
{
    if (m_shape != nullptr)
    {
        m_document.removeShape(m_shape->id());
    }
}

QString AddShapeCommand::description() const
{
    return m_shape != nullptr ? QString("Add %1").arg(m_shape->typeName()) : "Add Shape";
}

} // namespace Commands
