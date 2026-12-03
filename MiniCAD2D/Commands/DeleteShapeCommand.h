#pragma once

#include "Commands/ICommand.h"
#include "Core/Document.h"
#include "Core/Shape.h"

#include <memory>
#include <vector>

namespace Commands
{

class DeleteShapeCommand : public ICommand
{
public:
    DeleteShapeCommand(Core::Document& document, std::vector<std::shared_ptr<Core::Shape>> shapes);

    void execute() override;
    void undo() override;
    QString description() const override;

private:
    Core::Document& m_document;
    std::vector<std::shared_ptr<Core::Shape>> m_shapes;
};

} // namespace Commands
