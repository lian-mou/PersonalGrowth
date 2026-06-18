#include "personintroaiinsightpage.h"

#include "settings/settingsstore.h"
#include "ui/metrics.h"

#include <QCheckBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPushButton>
#include <QStyle>
#include <QStyleOptionButton>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkRequest>

#include <algorithm>

namespace {

// 创建统一的文本标签：所有标签都设置 objectName，方便 QSS 和测试定位。
QLabel *insightLabel(const QString &text, const char *objectName)
{
    // 创建 QLabel 显示传入文案，Qt 父子关系会在加入布局后接管生命周期。
    auto *label = new QLabel(text);
    // objectName 是样式选择器和自动化测试查找控件的稳定协议。
    label->setObjectName(objectName);
    // 深度解读文本通常较长，启用换行避免撑破卡片宽度。
    label->setWordWrap(true);
    // 返回标签给调用方继续加入布局或保存成员指针。
    return label;
}

// 创建统一的按钮：调用方通过 objectName 复用个人说明书模块已有按钮样式。
QPushButton *insightButton(const QString &text, const char *objectName)
{
    // 创建 QPushButton 显示动作文字。
    auto *button = new QPushButton(text);
    // 设置样式名，例如 PrimaryButton/SecondaryButton/TextButton。
    button->setObjectName(objectName);
    // 手型光标提示用户这是可点击命令。
    button->setCursor(Qt::PointingHandCursor);
    // 返回按钮给调用方连接信号槽。
    return button;
}

// 创建卡片容器，使用 QFrame 是为了让 QSS 可以统一控制边框和背景。
QFrame *insightCard(const char *objectName)
{
    // QFrame 比 QWidget 多出边框语义，适合作为信息卡片底座。
    auto *card = new QFrame;
    // objectName 对应 personintrostyle.cpp 中的卡片样式选择器。
    card->setObjectName(objectName);
    // 返回裸控件指针，后续加入布局后由父对象树释放。
    return card;
}

// AI 数据来源复选框：在默认复选框基础上叠加自绘勾号，保证主题色下可见。
class AiInsightCheckBox final : public QCheckBox
{
public:
    /// 创建带文字的数据来源选项。
    explicit AiInsightCheckBox(const QString &text, QWidget *parent = nullptr)
        : QCheckBox(text, parent)
    {
    }

protected:
    /// 先让系统绘制复选框，再为选中态画一个跟随主题文字色的勾号。
    void paintEvent(QPaintEvent *event) override
    {
        // 保留 Qt 原生复选框的焦点、悬停和禁用状态绘制。
        QCheckBox::paintEvent(event);
        // 未选中时不需要叠加勾号。
        if (!isChecked()) {
            return;
        }

        // QStyleOptionButton 用来询问当前平台复选框指示器的真实位置。
        QStyleOptionButton option;
        // initStyleOption 会填入当前控件的选中、悬停、启用等状态。
        initStyleOption(&option);
        // indicator 是小方框区域，勾号必须画在这个矩形内部。
        const QRect indicator = style()->subElementRect(
            QStyle::SE_CheckBoxIndicator, &option, this);

        // 在当前控件表面绘制自定义勾号。
        QPainter painter(this);
        // 抗锯齿让斜线边缘更平滑。
        painter.setRenderHint(QPainter::Antialiasing);
        // 使用 HighlightedText 保证勾号在不同主题高亮色上都有对比度。
        painter.setPen(QPen(
            palette().color(QPalette::HighlightedText),
            2.1,
            Qt::SolidLine,
            Qt::RoundCap,
            Qt::RoundJoin));
        // QPainterPath 用三段点位构成一个标准勾号。
        QPainterPath checkPath;
        // 起点放在指示器左下区域。
        checkPath.moveTo(
            indicator.left() + indicator.width() * 0.24,
            indicator.top() + indicator.height() * 0.53);
        // 中间点是勾号最低点。
        checkPath.lineTo(
            indicator.left() + indicator.width() * 0.43,
            indicator.top() + indicator.height() * 0.72);
        // 终点放在右上区域，形成完整勾号。
        checkPath.lineTo(
            indicator.left() + indicator.width() * 0.78,
            indicator.top() + indicator.height() * 0.31);
        // 真正把勾号路径绘制到控件上。
        painter.drawPath(checkPath);
    }
};

// 从远程 AI 返回的 JSON 数组中提取字符串；如果为空则沿用本地 fallback。
QStringList jsonStringList(const QJsonValue &value, const QStringList &fallback)
{
    // result 保存清理后的字符串数组。
    QStringList result;
    // 远程模型应返回数组字段，非数组时 toArray 会得到空数组。
    const QJsonArray array = value.toArray();
    // 遍历数组项，只接收非空字符串。
    for (const QJsonValue &item : array) {
        // trimmed 去掉模型可能输出的前后空白。
        const QString text = item.toString().trimmed();
        // 空字符串不进入最终报告，避免显示空项目符号。
        if (!text.isEmpty()) {
            result.append(text);
        }
    }
    // 如果模型没有给出有效内容，就保留本地规则生成的结果。
    return result.isEmpty() ? fallback : result;
}

}

