#include "Commands/HistoryManager.h"

#include <utility>

namespace Commands
{

void HistoryManager::setOnChangedCallback(std::function<void()> callback)
{
    m_onChanged = std::move(callback);
}

void HistoryManager::executeCommand(std::unique_ptr<ICommand> command)
{
    if (command == nullptr)
    {
        return;
    }

    command->execute();
    m_undoStack.push_back(std::move(command));
    m_redoStack.clear();
    notifyChanged();
}

void HistoryManager::pushExecutedCommand(std::unique_ptr<ICommand> command)
{
    if (command == nullptr)
    {
        return;
    }

    m_undoStack.push_back(std::move(command));
    m_redoStack.clear();
    notifyChanged();
}

bool HistoryManager::undo()
{
    if (m_undoStack.empty())
    {
        return false;
    }

    std::unique_ptr<ICommand> cmd = std::move(m_undoStack.back());
    m_undoStack.pop_back();
    cmd->undo();
    m_redoStack.push_back(std::move(cmd));
    notifyChanged();
    return true;
}

bool HistoryManager::redo()
{
    if (m_redoStack.empty())
    {
        return false;
    }

    std::unique_ptr<ICommand> cmd = std::move(m_redoStack.back());
    m_redoStack.pop_back();
    cmd->execute();
    m_undoStack.push_back(std::move(cmd));
    notifyChanged();
    return true;
}

QString HistoryManager::nextUndoDescription() const
{
    return m_undoStack.empty() ? QString() : m_undoStack.back()->description();
}

QString HistoryManager::nextRedoDescription() const
{
    return m_redoStack.empty() ? QString() : m_redoStack.back()->description();
}

void HistoryManager::clear()
{
    if (m_undoStack.empty() && m_redoStack.empty())
    {
        return;
    }
    m_undoStack.clear();
    m_redoStack.clear();
    notifyChanged();
}

void HistoryManager::notifyChanged() const
{
    if (m_onChanged)
    {
        m_onChanged();
    }
}

} // namespace Commands
