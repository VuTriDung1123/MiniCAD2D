#pragma once

#include "Commands/ICommand.h"

#include <QString>
#include <cstddef>
#include <functional>
#include <memory>
#include <vector>

namespace Commands
{

class HistoryManager
{
public:
    void setOnChangedCallback(std::function<void()> callback);

    void executeCommand(std::unique_ptr<ICommand> command);
    void pushExecutedCommand(std::unique_ptr<ICommand> command);

    bool undo();
    bool redo();

    bool canUndo() const { return !m_undoStack.empty(); }
    bool canRedo() const { return !m_redoStack.empty(); }
    size_t undoCount() const { return m_undoStack.size(); }
    size_t redoCount() const { return m_redoStack.size(); }

    QString nextUndoDescription() const;
    QString nextRedoDescription() const;

    void clear();

private:
    void notifyChanged() const;

    std::vector<std::unique_ptr<ICommand>> m_undoStack;
    std::vector<std::unique_ptr<ICommand>> m_redoStack;
    std::function<void()> m_onChanged;
};

} // namespace Commands