// 构造函数只负责创建长期对象、建立超时处理，然后交给 initUi 组装界面。
PersonIntroAiInsightPage::PersonIntroAiInsightPage(QWidget *parent)
    : QWidget(parent)
{
    // 网络管理器作为页面子对象，页面销毁时自动释放。
    m_networkManager = new QNetworkAccessManager(this);
    // 超时定时器同样挂到页面上，避免手工管理生命周期。
    m_requestTimeout = new QTimer(this);
    // 单次触发即可；每次远程请求都会重新 start。
    m_requestTimeout->setSingleShot(true);
    // 超时时主动 abort 当前 reply，最终仍走 finished 信号统一回退。
    connect(m_requestTimeout, &QTimer::timeout, this, [this]() {
        // 只有正在请求时才需要中止。
        if (m_activeReply != nullptr) {
            m_activeReply->abort();
        }
    });
    // 创建页面控件并生成第一次本地或远程解读。
    initUi();
}

void PersonIntroAiInsightPage::initUi()
{
    // 稳定对象名供父页面 QSS、测试和调试工具定位。
    setObjectName(QStringLiteral("PersonIntroAiInsightPage"));

    // 根布局垂直排列：页头、数据来源、报告正文。
    auto *layout = new QVBoxLayout(this);
    // 外层由 PersonIntroPage 控制留白，这里不再叠加边距。
    layout->setContentsMargins(0, 0, 0, 0);
    // 使用统一设计间距，和其他个人说明书子页保持节奏一致。
    layout->setSpacing(UiMetrics::SectionGap);
    // 顶部说明区。
    layout->addWidget(createHero());
    // 数据来源和操作按钮区。
    layout->addWidget(createSourcePanel());
    // 洞察报告展示区。
    layout->addWidget(createInsightReport());
    // 将内容推到顶部，窗口变高时不拉伸卡片。
    layout->addStretch();
    // 页面打开后立即基于当前 QSettings 生成一版解读。
    refreshInsight();
}

QWidget *PersonIntroAiInsightPage::createHero()
{
    // 页头使用卡片样式承载标题和状态，强调这是一个可生成的报告页。
    auto *hero = insightCard("AiInsightHero");
    // 水平布局：左侧标题说明，右侧生成状态。
    auto *layout = new QHBoxLayout(hero);
    // 内边距让卡片内容远离边框。
    layout->setContentsMargins(22, 18, 22, 18);
    // 标题区和状态区之间保持清晰间隔。
    layout->setSpacing(18);

    // copy 垂直堆叠标题和副标题。
    auto *copy = new QVBoxLayout;
    // 标题与副标题距离较小，形成一个文本组。
    copy->setSpacing(6);
    // 页面主标题。
    copy->addWidget(insightLabel(QStringLiteral("AI深度解读"), "AiInsightTitle"));
    // 副标题解释数据来源和页面目的。
    copy->addWidget(insightLabel(
        QStringLiteral("基于个人说明书内容，整理当前阶段的成长线索。"),
        "AiInsightSubtitle"));
    // 左侧文案占据主要宽度，避免状态文案挤压标题。
    layout->addLayout(copy, 1);

    // 状态标签会在生成、失败回退和保存时被持续更新。
    m_statusLabel = insightLabel(QStringLiteral("将按设置中的 AI 数据范围生成解读。"), "AiInsightStatus");
    // 状态放在右侧垂直居中，像一个轻量提示徽标。
    layout->addWidget(m_statusLabel, 0, Qt::AlignVCenter);
    // 返回完整页头卡片给 initUi。
    return hero;
}

