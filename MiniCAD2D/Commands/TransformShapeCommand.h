#pragma once

#include "Commands/ICommand.h"
#include "Core/Document.h"
#include "Core/Matrix3x3.h"
#include "Core/Shape.h"

#include <QString>
#include <memory>
#include <vector>

namespace Commands
{

class TransformShapeCommand : public ICommand
{
public:
    struct Entry
    {
        std::shared_ptr<Core::Shape> target;
        std::shared_ptr<Core::Shape> beforeState;
        std::shared_ptr<Core::Shape> afterState;
    };

    TransformShapeCommand(Core::Document& document,
                          std::vector<Entry> entries,
                          QString label = "Transform");

    static std::unique_ptr<TransformShapeCommand> fromMatrix(
        Core::Document& document,
        const std::vector<std::shared_ptr<Core::Shape>>& shapes,
        const Core::Matrix3x3& matrix,
        const QString& label = "Transform");

    void execute() override;
    void undo() override;
    QString description() const override { return m_label; }

private:
    Core::Document& m_document;
    std::vector<Entry> m_entries;
    QString m_label;
};

} // namespace Commands
