#pragma once

#include "Commands/ICommand.h"
#include "Core/Document.h"
#include "Core/Shape.h"

#include <memory>

namespace Commands
{

class AddShapeCommand : public ICommand
{
public:
    AddShapeCommand(Core::Document& document, std::shared_ptr<Core::Shape> shape);

    void execute() override;
    void undo() override;
    QString description() const override;

private:
    Core::Document& m_document;
    std::shared_ptr<Core::Shape> m_shape;
};

} // namespace Commands
