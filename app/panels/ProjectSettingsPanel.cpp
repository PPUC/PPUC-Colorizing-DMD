#include "panels/ProjectSettingsPanel.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QStringList>
#include <QTimer>

#include <algorithm>

#include "PlaneLabels.h"
#include "document/ProjectDocument.h"
#include "import/FrameDumpImport.h"
#include "panels/FrameLightsPanel.h"
#include "panels/InspectorForm.h"

namespace colorizing::app {

ProjectSettingsPanel::ProjectSettingsPanel(QWidget* parent)
    : QWidget(parent)
{
    m_romNameEdit = new QLineEdit(this);
    m_romNameEdit->setMaxLength(static_cast<int>(importing::kMaxRomNameLength));
    m_romNameEdit->setToolTip(
        tr("The ROM name written into the .cROMc, which libserum reports, and the name proposed "
           "for the exported file. The project's file or folder keeps its name."));
    m_romNameProblemLabel = new QLabel(this);
    m_romNameProblemLabel->setWordWrap(true);
    m_scalingComboBox = new QComboBox(this);
    m_scalingComboBox->addItem(tr("Scale2x"), document::kScalingScale2x);
    m_scalingComboBox->addItem(tr("Line doubling"), document::kScalingLineDoubling);
    m_scalingComboBox->setToolTip(
        tr("How libserum makes the 256x64 picture of a frame that has none"));
    m_shadowComboBox = new QComboBox(this);
    m_shadowComboBox->addItem(tr("1 pixel (native)"), document::kShadowOffsetNative);
    m_shadowComboBox->addItem(tr("2 pixels (proportional)"),
                              document::kShadowOffsetProportional);
    m_shadowComboBox->setToolTip(tr("How far a dynamic shadow falls on the 256x64 plane"));
    // The licenses the editor offers: none lets others change the colorization. Creative
    // Commons is one entry, its kind follows from the building blocks below it.
    m_licenseComboBox = new QComboBox(this);
    m_licenseComboBox->addItem(tr("Not chosen"),
                               static_cast<int>(document::LicenseKind::Unspecified));
    m_licenseComboBox->addItem(tr("All rights reserved"),
                               static_cast<int>(document::LicenseKind::AllRightsReserved));
    m_licenseComboBox->addItem(tr("Creative Commons, no changes"), kCreativeCommonsChoice);
    m_licenseComboBox->addItem(
        tr("PPUC Colorization License"),
        static_cast<int>(document::LicenseKind::PpucColorization));
    m_licenseComboBox->addItem(tr("Custom"), static_cast<int>(document::LicenseKind::Custom));
    m_licenseComboBox->setToolTip(
        tr("What others may do with the colorization: share it, use it commercially, on which "
           "displays. Nobody may change it. Saved with the project and written into the "
           ".cROMc."));
    // Short texts, as a check box does not wrap; the label below says what they mean.
    m_commercialCheckBox = new QCheckBox(tr("Allow commercial use"), this);
    m_commercialCheckBox->setToolTip(tr("CC BY-ND instead of CC BY-NC-ND"));
    m_ppucCommercialCheckBox = new QCheckBox(tr("Commercial use with a PPUC/DMD"), this);
    m_ppucCommercialCheckBox->setToolTip(
        tr("An additional permission (CC+): commercial use on a real pinball machine only with "
           "a PPUC/DMD, one of the devices listed at ppuc.org or ppucdmd.org; not with devices "
           "that are not listed there, for example PIN2DMD or PIN2DMD MMI."));
    m_ppucOnlyCheckBox = new QCheckBox(tr("Real pinball machines: PPUC/DMD only"), this);
    m_ppucOnlyCheckBox->setToolTip(
        tr("On a real pinball machine only with a PPUC/DMD; not with devices that are not "
           "listed at ppuc.org or ppucdmd.org, for example PIN2DMD or PIN2DMD MMI. Virtual "
           "pinball is not affected."));
    for (QCheckBox* box : {m_commercialCheckBox, m_ppucCommercialCheckBox, m_ppucOnlyCheckBox}) {
        connect(box, &QCheckBox::toggled, this, [this](bool) { updateLicenseLabel(); });
    }
    m_licenseLabel = new QLabel(this);
    m_licenseLabel->setWordWrap(true);
    m_licenseLabel->setOpenExternalLinks(true);
    m_licenseLabel->setTextFormat(Qt::RichText);
    m_licenseTextEdit = new QPlainTextEdit(this);
    m_licenseTextEdit->setPlaceholderText(tr("The terms of the license"));
    m_licenseTextEdit->setTabChangesFocus(true);
    m_licenseTextEdit->setFixedHeight(m_licenseTextEdit->fontMetrics().lineSpacing() * 5);
    m_attributionEdit = new QLineEdit(this);
    m_attributionEdit->setPlaceholderText(tr("For example the authors' names"));
    m_attributionEdit->setToolTip(tr("Who is to be named when the colorization is used"));
    m_licenseUrlEdit = new QLineEdit(this);
    m_licenseUrlEdit->setPlaceholderText(QStringLiteral("https://..."));
    m_licenseUrlEdit->setToolTip(tr("Where the colorization or its license can be found"));
    m_contactEdit = new QLineEdit(this);
    m_contactEdit->setPlaceholderText(tr("For example an e-mail address or a Discord name"));
    m_contactEdit->setToolTip(
        tr("How to reach you about the colorization; the exported .cROMc names it"));
    // The boxes can be narrower than their longest entry, see makeInspectorForm().
    for (QComboBox* box : {m_scalingComboBox, m_shadowComboBox, m_licenseComboBox}) {
        box->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        box->setMinimumContentsLength(8);
    }
    QFormLayout* layout = makeInspectorForm(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addRow(tr("ROM name"), m_romNameEdit);
    layout->addRow(m_romNameProblemLabel);
    layout->addRow(tr("Upscaling"), m_scalingComboBox);
    layout->addRow(tr("Upscaled shadow offset"), m_shadowComboBox);
    m_signCheckBox = new QCheckBox(tr("Sign the exported .cROMc"), this);
    m_signCheckBox->setToolTip(
        tr("Signs the .cROMc with your signing key (Settings, Signing), so that libserum shows "
           "players the signing notice when someone changes the file"));
    layout->addRow(QString(), m_signCheckBox);
    for (std::size_t channel = 0; channel < m_lightDefaults.size(); ++channel) {
        m_lightDefaults[channel] = new LightActionEditor(true, this);
        m_lightDefaults[channel]->setToolTip(
            tr("What speaker light channel %1 shows while no frame has started anything, and "
               "after an effect with a duration")
                .arg(channel + 1));
        layout->addRow(tr("Speaker light %1").arg(channel + 1), m_lightDefaults[channel]);
    }
    m_ambientFromHdCheckBox = new QCheckBox(tr("Ambient lighting from the HD picture"), this);
    m_ambientFromHdCheckBox->setToolTip(
        tr("The ambient lighting takes the colors of a frame's HD picture instead of its SD "
           "picture. A frame without HD, or with a background without HD, keeps those of the "
           "SD picture."));
    layout->addRow(QString(), m_ambientFromHdCheckBox);
    layout->addRow(tr("License"), m_licenseComboBox);
    layout->addRow(QString(), m_commercialCheckBox);
    layout->addRow(QString(), m_ppucCommercialCheckBox);
    layout->addRow(QString(), m_ppucOnlyCheckBox);
    layout->addRow(m_licenseLabel);
    layout->addRow(m_licenseTextEdit);
    layout->addRow(tr("Attribution"), m_attributionEdit);
    layout->addRow(tr("Link"), m_licenseUrlEdit);
    layout->addRow(tr("Contact"), m_contactEdit);

    connect(m_romNameEdit, &QLineEdit::textChanged, this, [this]() { updateRomNameProblem(); });
    const auto changed = [this](int) {
        if (!m_filling && onScalingChanged) {
            onScalingChanged(static_cast<uint8_t>(m_scalingComboBox->currentData().toInt()),
                             static_cast<uint8_t>(m_shadowComboBox->currentData().toInt()));
        }
    };
    connect(m_scalingComboBox,
            static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this,
            changed);
    connect(m_shadowComboBox,
            static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this,
            changed);
    connect(m_licenseComboBox,
            static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this,
            [this](int) { updateLicenseLabel(); });
    setProject(nullptr);
}

void ProjectSettingsPanel::setProject(const document::ProjectDocument* document)
{
    const document::ColorizationSettings settings =
        document ? document->colorizationSettings().value_or(document::ColorizationSettings{})
                 : document::ColorizationSettings{};
    m_document = document;
    m_romNameEdit->setText(document ? QString::fromStdString(document->romName()) : QString());
    m_romNameEdit->setEnabled(document != nullptr);
    updateRomNameProblem();
    m_filling = true;
    m_scalingComboBox->setCurrentIndex(
        std::max(0, m_scalingComboBox->findData(settings.scalingAlgorithm)));
    m_shadowComboBox->setCurrentIndex(
        std::max(0, m_shadowComboBox->findData(settings.shadowOffset)));
    m_signCheckBox->setChecked(settings.signCromc);
    m_termsFixed = document && document->license().fixed;
    m_signCheckBox->setEnabled(document && !m_termsFixed);
    m_filling = false;
    for (std::size_t channel = 0; channel < m_lightDefaults.size(); ++channel) {
        m_lightDefaults[channel]->setEffects(document ? document->speakerLights()
                                                      : document::SpeakerLightSettings{});
        m_lightDefaults[channel]->setAction(document ? document->speakerLights().defaults[channel]
                                                     : document::LightAction{});
        m_lightDefaults[channel]->setEnabled(document != nullptr);
    }
    m_ambientFromHdCheckBox->setChecked(document && document->speakerLights().ambientFromHd);
    // A project of one plane has no other picture to choose.
    m_ambientFromHdCheckBox->setVisible(hasHdAsExtraResolution(document));
    m_ambientFromHdCheckBox->setEnabled(document != nullptr);
    const document::ProjectLicense license =
        document ? document->license() : document::ProjectLicense{};
    m_filling = true;
    // A kind that lets others change the colorization is no longer offered; a project that
    // has one shows it until another is chosen.
    for (int i = m_licenseComboBox->count() - 1; i >= 0; --i) {
        if (document::licenseAllowsChanges(
                static_cast<document::LicenseKind>(m_licenseComboBox->itemData(i).toInt()))) {
            m_licenseComboBox->removeItem(i);
        }
    }
    if (document::licenseAllowsChanges(license.kind)) {
        m_licenseComboBox->addItem(
            tr("%1 (allows changes, no longer offered)")
                .arg(QString::fromStdString(document::licenseShortName(license.kind))),
            static_cast<int>(license.kind));
    }
    const bool creativeCommons = license.kind == document::LicenseKind::CcByNd ||
                                 license.kind == document::LicenseKind::CcByNcNd;
    m_licenseComboBox->setCurrentIndex(std::max(
        0, m_licenseComboBox->findData(creativeCommons ? kCreativeCommonsChoice
                                                       : static_cast<int>(license.kind))));
    m_commercialCheckBox->setChecked(license.kind == document::LicenseKind::CcByNd);
    const bool ppuc = license.kind == document::LicenseKind::PpucColorization;
    m_ppucCommercialCheckBox->setChecked(license.commercialWithPpucDmd && !ppuc);
    // An earlier PPUC license's commercial choice restricted real machines as well.
    m_ppucOnlyCheckBox->setChecked(license.realMachinesOnlyPpucDmd ||
                                   (license.commercialWithPpucDmd && ppuc));
    m_filling = false;
    m_licenseTextEdit->setPlainText(QString::fromStdString(license.customText));
    m_attributionEdit->setText(QString::fromStdString(license.attribution));
    m_licenseUrlEdit->setText(QString::fromStdString(license.url));
    m_contactEdit->setText(QString::fromStdString(license.contact));
    updateLicenseLabel();
    for (QWidget* widget : std::initializer_list<QWidget*>{
             m_licenseComboBox, m_licenseTextEdit, m_attributionEdit, m_licenseUrlEdit,
             m_contactEdit,
             m_commercialCheckBox, m_ppucCommercialCheckBox, m_ppucOnlyCheckBox}) {
        widget->setEnabled(document != nullptr);
    }
    if (m_termsFixed) {
        m_licenseComboBox->setEnabled(false);
        m_ppucOnlyCheckBox->setEnabled(false);
    }
    m_scalingComboBox->setEnabled(document != nullptr);
    m_shadowComboBox->setEnabled(document != nullptr);
}

std::string ProjectSettingsPanel::romName() const
{
    return m_romNameEdit->text().toStdString();
}

std::string ProjectSettingsPanel::romNameProblem() const
{
    // A project of an earlier editor may have a name that is refused here: it can stay.
    return !m_document || romName() == m_document->romName()
               ? std::string()
               : importing::romNameProblem(romName());
}

void ProjectSettingsPanel::updateRomNameProblem()
{
    const std::string problem = romNameProblem();
    m_romNameProblemLabel->setText(QString::fromStdString(problem));
    if (m_romNameProblemLabel->isVisibleTo(this) == problem.empty()) {
        m_romNameProblemLabel->setVisible(!problem.empty());
        fitWindow();
    }
    if (onRomNameChanged) {
        onRomNameChanged();
    }
}

uint8_t ProjectSettingsPanel::scalingAlgorithm() const
{
    return static_cast<uint8_t>(m_scalingComboBox->currentData().toInt());
}

uint8_t ProjectSettingsPanel::shadowOffset() const
{
    return static_cast<uint8_t>(m_shadowComboBox->currentData().toInt());
}

document::LightActions ProjectSettingsPanel::lightDefaults() const
{
    document::LightActions defaults{};
    for (std::size_t channel = 0; channel < m_lightDefaults.size(); ++channel) {
        defaults[channel] = m_lightDefaults[channel]->action();
    }
    return defaults;
}

bool ProjectSettingsPanel::ambientFromHd() const
{
    return m_ambientFromHdCheckBox->isChecked();
}

bool ProjectSettingsPanel::signCromc() const
{
    return m_signCheckBox->isChecked();
}

document::ProjectLicense ProjectSettingsPanel::license() const
{
    document::ProjectLicense license;
    const int choice = m_licenseComboBox->currentData().toInt();
    if (choice == kCreativeCommonsChoice) {
        license.kind = m_commercialCheckBox->isChecked() ? document::LicenseKind::CcByNd
                                                         : document::LicenseKind::CcByNcNd;
    } else {
        license.kind = static_cast<document::LicenseKind>(choice);
    }
    // Only where the license has the choice.
    license.commercialWithPpucDmd =
        m_ppucCommercialCheckBox->isChecked() && license.kind == document::LicenseKind::CcByNcNd;
    license.realMachinesOnlyPpucDmd = m_ppucOnlyCheckBox->isChecked() &&
                                      license.kind == document::LicenseKind::PpucColorization;
    license.fixed = m_termsFixed;
    license.customText = m_licenseTextEdit->toPlainText().toStdString();
    license.attribution = m_attributionEdit->text().trimmed().toStdString();
    license.url = m_licenseUrlEdit->text().trimmed().toStdString();
    license.contact = m_contactEdit->text().trimmed().toStdString();
    return license;
}

void ProjectSettingsPanel::updateLicenseLabel()
{
    const document::ProjectLicense chosen = license();
    const document::LicenseKind kind = chosen.kind;
    const bool creativeCommons = m_licenseComboBox->currentData().toInt() == kCreativeCommonsChoice;
    const bool ppuc = kind == document::LicenseKind::PpucColorization;
    m_commercialCheckBox->setVisible(creativeCommons);
    m_ppucCommercialCheckBox->setVisible(creativeCommons);
    m_ppucCommercialCheckBox->setEnabled(m_licenseComboBox->isEnabled() &&
                                         !m_commercialCheckBox->isChecked());
    m_ppucOnlyCheckBox->setVisible(ppuc);
    const QString deed = QString::fromStdString(document::licenseDeedUrl(kind));
    QString text;
    switch (kind) {
    case document::LicenseKind::Unspecified:
        text = tr("Without a license, others cannot tell what they may do with the "
                  "colorization.");
        break;
    case document::LicenseKind::AllRightsReserved:
        text = tr("Others may play the colorization, but not share or change it without your "
                  "permission.");
        break;
    case document::LicenseKind::Custom:
        text = tr("The terms are your own text, below.");
        break;
    case document::LicenseKind::CcByNd:
        text = tr("CC BY-ND 4.0: anyone may share it unchanged, also commercially, naming "
                  "you. Nobody may change it.");
        break;
    case document::LicenseKind::CcByNcNd:
        text = chosen.commercialWithPpucDmd
                   ? tr("CC BY-NC-ND 4.0: anyone may share it unchanged, not commercially, "
                        "naming you; commercial use is allowed on a real pinball machine with a "
                        "PPUC/DMD only. Nobody may change it.")
                   : tr("CC BY-NC-ND 4.0: anyone may share it unchanged, not commercially, "
                        "naming you. Nobody may change it.");
        break;
    case document::LicenseKind::PpucColorization:
        text = tr("Anyone may use and share it unchanged, naming you. Nobody may change it.");
        if (chosen.realMachinesOnlyPpucDmd) {
            text += QLatin1Char(' ') + tr("On real pinball machines only with a PPUC/DMD.");
        }
        break;
    case document::LicenseKind::Cc0:
    case document::LicenseKind::CcBy:
    case document::LicenseKind::CcBySa:
    case document::LicenseKind::CcByNc:
    case document::LicenseKind::CcByNcSa:
        text = tr("This license lets others change the colorization, which the editor no "
                  "longer offers: choose another one.");
        break;
    }
    if (m_termsFixed) {
        text += QLatin1Char(' ') +
                tr("The license and the signature of the exported .cROMc are fixed for this "
                   "project, as its author agreed to for a plugin.");
    }
    text = text.toHtmlEscaped();
    if (!deed.isEmpty() && !ppuc) {
        text += QStringLiteral(" <a href=\"%1\">%2</a>").arg(deed, tr("The license"));
    }
    // What a PPUC/DMD is, wherever the terms name it.
    if (chosen.commercialWithPpucDmd || chosen.realMachinesOnlyPpucDmd) {
        text += QStringLiteral("<br>") +
                tr("PPUC/DMD: the devices listed at %1 or %2. Devices not listed there, for "
                   "example PIN2DMD or PIN2DMD MMI, are not.")
                    .toHtmlEscaped()
                    .arg(QStringLiteral("<a href=\"https://ppuc.org\">ppuc.org</a>"),
                         QStringLiteral("<a href=\"https://ppucdmd.org\">ppucdmd.org</a>"));
    }
    m_licenseLabel->setText(text);
    m_licenseTextEdit->setVisible(kind == document::LicenseKind::Custom);
    fitWindow();
}

void ProjectSettingsPanel::fitWindow()
{
    // The texts and the boxes shown change the height the settings need: the window follows,
    // or the license's text is cut off. Once the layout has taken in the change.
    if (QWidget* top = window(); top != this && top->isVisible()) {
        QTimer::singleShot(0, top, [top]() { top->adjustSize(); });
    }
}

}  // namespace colorizing::app