QWidget *PersonIntroAiInsightPage::createSourcePanel()
{
    // 数据来源卡片让用户明确哪些本地资料会参与解读。
    auto *panel = insightCard("AiInsightSourcePanel");
    // 垂直布局：标题、复选框行、操作按钮行。
    auto *layout = new QVBoxLayout(panel);
    // 卡片内部留白与其他子页保持一致。
    layout->setContentsMargins(18, 16, 18, 16);
    // 各行之间留出呼吸感。
    layout->setSpacing(12);
    // 区块标题复用个人说明书的 SectionTitle 样式。
    layout->addWidget(insightLabel(QStringLiteral("数据来源"), "SectionTitle"));

    // sourceRow 横向排列四个授权来源。
    auto *sourceRow = new QHBoxLayout;
    // 复选框之间保持等距，便于扫描。
    sourceRow->setSpacing(12);
    // 顺序与 refreshInsight 中清空 context 的顺序一致，是一个隐含协议。
    const QStringList sources = {
        QStringLiteral("自我总览"),
        QStringLiteral("人生事迹"),
        QStringLiteral("价值观"),
        QStringLiteral("健康状态")
    };
    // 为每个来源创建一个可勾选控件，默认参与解读。
    for (const QString &source : sources) {
        // 自定义复选框保证不同主题下勾号都清晰可见。
        auto *check = new AiInsightCheckBox(source);
        // 稳定对象名供测试和 QSS 控制。
        check->setObjectName(QStringLiteral("AiInsightCheck"));
        // 默认全选，代表完整个人说明书参与本次解读。
        check->setChecked(true);
        // 手型光标强调可点击。
        check->setCursor(Qt::PointingHandCursor);
        // 保存到成员列表，refreshInsight 会按索引读取勾选状态。
        m_sourceChecks.append(check);
        // 加入来源行。
        sourceRow->addWidget(check);
    }
    // 右侧弹性空白避免复选框被拉伸。
    sourceRow->addStretch();
    // 把来源行放入卡片。
    layout->addLayout(sourceRow);

    // 操作按钮行承载生成、保存、重新生成三个动作。
    auto *actionRow = new QHBoxLayout;
    // 按钮间距保持紧凑。
    actionRow->setSpacing(10);
    // 生成按钮会触发本地或远程解读刷新。
    m_generateButton = insightButton(QStringLiteral("生成深度解读"), "PrimaryButton");
    // clicked 信号连接 refreshInsight，所有生成入口共用同一流程。
    connect(m_generateButton, &QPushButton::clicked, this, &PersonIntroAiInsightPage::refreshInsight);
    // 将主按钮放到按钮行最左侧。
    actionRow->addWidget(m_generateButton);
    // 保存按钮把当前结果写入 growthRecords/aiInsights。
    auto *saveButton = insightButton(QStringLiteral("保存到成长记录"), "SecondaryButton");
    // 保存逻辑委托给 saveCurrentInsight，避免按钮直接接触 QSettings。
    connect(saveButton, &QPushButton::clicked, this, &PersonIntroAiInsightPage::saveCurrentInsight);
    // 加入保存按钮。
    actionRow->addWidget(saveButton);
    // 重新生成按钮语义更轻，使用文字按钮样式。
    m_refreshButton = insightButton(QStringLiteral("重新生成"), "TextButton");
    // 重新生成与主生成按钮复用同一槽函数。
    connect(m_refreshButton, &QPushButton::clicked, this, &PersonIntroAiInsightPage::refreshInsight);
    // 加入重新生成按钮。
    actionRow->addWidget(m_refreshButton);
    // 右侧留白避免按钮铺满整行。
    actionRow->addStretch();
    // 把操作行加入来源卡片。
    layout->addLayout(actionRow);

    // 返回完整数据来源面板。
    return panel;
}

