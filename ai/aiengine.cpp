#include "aiengine.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>

namespace {

/// 所有 AI 数据都落在同一套 QSettings 命名空间里，便于页面和引擎共用。
QSettings aiSettings()
{
    return QSettings(QStringLiteral("Sequence"), QStringLiteral("PersonalGrowthSystem"));
}

/// 轻量关键词命中工具，用来给本地 fallback 做场景识别。
bool containsAny(const QString &text, const QStringList &words)
{
    for (const QString &word : words) {
        if (text.contains(word, Qt::CaseInsensitive)) {
            return true;
        }
    }
    return false;
}

//从候选列表里取第一个非空值，供生成更自然的摘要文案。
QString firstFilled(const QStringList &items, const QString &fallback)
{
    for (const QString &item : items) {
        if (!item.trimmed().isEmpty()) {
            return item.trimmed();
        }
    }
    return fallback;
}

/// 把若干摘要拼成一行可读文本，空项会被自动过滤掉。
QString joinedOrFallback(const QStringList &items, const QString &fallback)
{
    QStringList cleaned;
    for (const QString &item : items) {
        if (!item.trimmed().isEmpty()) {
            cleaned.append(item.trimmed());
        }
    }
    return cleaned.isEmpty() ? fallback : cleaned.join(QStringLiteral("、"));
}

}

AiCounselingResult AiEngine::generateCounseling(
    const QString &input,
    const QString &state,
    const QString &mode) const
{
    // 本地 fallback 的任务不是“装作大模型”，而是稳定给出可解释的支持性回应。
    const QString text = input.trimmed();
    AiCounselingResult result;

    // 危机词命中时直接切到安全优先分支，不继续做一般性建议。
    const bool crisis = containsAny(
        text,
        {
            QStringLiteral("自杀"),
            QStringLiteral("不想活"),
            QStringLiteral("伤害自己"),
            QStringLiteral("结束生命")
        });
    const bool procrastination = containsAny(
        text,
        {QStringLiteral("拖延"), QStringLiteral("不想做"), QStringLiteral("开始不了"), QStringLiteral("逃避")});
    const bool relationship = containsAny(
        text,
        {QStringLiteral("关系"), QStringLiteral("沟通"), QStringLiteral("争吵"), QStringLiteral("朋友"), QStringLiteral("家人")});
    const bool anxiety = state.contains(QStringLiteral("焦虑"))
        || containsAny(text, {QStringLiteral("焦虑"), QStringLiteral("担心"), QStringLiteral("害怕"), QStringLiteral("慌")});
    const bool low = state.contains(QStringLiteral("低落"))
        || containsAny(text, {QStringLiteral("低落"), QStringLiteral("没劲"), QStringLiteral("难过"), QStringLiteral("空")});

    if (crisis) {
        // 危机分支优先输出安全提醒，并明确提示用户联系现实中的帮助。
        result.emotionClue = QStringLiteral("强烈痛苦、无助感或安全风险信号。");
        result.possibleNeed = QStringLiteral("你现在最需要的不是独自分析，而是先获得现实中的陪伴和保护。");
        result.nextStep = QStringLiteral("立刻联系一个可信赖的人，或拨打当地紧急服务；把危险物品移远，不要一个人硬撑。");
        result.riskNotice = QStringLiteral("这类内容已经超出 AI 支持范围，请优先寻求专业帮助或紧急援助。");
        result.reply = QStringLiteral(
            "我先认真对待你的安全。现在不要把这件事只留在对话里，请马上联系身边可信赖的人，或拨打当地紧急服务。你可以只发一句：“我现在不安全，需要你陪我一下。”");
        return result;
    }

    // 其余分支按“拖延、关系、焦虑、低落、模糊压力”依次判断，保持输出稳定且可解释。
    if (procrastination) {
        result.emotionClue = QStringLiteral("开始前压力偏高，夹杂对失败或自责的预期。");
        result.possibleNeed = QStringLiteral("你需要一个足够小的入口，让行动先恢复流动，而不是证明自己很自律。");
        result.nextStep = QStringLiteral("把任务改成 10 分钟入口：打开材料、写 3 行、整理一个文件，完成后只记录“已开始”。");
    } else if (relationship) {
        result.emotionClue = QStringLiteral("关系压力、表达顾虑，以及对对方反应的不确定。");
        result.possibleNeed = QStringLiteral("你需要先分清事实、感受和请求，避免把沟通变成自我压抑或直接对抗。");
        result.nextStep = QStringLiteral("写下三句话：发生了什么、我有什么感受、我希望对方具体做什么。");
    } else if (anxiety) {
        result.emotionClue = QStringLiteral("担心失控、预演坏结果，以及身体持续紧绷。");
        result.possibleNeed = QStringLiteral("你需要先把注意力从全部风险拉回到一个可控动作。");
        result.nextStep = QStringLiteral("列出“我能控制的一件事”，只做其中最小的一步。");
    } else if (low) {
        result.emotionClue = QStringLiteral("能量偏低，可能伴随自我否定或恢复不足。");
        result.possibleNeed = QStringLiteral("你需要减少消耗，先恢复一点身体和环境秩序。");
        result.nextStep = QStringLiteral("先完成一个低负担照顾动作：喝水、洗脸、晒光、整理桌面 3 分钟。");
    } else {
        result.emotionClue = QStringLiteral("当下有压力，但主要线索还需要继续具体化。");
        result.possibleNeed = QStringLiteral("你需要把模糊的困扰拆成一个具体情境。");
        result.nextStep = QStringLiteral("补一句：这件事发生在什么时候，最卡住你的点是什么。");
    }

    result.riskNotice = QStringLiteral("如果痛苦持续加重，或出现伤害自己的想法，请优先联系可信赖的人或专业机构。");

    // 根据模式切换开场语气，但核心结构仍是“接住状态 + 提炼线索 + 给下一步”。
    QString opening = QStringLiteral("我先接住这个状态。");
    if (mode == QStringLiteral("结构化")) {
        opening = QStringLiteral("我们先把它拆成三层：发生了什么、你在担心什么、现在能做什么。");
    } else if (mode == QStringLiteral("行动建议")) {
        opening = QStringLiteral("先不追求想通全部问题，我们把注意力放到一个能开始的小动作上。");
    }
    result.reply = QStringLiteral("%1\n\n我听到的线索是：%2\n\n可以先试试：%3")
        .arg(opening, result.emotionClue, result.nextStep);
    return result;
}

