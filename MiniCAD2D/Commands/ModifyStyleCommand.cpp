#include "Commands/ModifyStyleCommand.h"

#include <utility>

namespace Commands
{

ModifyStyleCommand::ModifyStyleCommand(Core::Document& document,
                                       std::vector<Entry> entries,
                                       QString label)
    : m_document(document)
    , m_entries(std::move(entries))
    , m_label(std::move(label))
{
}

void ModifyStyleCommand::execute()
{
    for (const Entry& entry : m_entries)
    {
        if (entry.target != nullptr)
        {
            entry.target->setStyle(entry.newStyle);
            if (!entry.newLayer.isEmpty())
            {
                entry.target->setLayer(entry.newLayer);
            }
        }
    }
    if (!m_entries.empty())
    {
        m_document.setDirty(true);
    }
}

void ModifyStyleCommand::undo()
{
    for (const Entry& entry : m_entries)
    {
        if (entry.target != nullptr)
        {
            entry.target->setStyle(entry.oldStyle);
            if (!entry.oldLayer.isEmpty())
            {
                entry.target->setLayer(entry.oldLayer);
            }
        }
    }
    if (!m_entries.empty())
    {
        m_document.setDirty(true);
    }
}

} // namespace Commands
