#pragma once

#include <QCoreApplication>
#include <QWidget>

#include <cstdint>
#include <array>
#include <functional>
#include <string>

#include "document/ProjectLicense.h"
#include "document/SpeakerLights.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;

namespace colorizing::document {
class ProjectDocument;
}

namespace colorizing::app {

class LightActionEditor;

// The settings of the whole colorization that libserum takes from it: its ROM name, its scaling
// settings
// (document::ColorizationSettings), whether the exported cROMc is signed, the speaker lights'
// defaults and the license, as
// ProjectSettingsDialog shows them. It shows them and reports a change.
class ProjectSettingsPanel final : public QWidget {
    Q_DECLARE_TR_FUNCTIONS(ProjectSettingsPanel)

public:
    explicit ProjectSettingsPanel(QWidget* parent = nullptr);

    // nullptr without a project.
    void setProject(const document::ProjectDocument* document);

    // Whether the ROM name can be used changed.
    std::function<void()> onRomNameChanged;
    // The ROM name as typed, and what is wrong with it: empty for one that can be used, and for
    // the project's own.
    [[nodiscard]] std::string romName() const;
    [[nodiscard]] std::string romNameProblem() const;
    [[nodiscard]] QLineEdit* romNameEdit() const { return m_romNameEdit; }
    std::function<void(uint8_t scalingAlgorithm, uint8_t shadowOffset)> onScalingChanged;
    // The values chosen.
    [[nodiscard]] uint8_t scalingAlgorithm() const;
    [[nodiscard]] uint8_t shadowOffset() const;
    // The speaker lights' defaults as chosen (LightActionKind::Unchanged: off).
    [[nodiscard]] document::LightActions lightDefaults() const;
    [[nodiscard]] LightActionEditor* lightDefault(std::size_t channel) const
    {
        return m_lightDefaults[channel];
    }
    // Whether the ambient lighting takes the HD pictures' colors, as chosen
    // (SpeakerLightSettings::ambientFromHd).
    [[nodiscard]] bool ambientFromHd() const;
    [[nodiscard]] QCheckBox* ambientFromHdCheckBox() const { return m_ambientFromHdCheckBox; }
    // Whether the exported cROMc is signed (ColorizationSettings::signCromc).
    [[nodiscard]] bool signCromc() const;
    [[nodiscard]] QCheckBox* signCromcCheckBox() const { return m_signCheckBox; }
    // The license as chosen.
    [[nodiscard]] document::ProjectLicense license() const;
    [[nodiscard]] QComboBox* licenseComboBox() const { return m_licenseComboBox; }
    [[nodiscard]] QPlainTextEdit* licenseTextEdit() const { return m_licenseTextEdit; }
    [[nodiscard]] QLineEdit* attributionEdit() const { return m_attributionEdit; }
    [[nodiscard]] QLineEdit* licenseUrlEdit() const { return m_licenseUrlEdit; }
    [[nodiscard]] QLineEdit* contactEdit() const { return m_contactEdit; }
    [[nodiscard]] QLabel* licenseLabel() const { return m_licenseLabel; }
    [[nodiscard]] QCheckBox* commercialCheckBox() const { return m_commercialCheckBox; }
    [[nodiscard]] QCheckBox* ppucCommercialCheckBox() const { return m_ppucCommercialCheckBox; }
    [[nodiscard]] QCheckBox* ppucOnlyCheckBox() const { return m_ppucOnlyCheckBox; }
    // The license box's entry for Creative Commons (CC BY-ND or BY-NC-ND, after
    // commercialCheckBox()).
    static constexpr int kCreativeCommonsChoice = 100;

private:
    void updateLicenseLabel();
    void updateRomNameProblem();
    void fitWindow();

    const document::ProjectDocument* m_document = nullptr;
    QLineEdit* m_romNameEdit = nullptr;
    QLabel* m_romNameProblemLabel = nullptr;
    QComboBox* m_scalingComboBox = nullptr;
    std::array<LightActionEditor*, document::kLightChannels> m_lightDefaults{};
    QCheckBox* m_ambientFromHdCheckBox = nullptr;
    QComboBox* m_shadowComboBox = nullptr;
    QCheckBox* m_signCheckBox = nullptr;
    // The license and the signature are fixed (ProjectLicense::fixed).
    bool m_termsFixed = false;
    QComboBox* m_licenseComboBox = nullptr;
    QCheckBox* m_commercialCheckBox = nullptr;
    QCheckBox* m_ppucCommercialCheckBox = nullptr;
    QCheckBox* m_ppucOnlyCheckBox = nullptr;
    QLabel* m_licenseLabel = nullptr;
    QPlainTextEdit* m_licenseTextEdit = nullptr;
    QLineEdit* m_attributionEdit = nullptr;
    QLineEdit* m_licenseUrlEdit = nullptr;
    QLineEdit* m_contactEdit = nullptr;
    bool m_filling = false;
};

}  // namespace colorizing::app