QWidget *PersonIntroAiInsightPage::createInsightReport()
{
    // 报告卡片承载当前主题、四类洞察和追问问题。
    auto *report = insightCard("AiInsightReport");
    // 报告内部使用垂直布局，由上到下阅读。
    auto *layout = new QVBoxLayout(report);
    // 内容留白保证长文本不会贴边。
    layout->setContentsMargins(18, 16, 18, 18);
    // 各信息组之间留出距离。
    layout->setSpacing(14);

    // 当前阶段主题是报告的总论。
    layout->addWidget(insightLabel(QStringLiteral("当前阶段主题"), "SectionTitle"));
    // 默认文本用于页面初始渲染；生成后会被 displayInsight 覆盖。
    m_stageTheme = insightLabel(
        QStringLiteral("你正在从“靠意志推动自己”转向“用更稳定的结构支持自己”。这个阶段的重点不是证明自己足够努力，而是让行动更容易开始、复盘更少自责。"),
        "AiInsightTheme");
    // 将主题正文加入报告。
    layout->addWidget(m_stageTheme);

    // 四张洞察卡使用 2x2 网格，便于并列比较。
    auto *grid = new QGridLayout;
    // 网格本身不需要额外外边距，交给报告卡片控制。
    grid->setContentsMargins(0, 0, 0, 0);
    // 水平与垂直间距保持一致。
    grid->setHorizontalSpacing(14);
    grid->setVerticalSpacing(14);
    // 第一张卡：行为模式。
    grid->addWidget(createInsightCard(
        QStringLiteral("反复出现的模式"),
        {
            QStringLiteral("计划越重要，开始前的压力越高。"),
            QStringLiteral("拖延之后容易把行为问题解释成自我问题。"),
            QStringLiteral("复盘时更容易看见不足，而不是看见证据。")
        }), 0, 0);
    // 第二张卡：价值冲突。
    grid->addWidget(createInsightCard(
        QStringLiteral("价值观冲突"),
        {
            QStringLiteral("想要长期稳定，也想快速看到确定结果。"),
            QStringLiteral("重视自我负责，但容易把负责变成苛责。"),
            QStringLiteral("需要独处恢复，又担心因此落后。")
        }), 0, 1);
    // 第三张卡：可能需求。
    grid->addWidget(createInsightCard(
        QStringLiteral("可能的内在需求"),
        {
            QStringLiteral("更安全的试错空间。"),
            QStringLiteral("更短、更清晰的行动入口。"),
            QStringLiteral("有人帮助你区分事实和评价。")
        }), 1, 0);
    // 第四张卡：可执行行动。
    grid->addWidget(createInsightCard(
        QStringLiteral("下一步小行动"),
        {
            QStringLiteral("每天只选一个十分钟入口任务。"),
            QStringLiteral("复盘时先写一条已发生的成长证据。"),
            QStringLiteral("把“我又拖延了”改写成“我卡在了哪一步”。")
        }), 1, 1);
    // 将四宫格加入报告。
    layout->addLayout(grid);

    // 继续观察问题作为报告末尾的追问区。
    auto *questions = insightCard("AiInsightQuestionPanel");
    // 追问区内部垂直排列标题和问题行。
    auto *questionLayout = new QVBoxLayout(questions);
    // 追问区略小的内边距，让它比主报告卡更轻。
    questionLayout->setContentsMargins(14, 12, 14, 12);
    // 问题行之间保持紧凑。
    questionLayout->setSpacing(8);
    // 追问区标题。
    questionLayout->addWidget(insightLabel(QStringLiteral("继续观察的问题"), "AiInsightCardTitle"));
    // 默认问题会被生成结果覆盖或保留。
    questionLayout->addWidget(createQuestionRow(QStringLiteral("最近哪类任务最容易触发自责？")));
    questionLayout->addWidget(createQuestionRow(QStringLiteral("什么情况下，你更容易自然地开始行动？")));
    questionLayout->addWidget(createQuestionRow(QStringLiteral("哪些恢复方式是真的有效，而不是只是暂时逃开？")));
    // 将追问区放到报告尾部。
    layout->addWidget(questions);

    // 返回完整报告卡片。
    return report;
}

