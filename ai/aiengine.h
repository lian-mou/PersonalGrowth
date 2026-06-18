#ifndef AI_AIENGINE_H
#define AI_AIENGINE_H

#include <QDateTime>
#include <QString>
#include <QStringList>

struct AiCounselingResult
{
    /// 远端或本地模型返回的主回复正文。
    QString reply;
    /// 用于摘要区展示“我读到的情绪线索”。
    QString emotionClue;
    /// 用于摘要区展示“用户可能真正需要什么”。
    QString possibleNeed;
    /// 用于摘要区展示“下一步可以先做什么”。
    QString nextStep;
    /// 用于保留危机提示和安全边界说明。
    QString riskNotice;
};

struct AiContextSnapshot
{
    /// 是否允许把个人说明书内容暴露给 AI。
    bool available = true;
    /// 是否读取较完整的上下文，还是只读取更精简的摘要。
    bool detailed = false;
    /// 当上下文被关闭时，用这句说明告诉用户原因。
    QString blockedReason;
    QString mood;
    QString focus;
    QString action;
    QStringList evidence;
    QStringList manualNotes;
    QStringList storyTitles;
    QStringList selectedValues;
    QStringList valueEvidence;
    QStringList valueConflicts;
    QString valueDeclaration;
    int healthAverage = 0;
    QStringList recoveryActions;
    QStringList healthManual;
};

struct AiDeepInsight
{
    QString stageTheme;
    QStringList repeatedPatterns;
    QStringList valueConflicts;
    QStringList possibleNeeds;
    QStringList nextActions;
    QStringList reflectionQuestions;
    QString sourceSummary;
};

class AiEngine
{
public:
    /// 基于用户输入、状态和回复模式，生成本地辅导结果。
    AiCounselingResult generateCounseling(
        const QString &input,
        const QString &state,
        const QString &mode) const;
    /// 从设置和个人说明书里整理 AI 可用的上下文摘要。
    AiContextSnapshot collectContext(int aiScopeIndex) const;
    /// 结合上下文摘要生成更深层的成长洞察。
    AiDeepInsight generateDeepInsight(const AiContextSnapshot &context) const;
    /// 把一次辅导结果写入本地设置，保留最近 20 条会话。
    void saveCounselingSession(
        const QString &input,
        const AiCounselingResult &result) const;
    /// 把 AI 深度解读写入成长记录，供后续回看。
    void saveDeepInsight(const AiDeepInsight &insight) const;

private:
    /// 把字符串列表裁剪到指定长度，防止上下文过长。
    QStringList limitedStringList(const QStringList &items, int limit) const;
    /// 从 JSON 数组中提取若干字段并拼成可读文本。
    QStringList jsonFieldList(
        const QByteArray &json,
        const QStringList &fieldNames,
        int limit) const;
};

#endif // AI_AIENGINE_H
