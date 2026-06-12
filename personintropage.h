#ifndef PERSONINTROPAGE_H
#define PERSONINTROPAGE_H

#include <QHash>
#include <QList>
#include <QWidget>

class QButtonGroup;
class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QStackedWidget;
class QVBoxLayout;

class PersonIntroPage : public QWidget
{
    Q_OBJECT

public:
    explicit PersonIntroPage(QWidget *parent = nullptr);

signals:
    void pageRequested(const QString &pageName);

private:
    void initUi();
    void setPageStyle();

    QWidget *createPageHeader();
    QWidget *createTabBar();
    QWidget *createOverviewPage();
    QWidget *createLifeStoryPage();
    QWidget *createValuesPage();
    QWidget *createTopicPage(
        const QString &pageKey,
        const QString &title,
        const QString &description,
        const QList<QPair<QString, QString>> &sections);
    QWidget *createCheckInCard();
    QWidget *createCompletionCard();
    QWidget *createManualCard();
    QWidget *createEvidenceCard();
    QWidget *createActionCard();
    QWidget *createTopicSection(
        const QString &storageKey,
        const QString &title,
        const QString &prompt,
        const QString &defaultText);
    QPlainTextEdit *createEditor(
        const QString &storageKey,
        const QString &defaultText,
        int minHeight = 70);
    QPushButton *createEditButton();

    void switchTab(int index);
    void setEditMode(bool enabled);
    void saveProfile();
    void saveCheckIn();
    void saveEvidence();
    void loadEvidence();
    void saveAction();
    void completeAction();
    void saveStoryEvent();
    void deleteStoryEvent();
    void clearStoryForm();
    void selectStoryEvent(int index);
    void rebuildStoryTimeline();
    void toggleValue(const QString &value, bool checked);
    void addCustomValue();
    void rebuildValueWorkspace();
    void refreshValueSelectionUi(bool rebuildPriority = true);
    void persistValuePriority();
    void moveValue(int index, int direction);
    void saveValueEvidence();
    void saveValueConflict();
    void saveValueDeclaration();
    void updateCompletion();
    void updateEditorHeight(QPlainTextEdit *editor);
    void setStatus(QLabel *label, const QString &text, bool error = false);

private:
    QButtonGroup *m_tabGroup = nullptr;
    QButtonGroup *m_moodGroup = nullptr;
    QStackedWidget *m_contentStack = nullptr;
    QProgressBar *m_completionBar = nullptr;
    QLabel *m_completionValue = nullptr;
    QLabel *m_headerCompletion = nullptr;
    QLabel *m_headerUpdated = nullptr;
    QLabel *m_saveStatus = nullptr;
    QLabel *m_checkInStatus = nullptr;
    QLabel *m_evidenceStatus = nullptr;
    QLabel *m_actionStatus = nullptr;
    QLabel *m_actionDisplay = nullptr;
    QLineEdit *m_focusEdit = nullptr;
    QLineEdit *m_evidenceEdit = nullptr;
    QLineEdit *m_actionEdit = nullptr;
    QVBoxLayout *m_evidenceListLayout = nullptr;
    QVBoxLayout *m_storyTimelineLayout = nullptr;
    QVBoxLayout *m_valueLibraryLayout = nullptr;
    QVBoxLayout *m_valueEvidenceLayout = nullptr;
    QVBoxLayout *m_valueConflictLayout = nullptr;
    QListWidget *m_valuePriorityList = nullptr;
    QDateEdit *m_storyDateEdit = nullptr;
    QLineEdit *m_storyTitleEdit = nullptr;
    QComboBox *m_storyTypeCombo = nullptr;
    QPlainTextEdit *m_storyDetailEdit = nullptr;
    QPlainTextEdit *m_storyLearningEdit = nullptr;
    QLabel *m_storyStatus = nullptr;
    QLabel *m_storyCount = nullptr;
    QLabel *m_storyTurningCount = nullptr;
    QLabel *m_storyAbilityCount = nullptr;
    QPushButton *m_storyDeleteButton = nullptr;
    QLineEdit *m_customValueEdit = nullptr;
    QComboBox *m_valueEvidenceCombo = nullptr;
    QLineEdit *m_valueEvidenceEdit = nullptr;
    QComboBox *m_conflictFirstCombo = nullptr;
    QComboBox *m_conflictSecondCombo = nullptr;
    QLineEdit *m_conflictScenarioEdit = nullptr;
    QLineEdit *m_conflictDecisionEdit = nullptr;
    QPlainTextEdit *m_valueDeclarationEdit = nullptr;
    QPushButton *m_valueEvidenceButton = nullptr;
    QPushButton *m_valueConflictButton = nullptr;
    QLabel *m_valueStatus = nullptr;
    QLabel *m_valueSelectedCount = nullptr;
    QLabel *m_valueEvidenceCount = nullptr;
    QLabel *m_valueConflictCount = nullptr;
    QLabel *m_valueSummary = nullptr;
    QList<QPushButton *> m_valueButtons;
    QList<QPlainTextEdit *> m_editors;
    QList<QPushButton *> m_editButtons;
    int m_selectedStoryIndex = -1;
    bool m_editMode = false;
};

#endif // PERSONINTROPAGE_H
