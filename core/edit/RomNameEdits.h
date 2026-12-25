#pragma once

#include <memory>
#include <string>

#include "document/ProjectDocument.h"
#include "edit/EditCommand.h"

namespace colorizing::edit {

// The project's ROM name (ProjectDocument::romName()). One step in the structure history.
class RomNameCommand final : public EditCommand {
public:
    RomNameCommand(std::string before, std::string after);

    void apply(document::ProjectDocument& document) const override;
    void revert(document::ProjectDocument& document) const override;
    [[nodiscard]] EditTarget target() const override;
    [[nodiscard]] std::vector<RecordReference> recordReferences() const override;

private:
    std::string m_before;
    std::string m_after;
};

// Sets the ROM name and returns the command, already applied; nullptr when nothing changes.
// std::invalid_argument for a name importing::romNameProblem() objects to, the document left
// as it was.
[[nodiscard]] std::unique_ptr<RomNameCommand> setRomName(document::ProjectDocument& document,
                                                         std::string name);

}  // namespace colorizing::edit