AiContextSnapshot AiEngine::collectContext(int aiScopeIndex) const
{
    // 先看设置里的 AI 数据范围，范围关闭就直接返回不可用状态。
    AiContextSnapshot context;
    if (aiScopeIndex >= 2) {
        context.available = false;
        context.blockedReason = QStringLiteral("设置中已关闭 AI 读取个人资料。");
        return context;
    }
    // 1 表示更详细的读取，0 表示精简摘要读取。
    context.detailed = aiScopeIndex == 1;

    const QSettings settings = aiSettings();
    // 这些字段来自个人说明书的总览和行动区域，是深度解读的原材料。
    context.mood = settings.value(QStringLiteral("personIntro/checkIn/mood")).toString();
    context.focus = settings.value(QStringLiteral("personIntro/checkIn/focus")).toString();
    context.action = settings.value(QStringLiteral("personIntro/action/text")).toString();
    context.evidence = limitedStringList(
        settings.value(QStringLiteral("personIntro/evidence")).toStringList(),
        context.detailed ? 6 : 3);

    // 手动摘要字段把用户自己写下的表述也收进来，但仍然做长度控制。
    const QStringList manualKeys = {
        QStringLiteral("manual/strength"),
        QStringLiteral("manual/overload"),
        QStringLiteral("manual/recovery"),
        QStringLiteral("currentState"),
        QStringLiteral("energyPattern"),
        QStringLiteral("stressSignal"),
        QStringLiteral("supportMethod")
    };
    for (const QString &key : manualKeys) {
        const QString value = settings.value(
            QStringLiteral("personIntro/profile/%1").arg(key)).toString().trimmed();
        if (!value.isEmpty()) {
            context.manualNotes.append(value);
        }
    }
    context.manualNotes = limitedStringList(context.manualNotes, context.detailed ? 6 : 2);

    // 故事、价值观和健康页的数据会在这里汇总成更适合 AI 读取的结构化文本。
    context.storyTitles = jsonFieldList(
        settings.value(QStringLiteral("personIntro/story/events")).toByteArray(),
        {QStringLiteral("title"), QStringLiteral("learning"), QStringLiteral("detail")},
        context.detailed ? 5 : 2);
    context.selectedValues = limitedStringList(
        settings.value(QStringLiteral("personIntro/values/selected")).toStringList(),
        5);
    context.valueEvidence = jsonFieldList(
        settings.value(QStringLiteral("personIntro/values/evidence")).toByteArray(),
        {QStringLiteral("value"), QStringLiteral("text")},
        context.detailed ? 5 : 2);
    context.valueConflicts = jsonFieldList(
        settings.value(QStringLiteral("personIntro/values/conflicts")).toByteArray(),
        {QStringLiteral("first"), QStringLiteral("second"), QStringLiteral("scenario"), QStringLiteral("decision")},
        context.detailed ? 4 : 1);
    context.valueDeclaration = settings.value(
        QStringLiteral("personIntro/values/declaration")).toString();

    // 健康均分只做粗粒度判断，目的是在解读时提醒负荷，不做医疗判断。
    const QStringList healthKeys = {
        QStringLiteral("sleep"),
        QStringLiteral("energy"),
        QStringLiteral("comfort"),
        QStringLiteral("mood")
    };
    int total = 0;
    int count = 0;
    for (const QString &key : healthKeys) {
        total += settings.value(QStringLiteral("personIntro/health/%1").arg(key), 0).toInt();
        count += 1;
    }
    context.healthAverage = count == 0 ? 0 : qRound(static_cast<double>(total) / count);
    context.recoveryActions = limitedStringList(
        settings.value(QStringLiteral("personIntro/health/recovery")).toStringList(),
        2);
    const QStringList healthManualKeys = {
        QStringLiteral("signals"),
        QStringLiteral("restores"),
        QStringLiteral("drains"),
        QStringLiteral("warning"),
        QStringLiteral("support"),
        QStringLiteral("boundary")
    };
    for (const QString &key : healthManualKeys) {
        const QString value = settings.value(
            QStringLiteral("personIntro/health/manual/%1").arg(key)).toString().trimmed();
        if (!value.isEmpty()) {
            context.healthManual.append(value);
        }
    }
    context.healthManual = limitedStringList(context.healthManual, context.detailed ? 3 : 1);

    return context;
}