QWidget *PersonIntroAiInsightPage::createInsightCard(
    const QString &title,
    const QStringList &items)
{
    // 单张洞察卡片用于展示某一类结构化结论。
    auto *card = insightCard("AiInsightCard");
    // 卡片内部垂直排列标题和多条项目。
    auto *layout = new QVBoxLayout(card);
    // 设置内边距，保证项目符号列表有足够阅读空间。
    layout->setContentsMargins(14, 12, 14, 12);
    // 标题和正文之间保持统一间距。
    layout->setSpacing(8);
    // 卡片标题，例如“反复出现的模式”。
    layout->addWidget(insightLabel(title, "AiInsightCardTitle"));
    // 初始 items 是默认展示内容，生成后会被对应标签列表更新。
    for (const QString &item : items) {
        // 每条内容加项目符号，形成清晰的列表阅读结构。
        auto *label = insightLabel(QStringLiteral("• %1").arg(item), "AiInsightBody");
        // 根据标题把标签指针放进对应列表，displayInsight 才知道该刷新哪组。
        if (title == QStringLiteral("反复出现的模式")) {
            m_patternLabels.append(label);
        } else if (title == QStringLiteral("价值观冲突")) {
            m_conflictLabels.append(label);
        } else if (title == QStringLiteral("可能的内在需求")) {
            m_needLabels.append(label);
        } else if (title == QStringLiteral("下一步小行动")) {
            m_actionLabels.append(label);
        }
        // 将该条正文加入卡片布局。
        layout->addWidget(label);
    }
    // 卡片内容较少时保持顶部对齐。
    layout->addStretch();
    // 返回完整洞察卡片。
    return card;
}

QWidget *PersonIntroAiInsightPage::createQuestionRow(const QString &text)
{
    // 每个追问单独放在一行卡片中，便于视觉上逐条阅读。
    auto *row = insightCard("AiInsightQuestionRow");
    // 行内部只放一个可换行标签。
    auto *layout = new QHBoxLayout(row);
    // 问题行的内边距比普通卡片更轻。
    layout->setContentsMargins(10, 7, 10, 7);
    // 预留间距，未来可扩展图标或操作按钮。
    layout->setSpacing(8);
    // 创建问题文本标签。
    auto *label = insightLabel(text, "AiInsightBody");
    // 保存标签指针，生成结果回来时可以覆盖问题文本。
    m_questionLabels.append(label);
    // 将问题标签加入行布局。
    layout->addWidget(label);
    // 返回完整问题行。
    return row;
}

void PersonIntroAiInsightPage::refreshInsight()
{
    // 读取设置页中的 AI 数据范围和 API 配置。
    const SettingsState state = SettingsStore().load();
    // AiEngine 负责从 QSettings 汇总个人说明书上下文。
    AiContextSnapshot context = AiEngine().collectContext(state.aiScopeIndex);
    // 如果设置允许读取数据，再根据本页复选框进一步裁剪来源。
    if (context.available) {
        // 至少要有一个来源被勾选，否则没有足够上下文生成解读。
        const bool anySourceChecked = std::any_of(
            m_sourceChecks.cbegin(),
            m_sourceChecks.cend(),
            [](const QCheckBox *check) { return check->isChecked(); });
        // 全部取消时，把 context 标记为不可用，并给出页面提示。
        if (!anySourceChecked) {
            context.available = false;
            context.blockedReason = QStringLiteral("请至少选择一个数据来源。");
        } else {
            // 第 0 项对应“自我总览”：心情、重点、行动、证据和手册。
            if (m_sourceChecks.size() > 0 && !m_sourceChecks[0]->isChecked()) {
                context.mood.clear();
                context.focus.clear();
                context.action.clear();
                context.evidence.clear();
                context.manualNotes.clear();
            }
            // 第 1 项对应“人生事迹”：清空故事标题和学习线索。
            if (m_sourceChecks.size() > 1 && !m_sourceChecks[1]->isChecked()) {
                context.storyTitles.clear();
            }
            // 第 2 项对应“价值观”：清空价值选择、证据、冲突和宣言。
            if (m_sourceChecks.size() > 2 && !m_sourceChecks[2]->isChecked()) {
                context.selectedValues.clear();
                context.valueEvidence.clear();
                context.valueConflicts.clear();
                context.valueDeclaration.clear();
            }
            // 第 3 项对应“健康状态”：清空健康均分、恢复行动和健康手册。
            if (m_sourceChecks.size() > 3 && !m_sourceChecks[3]->isChecked()) {
                context.healthAverage = 0;
                context.recoveryActions.clear();
                context.healthManual.clear();
            }
        }
    }
    // 无论是否调用远程 AI，都先生成本地规则 fallback，保证页面可用。
    const AiDeepInsight fallback = AiEngine().generateDeepInsight(context);
    // 再次读取设置，拿到最新 API Key 和模型名。
    const SettingsState settings = SettingsStore().load();
    // 没有 API Key 或上下文不可用时，直接展示本地解读。
    if (settings.aiApiKey.trimmed().isEmpty() || !context.available) {
        // 当前结果更新为 fallback，保存按钮也会保存这份内容。
        m_currentInsight = fallback;
        // 把结构化结果写入页面标签。
        displayInsight(m_currentInsight);
        // 当仅仅是缺少 API Key 时，明确告知用户使用的是本地解读。
        if (settings.aiApiKey.trimmed().isEmpty()) {
            m_statusLabel->setText(QStringLiteral("未配置 API Key，已使用本地深度解读。"));
        }
        // 本地路径已经完成，不再发网络请求。
        return;
    }
    // 配置了 API Key 且数据可用时，尝试请求远程真实 AI。
    startRemoteInsight(context, fallback);
}

