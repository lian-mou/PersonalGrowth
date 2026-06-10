#ifndef HOMEPAGE_H
#define HOMEPAGE_H

#include <QVector>
#include <QWidget>

class QLabel;
class QCheckBox;
class QPlainTextEdit;
class QProgressBar;
class QVBoxLayout;
class Radar;

class HomePage : public QWidget
{
    Q_OBJECT

public:
    explicit HomePage(QWidget *parent = nullptr);

signals:
    void pageRequested(const QString &pageName);

private:
    void initUi();
    void setHomeStyle();
    QWidget *createStageSection();
    QWidget *createAbilityCard();
    QWidget *createLifeProgressCard();
    QWidget *createEvidenceStrip();
    QWidget *createActionCard();
    QWidget *createQuickNoteCard();
    QWidget *createTaskRow(const QString &title, const QString &meta, bool checked);
    Radar *createRadar();
    void updateActionProgress();
    void saveQuickNote();

private:
    QVector<QCheckBox *> m_actionChecks;
    QProgressBar *m_todayProgressBar = nullptr;
    QLabel *m_todayProgressText = nullptr;
    QLabel *m_completionBadge = nullptr;
    QPlainTextEdit *m_quickNoteEdit = nullptr;
    QLabel *m_noteStatus = nullptr;
    QLabel *m_abilityInsight = nullptr;
};

#endif // HOMEPAGE_H