AiDeepInsight AiEngine::generateDeepInsight(const AiContextSnapshot &context) const
{
    // 深度解读仍然是“辅助理解”，不是替用户下结论。
    AiDeepInsight insight;
    if (!context.available) {
        // 上下文关闭时，只返回原因和替代路径，不再读取任何敏感内容。
        insight.stageTheme = context.blockedReason;
        insight.sourceSummary = QStringLiteral("AI 数据范围：关闭读取。");
        insight.nextActions = {
            QStringLiteral("到设置中心开启 AI 数据范围，或继续只使用 AI 心理辅导的手动输入。")
        };
        return insight;
    }

    // 将多种输入压缩成“阶段主题”，让用户一眼知道当前最该关注什么。
    const QString values = joinedOrFallback(context.selectedValues, QStringLiteral("稳定、成长、边界"));
    const QString focus = context.focus.isEmpty() ? QStringLiteral("近期重点还不够清晰") : context.focus;
    const QString action = context.action.isEmpty() ? QStringLiteral("设置一个很小的下一步行动") : context.action;
    const bool lowHealth = context.healthAverage > 0 && context.healthAverage <= 5;
    const bool hasEvidence = !context.evidence.isEmpty() || !context.valueEvidence.isEmpty();
    const bool hasConflicts = !context.valueConflicts.isEmpty();

    // 以下四组结果分别对应“主题、模式、冲突、需求和行动”。
    insight.stageTheme = QStringLiteral(
        "你当前的成长主题是：围绕“%1”建立更稳定的行动结构。现在最值得关注的不是一次性改变很多，而是让“%2”变成可重复、低负担的一小步。")
        .arg(values, focus);
    insight.repeatedPatterns = {
        hasEvidence
            ? QStringLiteral("你已经有一些行动证据，适合把它们整理成可复用的方法，而不是只当作偶然状态。")
            : QStringLiteral("记录里的行动证据还偏少，容易让复盘停留在感受和判断上。"),
        context.action.isEmpty()
            ? QStringLiteral("下一步行动尚未稳定落地，容易让目标停留在理解层面。")
            : QStringLiteral("你已经写下行动方向，可以继续把它压缩成 10 分钟内能开始的入口。"),
        lowHealth
            ? QStringLiteral("健康分数偏低时，成长任务需要先降负荷，否则容易把恢复不足误认为意志不足。")
            : QStringLiteral("当前健康状态可以支持温和推进，但仍需要保留恢复节奏。")
    };
    insight.valueConflicts = {
        hasConflicts
            ? firstFilled(context.valueConflicts, QStringLiteral("价值选择里存在需要继续观察的拉扯。"))
            : QStringLiteral("价值观冲突记录还不多，可以开始记录“我为什么犹豫”。"),
        QStringLiteral("你可能同时想要稳定推进和快速确定结果，这会让开始前压力升高。"),
        QStringLiteral("当你重视负责时，要留意它是否悄悄变成了自我苛责。")
    };
    insight.possibleNeeds = {
        QStringLiteral("更短的行动入口，降低开始成本。"),
        hasEvidence
            ? QStringLiteral("把已有证据转成方法库，让自己看见“我做得到的条件”。")
            : QStringLiteral("先积累可见证据，减少只凭情绪判断自己的时刻。"),
        lowHealth
            ? QStringLiteral("优先补回睡眠、能量或身体恢复，再安排高消耗任务。")
            : QStringLiteral("继续保留稳定恢复动作，避免只推进不回收。")
    };
    insight.nextActions = {
        QStringLiteral("今天只推进一个动作：%1。").arg(action),
        QStringLiteral("完成后写一条证据，格式为“我在什么情况下做到了什么”。"),
        QStringLiteral("本周复盘时只回答一个问题：哪个条件让行动更容易开始？")
    };
    insight.reflectionQuestions = {
        QStringLiteral("最近最容易自责的是哪类任务？"),
        QStringLiteral("哪些条件出现时，你更容易自然开始行动？"),
        QStringLiteral("你的恢复动作是在补能量，还是只是在暂时躲开压力？")
    };
    insight.sourceSummary = context.detailed
        ? QStringLiteral("已读取摘要、标签和较完整的个人说明书内容。")
        : QStringLiteral("已按设置仅读取记录摘要。");
    return insight;
}

