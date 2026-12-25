#include "edit/RomNameEdits.h"

#include <stdexcept>
#include <utility>

#include "import/FrameDumpImport.h"

namespace colorizing::edit {

RomNameCommand::RomNameCommand(std::string before, std::string after)
    : m_before(std::move(before)),
      m_after(std::move(after))
{
}

void RomNameCommand::apply(document::ProjectDocument& document) const
{
    document.setRomName(m_after);
}

void RomNameCommand::revert(document::ProjectDocument& document) const
{
    document.setRomName(m_before);
}

EditTarget RomNameCommand::target() const
{
    return EditTarget{EditKind::ProjectStructure, 0, render::Resolution::Sd, {}};
}

std::vector<RecordReference> RomNameCommand::recordReferences() const
{
    return {};
}

std::unique_ptr<RomNameCommand> setRomName(document::ProjectDocument& document, std::string name)
{
    if (name == document.romName()) {
        return nullptr;
    }
    if (const std::string problem = importing::romNameProblem(name); !problem.empty()) {
        throw std::invalid_argument(problem);
    }
    auto command = std::make_unique<RomNameCommand>(document.romName(), std::move(name));
    command->apply(document);
    return command;
}

}  // namespace colorizing::edit
