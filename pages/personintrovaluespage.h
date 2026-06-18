#pragma once

// 价值观提取页：完成价值选择、优先级排序、证据记录和冲突决策。
// 页面内部维护完整工作区状态，对外只提供是否达到完成标准的查询。

#include <QList>
#include <QWidget>

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QVBoxLayout;

class PersonIntroValuesPage final : public QWidget
{
    Q_OBJECT

public:
    /// 创建价值标签库、排序区、证据区、冲突区和宣言编辑区。
    explicit PersonIntroValuesPage(QWidget *parent = nullptr);
    /// 判断是否满足“至少三项价值、有效证据、非空宣言”的完成标准。
    bool hasContent() const;

signals:
    /// 价值选择、证据或宣言发生变化后通知容器重算完成度。
    void completionChanged();

private:
    /// 创建页面所有稳定控件，并加载本地价值观数据。
    QWidget *createContent();
    /// 处理价值标签勾选，执行五项上限校验并持久化顺序。
    void toggleValue(const QString &value, bool checked);
    /// 校验、去重并保存用户输入的自定义价值。
    void addCustomValue();
    /// 在候选价值结构变化时重建标签库和相关动态区域。
    void rebuildValueWorkspace();
    /// 同步标签选中态、排序列表、统计和下拉框候选项。
    void refreshValueSelectionUi(bool rebuildPriority = true);
    /// 根据方向计算目标位置，用于键盘快捷排序。
    void moveValue(int index, int direction);
    /// 移动指定价值并保存新的优先级顺序。
    void moveValueTo(int sourceIndex, int targetIndex);
    /// 保存某个已选价值对应的真实行为证据。
    void saveValueEvidence();
    /// 保存两个不同价值之间的冲突场景和取舍结论。
    void saveValueConflict();
    /// 保存用户总结出的个人价值宣言。
    void saveValueDeclaration();

    // 动态内容布局：候选库、证据列表和冲突列表。
    QVBoxLayout *m_valueLibraryLayout = nullptr;
    QVBoxLayout *m_valueEvidenceLayout = nullptr;
    QVBoxLayout *m_valueConflictLayout = nullptr;
    QListWidget *m_valuePriorityList = nullptr;

    // 自定义价值与证据表单。
    QLineEdit *m_customValueEdit = nullptr;
    QComboBox *m_valueEvidenceCombo = nullptr;
    QLineEdit *m_valueEvidenceEdit = nullptr;

    // 价值冲突表单。
    QComboBox *m_conflictFirstCombo = nullptr;
    QComboBox *m_conflictSecondCombo = nullptr;
    QLineEdit *m_conflictScenarioEdit = nullptr;
    QLineEdit *m_conflictDecisionEdit = nullptr;

    // 宣言编辑和表单操作按钮。
    QPlainTextEdit *m_valueDeclarationEdit = nullptr;
    QPushButton *m_valueEvidenceButton = nullptr;
    QPushButton *m_valueConflictButton = nullptr;

    // 页面状态、统计和总结文案。
    QLabel *m_valueStatus = nullptr;
    QLabel *m_valueSelectedCount = nullptr;
    QLabel *m_valueEvidenceCount = nullptr;
    QLabel *m_valueConflictCount = nullptr;
    QLabel *m_valueSummary = nullptr;

    // 稳定保存候选标签按钮，普通勾选时不销毁重建。
    QList<QPushButton *> m_valueButtons;
};
