#include "../personintropage.h"

#include <QApplication>
#include <QComboBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTextStream>

namespace {

bool require(bool condition, const QString &message)
{
    if (!condition) {
        QTextStream(stderr) << message << Qt::endl;
    }
    return condition;
}

void settle()
{
    QApplication::sendPostedEvents();
    QApplication::processEvents();
}

QSettings settings()
{
    return QSettings(QStringLiteral("Sequence"), QStringLiteral("PersonalGrowthSystem"));
}

}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QTemporaryDir settingsDir;
    if (!require(settingsDir.isValid(), QStringLiteral("Cannot create temporary settings directory."))) {
        return 1;
    }

    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
    settings().clear();

    PersonIntroPage page;
    page.show();
    settle();

    const auto initialChips = page.findChildren<QPushButton *>(QStringLiteral("ValueChip"));
    for (int count = 0; count < 6; ++count) {
        const auto chips = page.findChildren<QPushButton *>(QStringLiteral("ValueChip"));
        auto *unchecked = static_cast<QPushButton *>(nullptr);
        for (auto *chip : chips) {
            if (!chip->isChecked()) {
                unchecked = chip;
                break;
            }
        }
        if (!require(unchecked != nullptr, QStringLiteral("No unchecked value chip found."))) {
            return 1;
        }
        unchecked->click();
        settle();
    }

    QStringList selected = settings().value(
        QStringLiteral("personIntro/values/selected")).toStringList();
    if (!require(selected.size() == 5, QStringLiteral("Value selection limit was not enforced."))) {
        return 1;
    }
    int checkedCount = 0;
    for (auto *chip : page.findChildren<QPushButton *>(QStringLiteral("ValueChip"))) {
        checkedCount += chip->isChecked() ? 1 : 0;
    }
    if (!require(checkedCount == 5,
            QStringLiteral("Visual chip state diverged from stored selection."))) {
        return 1;
    }
    const auto currentChipObjects = page.findChildren<QPushButton *>(QStringLiteral("ValueChip"));
    if (!require(currentChipObjects.size() == initialChips.size(),
            QStringLiteral("Value chip library changed size during selection."))) {
        return 1;
    }
    for (int index = 0; index < initialChips.size(); ++index) {
        if (!require(initialChips[index] == currentChipObjects[index],
                QStringLiteral("Value chips were rebuilt during selection."))) {
            return 1;
        }
    }

    const QStringList originalOrder = selected;
    auto *priorityList = page.findChild<QListWidget *>(QStringLiteral("ValuePriorityList"));
    if (!require(priorityList && priorityList->count() == 5,
            QStringLiteral("Priority drag list is missing or incomplete."))) {
        return 1;
    }
    const bool moved = priorityList->model()->moveRow(
        QModelIndex(), 0, QModelIndex(), 2);
    if (!require(moved, QStringLiteral("Priority list model rejected a move."))) {
        return 1;
    }
    settle();
    selected = settings().value(QStringLiteral("personIntro/values/selected")).toStringList();
    if (!require(selected != originalOrder, QStringLiteral("Value priority did not change."))) {
        return 1;
    }

    auto *evidenceCombo = page.findChild<QComboBox *>(QStringLiteral("ValuesEvidenceCombo"));
    auto *evidenceEdit = page.findChild<QLineEdit *>(QStringLiteral("ValuesEvidenceEdit"));
    auto *evidenceButton = page.findChild<QPushButton *>(QStringLiteral("ValuesEvidenceButton"));
    if (!require(evidenceCombo && evidenceEdit && evidenceButton,
            QStringLiteral("Evidence controls are missing."))) {
        return 1;
    }
    evidenceCombo->setCurrentIndex(1);
    evidenceEdit->setText(QStringLiteral("在一次真实选择中坚持了这个价值。"));
    evidenceButton->click();
    settle();
    const auto evidence = QJsonDocument::fromJson(settings().value(
        QStringLiteral("personIntro/values/evidence")).toByteArray()).array();
    if (!require(evidence.size() == 1, QStringLiteral("Evidence was not saved."))) {
        return 1;
    }

    auto *firstCombo = page.findChild<QComboBox *>(
        QStringLiteral("ValuesConflictFirstCombo"));
    auto *secondCombo = page.findChild<QComboBox *>(
        QStringLiteral("ValuesConflictSecondCombo"));
    auto *scenarioEdit = page.findChild<QLineEdit *>(
        QStringLiteral("ValuesConflictScenarioEdit"));
    auto *decisionEdit = page.findChild<QLineEdit *>(
        QStringLiteral("ValuesConflictDecisionEdit"));
    auto *conflictButton = page.findChild<QPushButton *>(
        QStringLiteral("ValuesConflictButton"));
    if (!require(firstCombo && secondCombo && scenarioEdit && decisionEdit && conflictButton,
            QStringLiteral("Conflict controls are missing."))) {
        return 1;
    }
    firstCombo->setCurrentIndex(0);
    secondCombo->setCurrentIndex(0);
    if (!require(firstCombo->currentIndex() != secondCombo->currentIndex(),
            QStringLiteral("Conflict selectors allowed the same value."))) {
        return 1;
    }
    scenarioEdit->setText(QStringLiteral("时间不足，只能优先满足一个目标。"));
    decisionEdit->setText(QStringLiteral("选择更符合长期方向的一项。"));
    conflictButton->click();
    settle();
    const auto conflicts = QJsonDocument::fromJson(settings().value(
        QStringLiteral("personIntro/values/conflicts")).toByteArray()).array();
    if (!require(conflicts.size() == 1, QStringLiteral("Conflict record was not saved."))) {
        return 1;
    }

    auto *declarationEdit = page.findChild<QPlainTextEdit *>(
        QStringLiteral("ValuesDeclarationEdit"));
    auto *declarationButton = page.findChild<QPushButton *>(
        QStringLiteral("ValuesDeclarationButton"));
    if (!require(declarationEdit && declarationButton,
            QStringLiteral("Declaration controls are missing."))) {
        return 1;
    }
    declarationEdit->setPlainText(QStringLiteral("重要选择以长期健康和诚实为先。"));
    declarationButton->click();
    settle();
    if (!require(!settings().value(
            QStringLiteral("personIntro/values/declaration")).toString().isEmpty(),
            QStringLiteral("Declaration was not saved."))) {
        return 1;
    }

    const auto currentChips = page.findChildren<QPushButton *>(QStringLiteral("ValueChip"));
    for (auto *chip : currentChips) {
        if (chip->isChecked()) {
            chip->click();
            break;
        }
    }
    settle();
    auto *customEdit = page.findChild<QLineEdit *>(QStringLiteral("ValuesCustomEdit"));
    if (!require(customEdit != nullptr, QStringLiteral("Custom value editor is missing."))) {
        return 1;
    }
    customEdit->setText(QStringLiteral("耐心"));
    QMetaObject::invokeMethod(customEdit, "returnPressed", Qt::DirectConnection);
    settle();
    if (!require(settings().value(
            QStringLiteral("personIntro/values/custom")).toStringList().contains(
                QStringLiteral("耐心")),
            QStringLiteral("Custom value was not saved."))) {
        return 1;
    }

    return 0;
}