void PersonIntroAiInsightPage::startRemoteInsight(
    const AiContextSnapshot &context,
    const AiDeepInsight &fallback)
{
    // 防止用户连续点击造成并发请求覆盖状态。
    if (m_activeReply != nullptr) {
        m_statusLabel->setText(QStringLiteral("上一条解读还在生成中，请稍等。"));
        return;
    }

    // 读取 API Key 和模型配置。
    const SettingsState settings = SettingsStore().load();
    // 保存 fallback，远程失败时 handleRemoteInsightFinished 会回退到它。
    m_pendingFallback = fallback;
    // 更新状态，让用户知道正在走真实 AI 路径。
    m_statusLabel->setText(QStringLiteral("正在请求真实 AI 生成深度解读…"));
    // 请求期间禁用生成按钮，避免重复提交。
    if (m_generateButton != nullptr) {
        m_generateButton->setEnabled(false);
        m_generateButton->setText(QStringLiteral("生成中…"));
    }
    // 请求期间禁用轻量刷新按钮。
    if (m_refreshButton != nullptr) {
        m_refreshButton->setEnabled(false);
    }

    // messages 是聊天模型接口要求的消息数组。
    QJsonArray messages;
    // system 消息定义输出角色和 JSON 字段格式。
    messages.append(QJsonObject{
        {QStringLiteral("role"), QStringLiteral("system")},
        {QStringLiteral("content"),
         QStringLiteral("你是个人成长系统的深度解读助手。请基于用户授权的本地个人说明书摘要生成中文 JSON，字段为 stageTheme、repeatedPatterns、valueConflicts、possibleNeeds、nextActions、reflectionQuestions、sourceSummary。数组字段各 3 条。")}
    });
    // user 消息放入由 contextPrompt 生成的授权上下文摘要。
    messages.append(QJsonObject{
        {QStringLiteral("role"), QStringLiteral("user")},
        {QStringLiteral("content"), contextPrompt(context)}
    });

    // body 是发送给 DeepSeek chat completions 接口的 JSON 请求体。
    QJsonObject body;
    // 如果设置页没填模型名，就使用默认 deepseek-chat。
    body.insert(QStringLiteral("model"), settings.aiModel.trimmed().isEmpty()
        ? QStringLiteral("deepseek-chat")
        : settings.aiModel.trimmed());
    // 写入消息数组。
    body.insert(QStringLiteral("messages"), messages);
    // 较低 temperature 让报告更稳定、适合持久化。
    body.insert(QStringLiteral("temperature"), 0.45);

    // 创建 HTTPS 请求对象，目标是 DeepSeek 兼容接口。
    QNetworkRequest request(QUrl(QStringLiteral("https://api.deepseek.com/chat/completions")));
    // 告诉服务器请求体是 JSON。
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    // Authorization 使用 Bearer Token，Key 来自设置页。
    request.setRawHeader("Authorization", QStringLiteral("Bearer %1")
        .arg(settings.aiApiKey.trimmed()).toUtf8());

    // 发起 POST，请求体使用紧凑 JSON，减少网络传输体积。
    m_activeReply = m_networkManager->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    // 无论成功、失败还是 abort，都由 finished 统一收口处理。
    connect(m_activeReply, &QNetworkReply::finished, this, &PersonIntroAiInsightPage::handleRemoteInsightFinished);
    // 20 秒超时保护，避免界面一直停在生成中。
    m_requestTimeout->start(20000);
}

