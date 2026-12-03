#pragma once

#include "Commands/ICommand.h"
#include "Core/Document.h"
#include "Core/Shape.h"

#include <QString>
#include <memory>
#include <vector>

namespace Commands
{

class ModifyStyleCommand : public ICommand
{
public:
    struct Entry
    {
        std::shared_ptr<Core::Shape> target;
        Core::ShapeStyle oldStyle;
        Core::ShapeStyle newStyle;
        QString oldLayer;
        QString newLayer;
    };

    ModifyStyleCommand(Core::Document& document,
                       std::vector<Entry> entries,
                       QString label = "Modify Style");

    void execute() override;
    void undo() override;
    QString description() const override { return m_label; }

private:
    Core::Document& m_document;
    std::vector<Entry> m_entries;
    QString m_label;
};

} // namespace Commands
