#pragma once

#include <QString>

namespace Commands
{

class ICommand
{
public:
    virtual ~ICommand() = default;

    virtual void execute() = 0;
    virtual void undo() = 0;
    virtual QString description() const = 0;
};

} // namespace Commands