void AiEngine::saveCounselingSession(
    const QString &input,
    const AiCounselingResult &result) const
{
    // 会话保存使用 QSettings 中的 JSON 数组，简单、稳定、无需额外数据库。
    QSettings settings = aiSettings();
    QJsonArray sessions = QJsonDocument::fromJson(settings.value(
        QStringLiteral("ai/counseling/sessions")).toByteArray()).array();
    QJsonObject item;
    // 每条会话都记录时间、输入和最终结果，便于后续回放和排查。
    item.insert(QStringLiteral("createdAt"), QDateTime::currentDateTime().toString(Qt::ISODate));
    item.insert(QStringLiteral("input"), input.trimmed());
    item.insert(QStringLiteral("reply"), result.reply);
    item.insert(QStringLiteral("emotion"), result.emotionClue);
    item.insert(QStringLiteral("need"), result.possibleNeed);
    item.insert(QStringLiteral("nextStep"), result.nextStep);
    sessions.prepend(item);
    while (sessions.size() > 20) {
        sessions.removeLast();
    }
    settings.setValue(
        QStringLiteral("ai/counseling/sessions"),
        QJsonDocument(sessions).toJson(QJsonDocument::Compact));
    settings.sync();
}

void AiEngine::saveDeepInsight(const AiDeepInsight &insight) const
{
    // 深度解读也按同样方式写入成长记录，方便用户后续查看。
    QSettings settings = aiSettings();
    QJsonArray records = QJsonDocument::fromJson(settings.value(
        QStringLiteral("growthRecords/aiInsights")).toByteArray()).array();
    QJsonObject item;
    // 保存主题、来源和各类列表，保持记录足够完整但仍然结构化。
    item.insert(QStringLiteral("createdAt"), QDateTime::currentDateTime().toString(Qt::ISODate));
    item.insert(QStringLiteral("stageTheme"), insight.stageTheme);
    item.insert(QStringLiteral("sourceSummary"), insight.sourceSummary);
    item.insert(QStringLiteral("repeatedPatterns"), QJsonArray::fromStringList(insight.repeatedPatterns));
    item.insert(QStringLiteral("valueConflicts"), QJsonArray::fromStringList(insight.valueConflicts));
    item.insert(QStringLiteral("possibleNeeds"), QJsonArray::fromStringList(insight.possibleNeeds));
    item.insert(QStringLiteral("nextActions"), QJsonArray::fromStringList(insight.nextActions));
    item.insert(QStringLiteral("reflectionQuestions"), QJsonArray::fromStringList(insight.reflectionQuestions));
    records.prepend(item);
    while (records.size() > 12) {
        records.removeLast();
    }
    settings.setValue(
        QStringLiteral("growthRecords/aiInsights"),
        QJsonDocument(records).toJson(QJsonDocument::Compact));
    settings.sync();
}

QStringList AiEngine::limitedStringList(const QStringList &items, int limit) const
{
    // 裁剪时顺手去掉空白项，避免上下文里出现无意义占位。
    QStringList result;
    for (const QString &item : items) {
        const QString cleaned = item.trimmed();
        if (!cleaned.isEmpty()) {
            result.append(cleaned);
        }
        if (result.size() >= limit) {
            break;
        }
    }
    return result;
}

QStringList AiEngine::jsonFieldList(
    const QByteArray &json,
    const QStringList &fieldNames,
    int limit) const
{
    // 从 JSON 数组里逐项提取字段，拼成易读的摘要句。
    QStringList result;
    const QJsonArray array = QJsonDocument::fromJson(json).array();
    for (const QJsonValue &value : array) {
        const QJsonObject object = value.toObject();
        // 同一个对象里可能有多个候选字段，优先把能读到的内容都串起来。
        QStringList fields;
        for (const QString &fieldName : fieldNames) {
            const QString field = object.value(fieldName).toString().trimmed();
            if (!field.isEmpty()) {
                fields.append(field);
            }
        }
        if (!fields.isEmpty()) {
            result.append(fields.join(QStringLiteral("：")));
        }
        if (result.size() >= limit) {
            break;
        }
    }
    return result;
}
