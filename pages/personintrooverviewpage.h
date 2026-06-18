#pragma once

// 个人说明书总览页：负责每日状态、应对手册、成长证据和下一步行动。
// 该页面拥有总览相关输入状态，并向容器报告编辑状态与完成度变化。

#include <QList>
#include <QWidget>

class QButtonGroup;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QVBoxLayout;

class PersonIntroOverviewPage final : public QWidget
{
    Q_OBJECT

public:
    /// 创建总览页的主列、侧栏和所有功能卡片。
    explicit PersonIntroOverviewPage(QWidget *parent = nullptr);
    /// 返回已经填写内容的应对手册字段数量。
    int completedManualCount() const;
    /// 返回应对手册字段总数，供聚合页计算完成比例。
    int manualFieldCount() const;
    /// 返回页面当前是否处于可编辑状态。
    bool isEditing() const;
    /// 同步页面内完成度卡片的进度条和百分比文案。
    void setCompletion(int percent);

public slots:
    /// 在“进入编辑”和“保存并退出编辑”之间切换。
    void toggleEditMode();
    /// 将全部手册编辑器内容保存到 QSettings。
    void saveProfile();

signals:
    /// 页面内容变化后请求容器重新计算完成度。
    void completionChanged();
    /// 编辑模式变化后通知容器同步公共页头。
    void editModeChanged(bool enabled);
    /// 资料成功保存后通知容器更新时间和提示。
    void profileSaved();
    /// 请求容器切换到指定专题页签。
    void tabRequested(int index);

private:
    /// 创建总览页的主列和侧栏布局。
    QWidget *createContent();
    /// 创建心情选择和今日聚焦输入卡片。
    QWidget *createCheckInCard();
    /// 创建总体完成度和专题快捷入口卡片。
    QWidget *createCompletionCard();
    /// 创建包含多个可编辑主题字段的应对手册卡片。
    QWidget *createManualCard();
    /// 创建近期成长证据列表和新增输入框。
    QWidget *createEvidenceCard();
    /// 创建下一步行动的设置和完成操作卡片。
    QWidget *createActionCard();
    /// 创建可复用的多区块主题页面。
    QWidget *createTopicPage(
        const QString &pageKey,
        const QString &title,
        const QString &description,
        const QList<QPair<QString, QString>> &sections);
    /// 创建一个标题、提示和编辑器组成的主题区块。
    QWidget *createTopicSection(
        const QString &storageKey,
        const QString &title,
        const QString &prompt,
        const QString &defaultText);
    /// 创建带存储键、默认值和自动高度的文本编辑器。
    QPlainTextEdit *createEditor(
        const QString &storageKey,
        const QString &defaultText,
        int minHeight = 70);
    /// 创建与页面编辑模式联动的编辑/保存按钮。
    QPushButton *createEditButton();

    /// 批量切换编辑器只读状态并更新按钮文案。
    void setEditMode(bool enabled);
    /// 校验并保存每日心情和聚焦事项。
    void saveCheckIn();
    /// 新增一条成长证据，并限制只保留最近五条。
    void saveEvidence();
    /// 从 QSettings 读取成长证据并重建可视列表。
    void loadEvidence();
    /// 保存新的下一步行动并标记为未完成。
    void saveAction();
    /// 完成当前行动，并自动把结果写入成长证据。
    void completeAction();

    // 每日状态、成长证据和行动卡片的交互控件。
    QButtonGroup *m_moodGroup = nullptr;
    QLabel *m_checkInStatus = nullptr;
    QLabel *m_evidenceStatus = nullptr;
    QLabel *m_actionStatus = nullptr;
    QLabel *m_actionDisplay = nullptr;
    QLineEdit *m_focusEdit = nullptr;
    QLineEdit *m_evidenceEdit = nullptr;
    QLineEdit *m_actionEdit = nullptr;
    QVBoxLayout *m_evidenceListLayout = nullptr;

    // 页面内完成度展示。
    QLabel *m_completionValue = nullptr;
    QProgressBar *m_completionBar = nullptr;

    // 统一管理所有手册编辑器和编辑按钮。
    QList<QPlainTextEdit *> m_editors;
    QList<QPushButton *> m_editButtons;
    bool m_editMode = false;
};