void PersonIntroAiInsightPage::handleRemoteInsightFinished()
{
    // 取出当前 reply，并立即清空成员，表示请求生命周期已经结束。
    QNetworkReply *reply = m_activeReply;
    // 清空活动请求指针，允许下一次生成。
    m_activeReply = nullptr;
    // 请求结束后关闭超时定时器。
    m_requestTimeout->stop();
    // 恢复主生成按钮状态。
    if (m_generateButton != nullptr) {
        m_generateButton->setEnabled(true);
        m_generateButton->setText(QStringLiteral("生成深度解读"));
    }
    // 恢复重新生成按钮状态。
    if (m_refreshButton != nullptr) {
        m_refreshButton->setEnabled(true);
    }
    // 理论上 finished 一定来自 reply；这里做空指针保护。
    if (reply == nullptr) {
        return;
    }

    // 先读取响应体，避免 deleteLater 后再访问数据。
    const QByteArray payload = reply->readAll();
    // Qt 网络错误码为 NoError 才算请求成功。
    const bool success = reply->error() == QNetworkReply::NoError;
    // reply 由 Qt 稍后释放，避免在信号回调中直接 delete。
    reply->deleteLater();
    // 网络失败或超时 abort 时，回退到本地规则解读。
    if (!success) {
        m_currentInsight = m_pendingFallback;
        displayInsight(m_currentInsight);
        m_statusLabel->setText(QStringLiteral("真实 AI 请求失败或超时，已使用本地深度解读。"));
        return;
    }

    // 解析接口根 JSON。
    const QJsonObject root = QJsonDocument::fromJson(payload).object();
    // DeepSeek/OpenAI 兼容接口的正文在 choices[0].message.content。
    const QJsonArray choices = root.value(QStringLiteral("choices")).toArray();
    // 如果 choices 为空，则 content 为空，后续会自然沿用 fallback。
    const QString content = choices.isEmpty()
        ? QString()
        : choices.at(0).toObject()
              .value(QStringLiteral("message")).toObject()
              .value(QStringLiteral("content")).toString();
    // 期望模型直接返回 JSON 字符串；解析失败会得到空对象。
    const QJsonObject object = QJsonDocument::fromJson(content.toUtf8()).object();
    // 先以 fallback 为基础，远程只覆盖成功解析到的字段。
    AiDeepInsight insight = m_pendingFallback;
    // 非空对象表示模型至少返回了可解析结构。
    if (!object.isEmpty()) {
        // 当前阶段主题是单个字符串字段。
        insight.stageTheme = object.value(QStringLiteral("stageTheme")).toString(insight.stageTheme);
        // 下面的数组字段使用 jsonStringList，空数组时保留 fallback。
        insight.repeatedPatterns = jsonStringList(
            object.value(QStringLiteral("repeatedPatterns")),
            insight.repeatedPatterns);
        insight.valueConflicts = jsonStringList(
            object.value(QStringLiteral("valueConflicts")),
            insight.valueConflicts);
        insight.possibleNeeds = jsonStringList(
            object.value(QStringLiteral("possibleNeeds")),
            insight.possibleNeeds);
        insight.nextActions = jsonStringList(
            object.value(QStringLiteral("nextActions")),
            insight.nextActions);
        insight.reflectionQuestions = jsonStringList(
            object.value(QStringLiteral("reflectionQuestions")),
            insight.reflectionQuestions);
        // sourceSummary 用于页头状态，缺失时给出真实 AI 成功的默认提示。
        insight.sourceSummary = object.value(QStringLiteral("sourceSummary")).toString(
            QStringLiteral("真实 AI 已基于授权的个人说明书数据生成。"));
    }
    // 保存当前结果，后续“保存到成长记录”会使用它。
    m_currentInsight = insight;
    // 把解析结果刷新到页面。
    displayInsight(m_currentInsight);
}

