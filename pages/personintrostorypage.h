#pragma once

// 人生故事页：以时间线形式维护成长事件，并支持新增、编辑和删除。
// 事件集合使用 JSON 持久化，当前选中项只作为页面会话状态保存。

#include <QWidget>

class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QVBoxLayout;

class PersonIntroStoryPage final : public QWidget
{
    Q_OBJECT

public:
    /// 创建故事统计区、时间线和事件编辑表单。
    explicit PersonIntroStoryPage(QWidget *parent = nullptr);
    /// 返回是否至少存在一条已保存事件，用于总体完成度判断。
    bool hasContent() const;

signals:
    /// 事件新增、编辑或删除后通知容器重新计算完成度。
    void completionChanged();

private:
    /// 创建统计摘要、时间线列表和右侧编辑器。
    QWidget *createContent();
    /// 校验表单，并新增或覆盖当前选中的 JSON 事件。
    void saveStoryEvent();
    /// 删除当前选中事件并恢复新增模式。
    void deleteStoryEvent();
    /// 清空表单、重置日期和类型，进入新增事件模式。
    void clearStoryForm();
    /// 按索引读取事件并反填表单，进入编辑模式。
    void selectStoryEvent(int index);
    /// 根据持久化事件重建时间线和顶部统计数字。
    void rebuildStoryTimeline();

    // 动态时间线容器。
    QVBoxLayout *m_storyTimelineLayout = nullptr;

    // 事件编辑表单。
    QDateEdit *m_storyDateEdit = nullptr;
    QLineEdit *m_storyTitleEdit = nullptr;
    QComboBox *m_storyTypeCombo = nullptr;
    QPlainTextEdit *m_storyDetailEdit = nullptr;
    QPlainTextEdit *m_storyLearningEdit = nullptr;
    QLabel *m_storyStatus = nullptr;
    QPushButton *m_storyDeleteButton = nullptr;

    // 时间线统计显示。
    QLabel *m_storyCount = nullptr;
    QLabel *m_storyTurningCount = nullptr;
    QLabel *m_storyAbilityCount = nullptr;

    // -1 表示新增模式，非负数表示正在编辑的 JSON 数组索引。
    int m_selectedStoryIndex = -1;
};
