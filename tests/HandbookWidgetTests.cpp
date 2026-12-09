// Help -> Handbook and Help -> Tutorial: the chapters built in, and their search.

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>

#include <QDir>

#include "HandbookWindow.h"
#include "document/ProjectLicense.h"

namespace {

using namespace colorizing;

void expect(bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL: handbook: " << message << '\n';
        std::exit(1);
    }
}

}  // namespace

void runHandbookWidgetTests()
{
    const std::vector<app::HandbookWindow::Chapter> english =
        app::HandbookWindow::loadChapters(QStringLiteral("en"));
    expect(english.size() >= 30 && english.front().title == QStringLiteral("Project Files") &&
               !english.front().text.isEmpty(),
           "the English chapters are built in, in their order, with their titles");
    expect(app::HandbookWindow::loadChapters(QStringLiteral("xx")).size() == english.size(),
           "a language without a handbook shows the English one");

    // The French handbook and tutorial: a chapter for every English one, by the same file name.
    for (const QString& book : {QStringLiteral(":/handbook/"), QStringLiteral(":/tutorial/")}) {
        const QStringList filter{QStringLiteral("[0-9]*.md")};
        const QStringList englishFiles =
            QDir(book + QStringLiteral("en")).entryList(filter, QDir::Files, QDir::Name);
        const QStringList frenchFiles =
            QDir(book + QStringLiteral("fr")).entryList(filter, QDir::Files, QDir::Name);
        expect(!englishFiles.isEmpty() && frenchFiles == englishFiles,
               "every English chapter of " + book.toStdString() + " has a French one");
    }
    const std::vector<app::HandbookWindow::Chapter> french =
        app::HandbookWindow::loadChapters(QStringLiteral("fr"));
    expect(french.size() == english.size() &&
               french.front().title == QStringLiteral("Fichiers de projet") &&
               !french.front().text.isEmpty(),
           "French shows the French chapters");

    // The license chapter names both versions as the cROMc names them.
    const auto license = std::find_if(english.begin(), english.end(), [](const auto& chapter) {
        return chapter.title == QStringLiteral("PPUC Colorization License");
    });
    document::ProjectLicense ppuc;
    ppuc.kind = document::LicenseKind::PpucColorization;
    const QString plain = QString::fromStdString(document::licenseName(ppuc));
    ppuc.realMachinesOnlyPpucDmd = true;
    const QString only = QString::fromStdString(document::licenseName(ppuc));
    expect(license != english.end() && license->markdown.contains(plain + QStringLiteral(" |")) &&
               license->markdown.contains(only + QStringLiteral(" |")),
           "the license chapter names both versions");

    app::HandbookWindow window;
    expect(window.chapters().size() == english.size() &&
               window.listedChapters().size() == english.size() && window.currentChapter() == 0,
           "the window lists every chapter and shows the first");
    window.search(QStringLiteral("dmdserver"));
    const std::vector<int> listed = window.listedChapters();
    bool dmdOutput = false;
    for (int chapter : listed) {
        dmdOutput = dmdOutput || window.chapters()[static_cast<std::size_t>(chapter)].title ==
                                     QStringLiteral("DMD Output");
    }
    expect(!listed.empty() && listed.size() < english.size() && dmdOutput,
           "a search lists the chapters with the text");
    expect(window.findNext(), "and finds its places");
    window.search(QStringLiteral("no such words anywhere"));
    expect(window.listedChapters().empty(), "a text no chapter has lists none");
    window.search(QString());
    expect(window.listedChapters().size() == english.size(), "an empty search lists them all");

    // Help -> Tutorial: the tutorial's chapters in the same kind of window.
    using Book = app::HandbookWindow::Book;
    const std::vector<app::HandbookWindow::Chapter> tutorial =
        app::HandbookWindow::loadChapters(QStringLiteral("en"), Book::Tutorial);
    expect(tutorial.size() == 14 &&
               tutorial.front().title == QStringLiteral("What A Colorization Is") &&
               tutorial.back().title == QStringLiteral("Publishing"),
           "the tutorial's chapters are built in, in their order");
    const std::vector<app::HandbookWindow::Chapter> frenchTutorial =
        app::HandbookWindow::loadChapters(QStringLiteral("fr"), Book::Tutorial);
    expect(frenchTutorial.size() == tutorial.size() &&
               frenchTutorial.front().title == QStringLiteral("Qu'est-ce qu'une colorisation") &&
               frenchTutorial.back().title == QStringLiteral("Publier"),
           "and in French");
    app::HandbookWindow tutorialWindow(Book::Tutorial, nullptr);
    expect(tutorialWindow.chapters().size() == tutorial.size() &&
               tutorialWindow.currentChapter() == 0 &&
               tutorialWindow.windowTitle() == QStringLiteral("ColorizingDMD Tutorial"),
           "its window lists the tutorial, not the handbook");
}
