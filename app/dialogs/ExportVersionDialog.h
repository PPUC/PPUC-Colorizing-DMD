#pragma once

#include <QCoreApplication>
#include <QDialog>
#include <QString>

#include "edit/ExportVersion.h"

class QLabel;
class QLineEdit;

namespace colorizing::app {

// Asks for the version of an exported .cROMc, with the one the editor suggests filled in and
// what it goes by (edit::suggestedExportVersion()).
class ExportVersionDialog final : public QDialog {
    Q_DECLARE_TR_FUNCTIONS(ExportVersionDialog)

public:
    // previous: the version of the last export, empty for none. timeMs: the time spent on the
    // project, for the author to read.
    ExportVersionDialog(const edit::ExportState& state,
                        const std::string& previous,
                        uint64_t timeMs,
                        QWidget* parent = nullptr);

    // Empty for an export that names none.
    [[nodiscard]] std::string version() const;

private:
    QLineEdit* m_version = nullptr;
};

}  // namespace colorizing::app