QString PersonIntroAiInsightPage::contextPrompt(const AiContextSnapshot &context) const
{
    // parts 按行保存上下文，最终拼成一个简洁中文 prompt。
    QStringList parts;
    // 写明设置页选择的数据读取范围，让模型理解上下文是摘要还是详细内容。
    parts.append(QStringLiteral("读取范围：%1").arg(context.detailed
        ? QStringLiteral("摘要、标签和详细内容")
        : QStringLiteral("记录摘要")));
    // 今日心情来自 personIntro/checkIn/mood。
    if (!context.mood.isEmpty()) {
        parts.append(QStringLiteral("今日状态：%1").arg(context.mood));
    }
    // 近期重点来自 personIntro/checkIn/focus。
    if (!context.focus.isEmpty()) {
        parts.append(QStringLiteral("近期重点：%1").arg(context.focus));
    }
    // 下一步行动来自 personIntro/action/text。
    if (!context.action.isEmpty()) {
        parts.append(QStringLiteral("下一步行动：%1").arg(context.action));
    }
    // 成长证据来自 personIntro/evidence，多个条目用分号连接。
    if (!context.evidence.isEmpty()) {
        parts.append(QStringLiteral("成长证据：%1").arg(context.evidence.join(QStringLiteral("；"))));
    }
    // 自我说明来自个人说明书总览页的手册字段。
    if (!context.manualNotes.isEmpty()) {
        parts.append(QStringLiteral("自我说明：%1").arg(context.manualNotes.join(QStringLiteral("；"))));
    }
    // 人生事迹来自 personIntro/story/events 的标题、经过或收获。
    if (!context.storyTitles.isEmpty()) {
        parts.append(QStringLiteral("人生事迹：%1").arg(context.storyTitles.join(QStringLiteral("；"))));
    }
    // 价值观来自 personIntro/values/selected。
    if (!context.selectedValues.isEmpty()) {
        parts.append(QStringLiteral("价值观：%1").arg(context.selectedValues.join(QStringLiteral("、"))));
    }
    // 价值冲突来自 personIntro/values/conflicts。
    if (!context.valueConflicts.isEmpty()) {
        parts.append(QStringLiteral("价值冲突：%1").arg(context.valueConflicts.join(QStringLiteral("；"))));
    }
    // 健康均分由 AiEngine 汇总健康页四项评分。
    if (context.healthAverage > 0) {
        parts.append(QStringLiteral("健康均分：%1/10").arg(context.healthAverage));
    }
    // 恢复行动来自 personIntro/health/recovery。
    if (!context.recoveryActions.isEmpty()) {
        parts.append(QStringLiteral("恢复行动：%1").arg(context.recoveryActions.join(QStringLiteral("；"))));
    }
    // 用换行组织 prompt，便于模型按字段理解。
    return parts.join(QStringLiteral("\n"));
}

void PersonIntroAiInsightPage::saveCurrentInsight()
{
    // 如果页面还没有结果，先触发一次生成，保证保存不写空记录。
    if (m_currentInsight.stageTheme.trimmed().isEmpty()) {
        refreshInsight();
    }
    // 持久化逻辑集中在 AiEngine，写入 growthRecords/aiInsights。
    AiEngine().saveDeepInsight(m_currentInsight);
    // 给用户保存成功反馈。
    m_statusLabel->setText(QStringLiteral("已保存到成长记录。"));
}

void PersonIntroAiInsightPage::displayInsight(const AiDeepInsight &insight)
{
    // 顶部主题正文直接替换为生成结果。
    m_stageTheme->setText(insight.stageTheme);
    // 四组洞察列表分别更新到对应卡片。
    setLabelList(m_patternLabels, insight.repeatedPatterns);
    setLabelList(m_conflictLabels, insight.valueConflicts);
    setLabelList(m_needLabels, insight.possibleNeeds);
    setLabelList(m_actionLabels, insight.nextActions);
    // 继续观察问题更新到追问区。
    setLabelList(m_questionLabels, insight.reflectionQuestions);
    // sourceSummary 优先作为状态提示；为空时显示通用生成成功文案。
    m_statusLabel->setText(insight.sourceSummary.isEmpty()
        ? QStringLiteral("已生成解读。")
        : insight.sourceSummary);
}

void PersonIntroAiInsightPage::setLabelList(
    const QList<QLabel *> &labels,
    const QStringList &items)
{
    // labels 数量固定由 UI 初始卡片决定，items 来自本地或远程生成结果。
    for (int index = 0; index < labels.size(); ++index) {
        // 有对应内容时显示项目符号，没有内容时清空文本。
        labels[index]->setText(index < items.size()
            ? QStringLiteral("• %1").arg(items[index])
            : QString());
        // 超出生成结果数量的标签隐藏，避免空项目占位。
        labels[index]->setVisible(index < items.size());
    }
}
