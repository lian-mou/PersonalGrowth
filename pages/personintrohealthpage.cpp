#include "personintrohealthpage.h"
#include "../personintropage_p.h"
#include "personintrohealthcontrols_p.h"

// 健康页聚合主观评分、健康底线、恢复行动和个人恢复说明。
PersonIntroHealthPage::PersonIntroHealthPage(QWidget *parent)
    : QWidget(parent)
{
    // 构造时加载手册与历史数据，评分变化后只进行局部摘要更新。
    auto *layout = new QVBoxLayout(this);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(0, 0, 0, 0);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(createContent());
}

// 计算或读取本步骤需要的 hasContent，供后续判断和界面更新使用。
bool PersonIntroHealthPage::hasContent() const
{
    // 至少存在一次健康快照且手册填写两项，才视为专题达到完成标准。
    const QJsonArray history = QJsonDocument::fromJson(profileSettings().value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/health/history")).toByteArray()).array();
    // 计算、读取或保存当前步骤所需的数据到 completedManuals。
    int completedManuals = 0;
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (auto *edit : m_healthManualEdits) {
        completedManuals += edit->toPlainText().trimmed().isEmpty() ? 0 : 1;
    }
    // 将当前计算或创建结果返回给调用方。
    return !history.isEmpty() && completedManuals >= 2;
}

QWidget *PersonIntroHealthPage::createContent()
{
    // 页面控件一次创建，滑块变化只更新摘要，保存后才写入历史。
    auto settings = profileSettings();
    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *page = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    page->setObjectName("HealthPage");
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *pageLayout = new QVBoxLayout(page);
    // 设置布局内边距，控制内容与容器边缘的留白。
    pageLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    pageLayout->setSpacing(14);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *hero = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    hero->setObjectName("HealthHero");
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *heroLayout = new QHBoxLayout(hero);
    // 设置布局内边距，控制内容与容器边缘的留白。
    heroLayout->setContentsMargins(20, 17, 20, 17);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    heroLayout->setSpacing(20);

    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *heroCopy = new QVBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    heroCopy->setSpacing(3);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    heroCopy->addWidget(makeLabel(QStringLiteral("身体状态工作台"), "HealthTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    heroCopy->addWidget(makeLabel(
        QStringLiteral("先看见今天的信号，再选择一个真实可行的照顾动作。"),
        "BodyText"));
    // 把子布局加入当前布局，形成分层的界面结构。
    heroLayout->addLayout(heroCopy, 1);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *scoreBlock = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    scoreBlock->setObjectName("HealthScoreBlock");
    // 固定控件尺寸，避免内容变化引起布局抖动。
    scoreBlock->setFixedSize(252, 64);
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *scoreLayout = new QHBoxLayout(scoreBlock);
    // 设置布局内边距，控制内容与容器边缘的留白。
    scoreLayout->setContentsMargins(12, 8, 12, 8);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    scoreLayout->setSpacing(11);
    // 更新成员 m_healthScore，供后续事件回调持续使用。
    m_healthScore = makeLabel(QStringLiteral("7.0"), "HealthScore");
    // 启用文字自动换行，避免长文本被截断。
    m_healthScore->setWordWrap(false);
    // 固定控件尺寸，避免内容变化引起布局抖动。
    m_healthScore->setFixedSize(58, 48);
    // 设置内容对齐方式，保证文字或图形位置统一。
    m_healthScore->setAlignment(Qt::AlignCenter);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    scoreLayout->addWidget(m_healthScore);

    // 创建 QFrame 对象，并保存引用供后续配置和布局使用。
    auto *scoreDivider = new QFrame;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    scoreDivider->setObjectName("HealthScoreDivider");
    // 移除滚动区域默认边框，使页面视觉保持简洁。
    scoreDivider->setFrameShape(QFrame::VLine);
    // 固定控件尺寸，避免内容变化引起布局抖动。
    scoreDivider->setFixedSize(1, 34);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    scoreLayout->addWidget(scoreDivider, 0, Qt::AlignVCenter);

    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *scoreCopy = new QVBoxLayout;
    // 设置布局内边距，控制内容与容器边缘的留白。
    scoreCopy->setContentsMargins(0, 2, 0, 2);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    scoreCopy->setSpacing(0);
    // 更新成员 m_healthState，供后续事件回调持续使用。
    m_healthState = makeLabel(QStringLiteral("状态平稳"), "HealthState");
    // 更新成员 m_healthGuidance，供后续事件回调持续使用。
    m_healthGuidance = makeLabel(QStringLiteral("保持节律即可"), "HealthGuidance");
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (auto *label : {m_healthState, m_healthGuidance}) {
        // 启用文字自动换行，避免长文本被截断。
        label->setWordWrap(false);
        // 固定控件尺寸，避免内容变化引起布局抖动。
        label->setFixedSize(146, 22);
        // 设置尺寸策略，控制控件在布局中的伸缩方式。
        label->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    }
    // 设置内容对齐方式，保证文字或图形位置统一。
    m_healthState->setAlignment(Qt::AlignLeft | Qt::AlignBottom);
    // 设置内容对齐方式，保证文字或图形位置统一。
    m_healthGuidance->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    scoreCopy->addWidget(m_healthState);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    scoreCopy->addWidget(m_healthGuidance);
    // 把子布局加入当前布局，形成分层的界面结构。
    scoreLayout->addLayout(scoreCopy);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    heroLayout->addWidget(scoreBlock);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    pageLayout->addWidget(hero);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *topRow = new QWidget;
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *topLayout = new QHBoxLayout(topRow);
    // 设置布局内边距，控制内容与容器边缘的留白。
    topLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    topLayout->setSpacing(14);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *checkInCard = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    checkInCard->setObjectName("HealthCard");
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *checkInLayout = new QVBoxLayout(checkInCard);
    // 设置布局内边距，控制内容与容器边缘的留白。
    checkInLayout->setContentsMargins(18, 16, 18, 16);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    checkInLayout->setSpacing(11);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    checkInLayout->addWidget(makeLabel(QStringLiteral("今日状态"), "CardTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    checkInLayout->addWidget(makeLabel(
        QStringLiteral("拖动刻度记录主观感受，1 表示需要优先休息，10 表示精力充足。"),
        "HealthHelper"));

    // 计算、读取或保存当前步骤所需的数据到 metricNames。
    const QStringList metricNames = {
        QStringLiteral("精力"), QStringLiteral("睡眠"), QStringLiteral("身体舒适度"),
        QStringLiteral("情绪稳定度")
    };
    // 计算、读取或保存当前步骤所需的数据到 metricKeys。
    const QStringList metricKeys = {
        QStringLiteral("energy"), QStringLiteral("sleep"), QStringLiteral("comfort"),
        QStringLiteral("mood")
    };
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int index = 0; index < metricNames.size(); ++index) {
        // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
        auto *row = new QWidget;
        // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
        row->setObjectName("HealthMetricRow");
        // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
        auto *rowLayout = new QHBoxLayout(row);
        // 设置布局内边距，控制内容与容器边缘的留白。
        rowLayout->setContentsMargins(0, 0, 0, 0);
        // 设置布局中相邻元素的间距，保持视觉节奏一致。
        rowLayout->setSpacing(10);
        // 计算、读取或保存当前步骤所需的数据到 name。
        auto *name = makeLabel(metricNames[index], "HealthMetricName");
        // 固定控件尺寸，避免内容变化引起布局抖动。
        name->setFixedWidth(82);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        rowLayout->addWidget(name);
        // 创建 StableHealthSlider 对象，并保存引用供后续配置和布局使用。
        auto *slider = new StableHealthSlider;
        // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
        slider->setObjectName("HealthSlider");
        // 设置控件允许的最小值和最大值范围。
        slider->setRange(1, 10);
        // 设置键盘或滚轮每次调整的数值步长。
        slider->setSingleStep(1);
        // 调用 setPageStep 设置控件属性，使其符合当前交互或视觉要求。
        slider->setPageStep(1);
        // 更新控件数值，使进度或评分显示最新计算结果。
        slider->setValue(settings.value(
            // 指定当前界面文案、对象键或持久化配置键。
            QStringLiteral("personIntro/health/%1").arg(metricKeys[index]), 7).toInt());
        // 设置动态属性，用于保存业务元数据或驱动 QSS 状态样式。
        slider->setProperty("metricKey", metricKeys[index]);
        // 调用 setAccessibleName 设置控件属性，使其符合当前交互或视觉要求。
        slider->setAccessibleName(metricNames[index]);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        rowLayout->addWidget(slider, 1);
        // 实现 number，完成该类对应的业务步骤。
        auto *value = makeLabel(QString::number(slider->value()), "HealthMetricValue");
        // 设置内容对齐方式，保证文字或图形位置统一。
        value->setAlignment(Qt::AlignCenter);
        // 固定控件尺寸，避免内容变化引起布局抖动。
        value->setFixedWidth(31);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        rowLayout->addWidget(value);
        // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
        connect(slider, &QSlider::valueChanged, this, [this, value](int score) {
            // 更新控件显示文本，使界面反映最新业务状态。
            value->setText(QString::number(score));
            // 根据当前四项评分重新计算健康摘要。
            updateHealthSummary();
            // 指定当前界面文案、对象键或持久化配置键。
            setStatus(m_healthStatus, QStringLiteral("状态有变化，记得保存"));
        });
        // 把当前数据加入集合，并保持业务要求的顺序。
        m_healthSliders.append(slider);
        // 把当前数据加入集合，并保持业务要求的顺序。
        m_healthSliderValues.append(value);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        checkInLayout->addWidget(row);
    }
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *checkInFooter = new QHBoxLayout;
    // 更新成员 m_healthStatus，供后续事件回调持续使用。
    m_healthStatus = makeLabel(QStringLiteral("今天还没有新的记录"), "InlineStatus");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    checkInFooter->addWidget(m_healthStatus, 1);
    // 计算、读取或保存当前步骤所需的数据到 saveSnapshot。
    auto *saveSnapshot = makeButton(QStringLiteral("保存今日状态"), "PrimaryButton");

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(saveSnapshot, &QPushButton::clicked, this, &PersonIntroHealthPage::saveHealthSnapshot);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    checkInFooter->addWidget(saveSnapshot);
    // 把子布局加入当前布局，形成分层的界面结构。
    checkInLayout->addLayout(checkInFooter);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    topLayout->addWidget(checkInCard, 3);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *recoveryCard = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    recoveryCard->setObjectName("HealthCard");
    // 设置控件最小尺寸，保证内容在较小窗口中仍可阅读。
    recoveryCard->setMinimumWidth(278);
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *recoveryLayout = new QVBoxLayout(recoveryCard);
    // 设置布局内边距，控制内容与容器边缘的留白。
    recoveryLayout->setContentsMargins(18, 16, 18, 16);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    recoveryLayout->setSpacing(9);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    recoveryLayout->addWidget(makeLabel(QStringLiteral("今天怎样照顾自己"), "CardTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    recoveryLayout->addWidget(makeLabel(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("选择一到两项，作为今天的恢复优先级。"), "HealthHelper"));
    // 计算、读取或保存当前步骤所需的数据到 recoveryOptions。
    const QStringList recoveryOptions = {
        QStringLiteral("提前 30 分钟结束工作"),
        QStringLiteral("散步或舒展 15 分钟"),
        QStringLiteral("按时吃一顿完整的饭"),
        QStringLiteral("减少一项非必要安排")
    };
    // 计算、读取或保存当前步骤所需的数据到 selectedRecovery。
    const QStringList selectedRecovery = settings.value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/health/recovery")).toStringList();
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (const QString &option : recoveryOptions) {
        // 计算、读取或保存当前步骤所需的数据到 button。
        auto *button = makeButton(option, "HealthRecoveryButton");
        // 允许按钮保存选中状态，用于标签或模式选择。
        button->setCheckable(true);
        // 设置动态属性，用于保存业务元数据或驱动 QSS 状态样式。
        button->setProperty("optionText", option);
        // 同步控件选中状态，使视觉状态与业务数据保持一致。
        button->setChecked(selectedRecovery.contains(option));
        // 更新控件显示文本，使界面反映最新业务状态。
        button->setText(button->isChecked()
            ? QStringLiteral("✓  %1").arg(option)
            : option);
        // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
        connect(button, &QPushButton::toggled, this, [this, button](bool checked) {
            // 计算、读取或保存当前步骤所需的数据到 optionText。
            const QString optionText = button->property("optionText").toString();
            // 判断“checked”是否成立，成立时执行该分支。
            if (checked) {
                // 计算、读取或保存当前步骤所需的数据到 checkedCount。
                int checkedCount = 0;
                // 遍历当前数据集合，对每个元素执行相同处理。
                for (auto *item : m_healthRecoveryButtons) {
                    checkedCount += item->isChecked() ? 1 : 0;
                }
                // 判断“checkedCount > 2”是否成立，成立时执行该分支。
                if (checkedCount > 2) {
                    // 调用 blockSignals 完成本步骤对应的数据处理或界面更新。
                    button->blockSignals(true);
                    // 同步控件选中状态，使视觉状态与业务数据保持一致。
                    button->setChecked(false);
                    // 调用 blockSignals 完成本步骤对应的数据处理或界面更新。
                    button->blockSignals(false);
                    // 更新控件显示文本，使界面反映最新业务状态。
                    button->setText(optionText);
                    // 指定当前界面文案、对象键或持久化配置键。
                    setStatus(m_healthStatus, QStringLiteral("今天先保留两个恢复动作"), true);
                    // 将当前计算或创建结果返回给调用方。
                    return;
                }
            }
            // 更新控件显示文本，使界面反映最新业务状态。
            button->setText(checked
                ? QStringLiteral("✓  %1").arg(optionText)
                : optionText);
            // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
            QStringList selected;
            // 遍历当前数据集合，对每个元素执行相同处理。
            for (auto *item : m_healthRecoveryButtons) {
                // 判断“item->isChecked()”是否成立，成立时执行该分支。
                if (item->isChecked()) {
                    // 把当前数据加入集合，并保持业务要求的顺序。
                    selected.append(item->property("optionText").toString());
                }
            }
            // 获取个人说明书统一设置对象，并保存到 currentSettings。
            auto currentSettings = profileSettings();
            // 更新控件数值，使进度或评分显示最新计算结果。
            currentSettings.setValue(QStringLiteral("personIntro/health/recovery"), selected);
            // 立即同步本地设置，确保最新修改已经写入存储介质。
            currentSettings.sync();
            setStatus(
                m_healthStatus,
                // 指定当前界面文案、对象键或持久化配置键。
                selected.isEmpty() ? QStringLiteral("还没有选择恢复动作")
                                   : QStringLiteral("今日照顾计划已更新"));
        });
        // 把当前数据加入集合，并保持业务要求的顺序。
        m_healthRecoveryButtons.append(button);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        recoveryLayout->addWidget(button);
    }
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    recoveryLayout->addStretch();
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    topLayout->addWidget(recoveryCard, 2);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    pageLayout->addWidget(topRow);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *middleRow = new QWidget;
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *middleLayout = new QHBoxLayout(middleRow);
    // 设置布局内边距，控制内容与容器边缘的留白。
    middleLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    middleLayout->setSpacing(14);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *rhythmCard = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    rhythmCard->setObjectName("HealthCard");
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *rhythmLayout = new QVBoxLayout(rhythmCard);
    // 设置布局内边距，控制内容与容器边缘的留白。
    rhythmLayout->setContentsMargins(18, 16, 18, 16);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    rhythmLayout->setSpacing(9);
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *rhythmHeader = new QHBoxLayout;
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    rhythmHeader->addWidget(makeLabel(QStringLiteral("近 7 日节律"), "CardTitle"));
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    rhythmHeader->addStretch();
    // 更新成员 m_healthRhythmMeta，供后续事件回调持续使用。
    m_healthRhythmMeta = makeLabel(QStringLiteral("等待记录"), "HealthRhythmMeta");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    rhythmHeader->addWidget(m_healthRhythmMeta);
    // 把子布局加入当前布局，形成分层的界面结构。
    rhythmLayout->addLayout(rhythmHeader);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    rhythmLayout->addWidget(makeLabel(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("趋势只用于观察变化，不代表医学判断。"), "HealthHelper"));
    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *rhythmList = new QWidget;
    // 创建 QVBoxLayout 对象，交由 Qt 父子对象机制管理生命周期。
    m_healthRhythmLayout = new QVBoxLayout(rhythmList);
    // 设置布局内边距，控制内容与容器边缘的留白。
    m_healthRhythmLayout->setContentsMargins(0, 2, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    m_healthRhythmLayout->setSpacing(7);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    rhythmLayout->addWidget(rhythmList);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    middleLayout->addWidget(rhythmCard, 3);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *baselineCard = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    baselineCard->setObjectName("HealthCard");
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *baselineLayout = new QVBoxLayout(baselineCard);
    // 设置布局内边距，控制内容与容器边缘的留白。
    baselineLayout->setContentsMargins(18, 16, 18, 16);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    baselineLayout->setSpacing(8);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    baselineLayout->addWidget(makeLabel(QStringLiteral("今天的健康底线"), "CardTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    baselineLayout->addWidget(makeLabel(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("不是追求满分，只确认最基本的照顾有没有发生。"), "HealthHelper"));
    // 计算、读取或保存当前步骤所需的数据到 baselineOptions。
    const QStringList baselineOptions = {
        QStringLiteral("喝够水"), QStringLiteral("吃正餐"),
        QStringLiteral("离开屏幕活动"), QStringLiteral("留出安静睡眠时间")
    };
    // 计算、读取或保存当前步骤所需的数据到 checkedBaseline。
    const QStringList checkedBaseline = settings.value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/health/baseline")).toStringList();
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (const QString &option : baselineOptions) {
        // 创建 HealthCheckBox 对象，并保存引用供后续配置和布局使用。
        auto *check = new HealthCheckBox(option);
        // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
        check->setObjectName("HealthBaselineCheck");
        // 同步控件选中状态，使视觉状态与业务数据保持一致。
        check->setChecked(checkedBaseline.contains(option));
        // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
        connect(check, &QCheckBox::toggled, this, [this](bool) {
            // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
            QStringList checked;
            // 遍历当前数据集合，对每个元素执行相同处理。
            for (auto *item : m_healthBaselineChecks) {
                // 判断“item->isChecked()”是否成立，成立时执行该分支。
                if (item->isChecked()) {
                    // 把当前数据加入集合，并保持业务要求的顺序。
                    checked.append(item->text());
                }
            }
            // 获取个人说明书统一设置对象，并保存到 currentSettings。
            auto currentSettings = profileSettings();
            // 更新控件数值，使进度或评分显示最新计算结果。
            currentSettings.setValue(QStringLiteral("personIntro/health/baseline"), checked);
            // 立即同步本地设置，确保最新修改已经写入存储介质。
            currentSettings.sync();
        });
        // 把当前数据加入集合，并保持业务要求的顺序。
        m_healthBaselineChecks.append(check);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        baselineLayout->addWidget(check);
    }
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    baselineLayout->addStretch();
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    middleLayout->addWidget(baselineCard, 2);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    pageLayout->addWidget(middleRow);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *manualCard = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    manualCard->setObjectName("HealthManualCard");
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *manualLayout = new QVBoxLayout(manualCard);
    // 设置布局内边距，控制内容与容器边缘的留白。
    manualLayout->setContentsMargins(18, 16, 18, 16);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    manualLayout->setSpacing(10);
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *manualHeader = new QHBoxLayout;
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *manualCopy = new QVBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    manualCopy->setSpacing(2);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    manualCopy->addWidget(makeLabel(QStringLiteral("我的恢复说明书"), "CardTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    manualCopy->addWidget(makeLabel(
        QStringLiteral("把状态不好时仍然有用的经验写具体，未来可以直接照着做。"),
        "HealthHelper"));
    // 把子布局加入当前布局，形成分层的界面结构。
    manualHeader->addLayout(manualCopy, 1);
    // 计算、读取或保存当前步骤所需的数据到 saveManual。
    auto *saveManual = makeButton(QStringLiteral("保存说明书"), "SecondaryButton");

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(saveManual, &QPushButton::clicked, this, &PersonIntroHealthPage::saveHealthManual);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    manualHeader->addWidget(saveManual, 0, Qt::AlignTop);
    // 把子布局加入当前布局，形成分层的界面结构。
    manualLayout->addLayout(manualHeader);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *manualFields = new QWidget;
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *manualFieldsLayout = new QHBoxLayout(manualFields);
    // 设置布局内边距，控制内容与容器边缘的留白。
    manualFieldsLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    manualFieldsLayout->setSpacing(10);
    // 计算、读取或保存当前步骤所需的数据到 manualTitles。
    const QStringList manualTitles = {
        QStringLiteral("我的过载信号"), QStringLiteral("真正有效的恢复"),
        QStringLiteral("需要减少的消耗")
    };
    // 计算、读取或保存当前步骤所需的数据到 manualKeys。
    const QStringList manualKeys = {
        QStringLiteral("signals"), QStringLiteral("restores"), QStringLiteral("drains")
    };
    // 计算、读取或保存当前步骤所需的数据到 manualPlaceholders。
    const QStringList manualPlaceholders = {
        QStringLiteral("例如：开始反复拖延、肩颈紧、对小事失去耐心"),
        QStringLiteral("例如：独处半小时、热水澡、早睡、低强度散步"),
        QStringLiteral("例如：带着疲惫刷信息、空腹工作、连续答应新任务")
    };
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int index = 0; index < manualTitles.size(); ++index) {
        // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
        auto *field = new QWidget;
        // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
        field->setObjectName("HealthManualField");
        // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
        auto *fieldLayout = new QVBoxLayout(field);
        // 设置布局内边距，控制内容与容器边缘的留白。
        fieldLayout->setContentsMargins(11, 10, 11, 10);
        // 设置布局中相邻元素的间距，保持视觉节奏一致。
        fieldLayout->setSpacing(6);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        fieldLayout->addWidget(makeLabel(manualTitles[index], "HealthManualTitle"));
        // 创建 QPlainTextEdit 对象，并保存引用供后续配置和布局使用。
        auto *edit = new QPlainTextEdit;
        // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
        edit->setObjectName("HealthManualEdit");
        // 设置动态属性，用于保存业务元数据或驱动 QSS 状态样式。
        edit->setProperty("manualKey", manualKeys[index]);
        // 设置输入提示，向用户说明该字段应填写的内容。
        edit->setPlaceholderText(manualPlaceholders[index]);
        // 更新控件显示文本，使界面反映最新业务状态。
        edit->setPlainText(settings.value(
            // 指定当前界面文案、对象键或持久化配置键。
            QStringLiteral("personIntro/health/manual/%1").arg(manualKeys[index])).toString());
        // 固定控件尺寸，避免内容变化引起布局抖动。
        edit->setFixedHeight(82);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        fieldLayout->addWidget(edit);
        // 把当前数据加入集合，并保持业务要求的顺序。
        m_healthManualEdits.append(edit);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        manualFieldsLayout->addWidget(field, 1);
    }
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    manualLayout->addWidget(manualFields);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    pageLayout->addWidget(manualCard);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    pageLayout->addStretch();

    // 根据当前四项评分重新计算健康摘要。
    updateHealthSummary();
    // 根据最新快照数据重新生成健康节律列表。
    rebuildHealthRhythm();
    // 将当前计算或创建结果返回给调用方。
    return page;
}

void PersonIntroHealthPage::saveHealthSnapshot()
{
    // 将四项分值、底线和恢复行动打包为带时间戳的 JSON 快照。
    if (m_healthSliders.isEmpty()) {
        // 将当前计算或创建结果返回给调用方。
        return;
    }

    // 获取个人说明书统一设置对象，并保存到 settings。
    auto settings = profileSettings();
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    QJsonObject scores;
    // 计算、读取或保存当前步骤所需的数据到 total。
    int total = 0;
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (auto *slider : m_healthSliders) {
        // 计算、读取或保存当前步骤所需的数据到 key。
        const QString key = slider->property("metricKey").toString();
        // 把当前业务数据写入 QSettings 对应的持久化键。
        settings.setValue(QStringLiteral("personIntro/health/%1").arg(key), slider->value());
        // 把当前数据加入集合，并保持业务要求的顺序。
        scores.insert(key, slider->value());
        total += slider->value();
    }

    // 实现 currentDate，完成该类对应的业务步骤。
    const QString today = QDate::currentDate().toString(Qt::ISODate);
    // 解析本地保存的 JSON 数据，并把结果存入 history。
    QJsonArray history = QJsonDocument::fromJson(settings.value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/health/history")).toByteArray()).array();
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    QJsonArray updated;
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (const auto &entry : history) {
        // 判断“entry.toObject().value(QStringLiteral("date")).toString() !...”是否成立，成立时执行该分支。
        if (entry.toObject().value(QStringLiteral("date")).toString() != today) {
            // 把当前数据加入集合，并保持业务要求的顺序。
            updated.append(entry);
        }
    }
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    QJsonObject todayEntry;
    // 把当前数据加入集合，并保持业务要求的顺序。
    todayEntry.insert(QStringLiteral("date"), today);
    // 把当前数据加入集合，并保持业务要求的顺序。
    todayEntry.insert(QStringLiteral("average"),
        static_cast<double>(total) / m_healthSliders.size());
    // 把当前数据加入集合，并保持业务要求的顺序。
    todayEntry.insert(QStringLiteral("scores"), scores);
    // 把当前数据加入集合，并保持业务要求的顺序。
    updated.append(todayEntry);
    // 循环处理当前数据，直到循环条件不再成立。
    while (updated.size() > 30) {
        // 从集合中移除目标数据，并更新剩余元素顺序。
        updated.removeFirst();
    }
    // 把当前业务数据写入 QSettings 对应的持久化键。
    settings.setValue(
        QStringLiteral("personIntro/health/history"),
        // 计算或读取本步骤需要的 QJsonDocument，供后续判断和界面更新使用。
        QJsonDocument(updated).toJson(QJsonDocument::Compact));
    // 把当前业务数据写入 QSettings 对应的持久化键。
    settings.setValue(QStringLiteral("personIntro/health/lastSaved"), QDateTime::currentDateTime());
    // 立即同步本地设置，确保最新修改已经写入存储介质。
    settings.sync();

    // 指定当前界面文案、对象键或持久化配置键。
    setStatus(m_healthStatus, QStringLiteral("今日状态已保存，趋势已更新"));
    // 根据最新快照数据重新生成健康节律列表。
    rebuildHealthRhythm();
    // 发出 Qt 信号，通知外层组件同步相关状态。
    emit completionChanged();
}

void PersonIntroHealthPage::saveHealthManual()
{
    // 手册字段按固定键分别存储，便于未来单项读取和扩展。
    auto settings = profileSettings();
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (auto *edit : m_healthManualEdits) {
        // 把当前业务数据写入 QSettings 对应的持久化键。
        settings.setValue(
            QStringLiteral("personIntro/health/manual/%1")
                .arg(edit->property("manualKey").toString()),
            // 调用 trimmed 完成本步骤对应的数据处理或界面更新。
            edit->toPlainText().trimmed());
    }
    // 立即同步本地设置，确保最新修改已经写入存储介质。
    settings.sync();
    // 指定当前界面文案、对象键或持久化配置键。
    setStatus(m_healthStatus, QStringLiteral("恢复说明书已保存"));
    // 判断“auto *button = qobject_cast<QPushButton *>(sender())”是否成立，成立时执行该分支。
    if (auto *button = qobject_cast<QPushButton *>(sender())) {
        // 更新控件显示文本，使界面反映最新业务状态。
        button->setText(QStringLiteral("已保存"));
        // 根据当前业务条件启用或禁用控件。
        button->setEnabled(false);
        QTimer::singleShot(1200, button, [button]() {
            // 更新控件显示文本，使界面反映最新业务状态。
            button->setText(QStringLiteral("保存说明书"));
            // 根据当前业务条件启用或禁用控件。
            button->setEnabled(true);
        });
    }
    // 发出 Qt 信号，通知外层组件同步相关状态。
    emit completionChanged();
}

void PersonIntroHealthPage::updateHealthSummary()
{
    // 平均分映射为稳定的状态文案和行动建议，不改变摘要区域几何。
    if (m_healthSliders.isEmpty() || m_healthScore == nullptr) {
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 计算、读取或保存当前步骤所需的数据到 total。
    int total = 0;
    // 计算、读取或保存当前步骤所需的数据到 lowest。
    int lowest = 10;
    // 计算、读取或保存当前步骤所需的数据到 lowestIndex。
    int lowestIndex = 0;
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int index = 0; index < m_healthSliders.size(); ++index) {
        // 计算、读取或保存当前步骤所需的数据到 value。
        const int value = m_healthSliders[index]->value();
        total += value;
        // 判断“value < lowest”是否成立，成立时执行该分支。
        if (value < lowest) {
            lowest = value;
            lowestIndex = index;
        }
    }
    // 计算、读取或保存当前步骤所需的数据到 average。
    const double average = static_cast<double>(total) / m_healthSliders.size();
    // 更新控件显示文本，使界面反映最新业务状态。
    m_healthScore->setText(QString::number(average, 'f', 1));

    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    QString state;
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    QString guidance;
    // 判断“average < 4.5”是否成立，成立时执行该分支。
    if (average < 4.5) {
        state = QStringLiteral("需要优先恢复");
        guidance = QStringLiteral("减少安排，先休息");
    } else if (average < 6.5) {
        state = QStringLiteral("能量偏低");
        guidance = QStringLiteral("降低今天的任务强度");
    } else if (average < 8.3) {
        state = QStringLiteral("状态平稳");
        guidance = QStringLiteral("保持节律，留有余量");
    } else {
        state = QStringLiteral("精力充足");
        guidance = QStringLiteral("状态不错，也别透支");
    }
    // 计算、读取或保存当前步骤所需的数据到 metricNames。
    const QStringList metricNames = {
        QStringLiteral("精力"), QStringLiteral("睡眠"),
        QStringLiteral("身体舒适度"), QStringLiteral("情绪稳定度")
    };
    // 判断“lowest <= 5”是否成立，成立时执行该分支。
    if (lowest <= 5) {
        guidance = QStringLiteral("优先关注%1").arg(metricNames[lowestIndex]);
    }
    // 更新控件显示文本，使界面反映最新业务状态。
    m_healthState->setText(state);
    // 更新控件显示文本，使界面反映最新业务状态。
    m_healthGuidance->setText(guidance);
    // 调用 setToolTip 设置控件属性，使其符合当前交互或视觉要求。
    m_healthGuidance->setToolTip(
        lowest <= 5
            ? QStringLiteral("%1较低，今天优先照顾这一项。").arg(metricNames[lowestIndex])
            : guidance);
    // 设置动态属性，用于保存业务元数据或驱动 QSS 状态样式。
    m_healthScore->setProperty("level",
        average < 4.5 ? "low" : (average < 6.5 ? "watch" : "steady"));
    // 重新应用控件样式，使动态属性变化立即体现在界面上。
    m_healthScore->style()->unpolish(m_healthScore);
    // 重新应用控件样式，使动态属性变化立即体现在界面上。
    m_healthScore->style()->polish(m_healthScore);
}

void PersonIntroHealthPage::rebuildHealthRhythm()
{
    // 历史节律只展示最近记录，并从快照数据重新生成，避免缓存不一致。
    if (m_healthRhythmLayout == nullptr) {
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 清空原有动态内容，准备根据最新数据重新构建界面。
    clearLayout(m_healthRhythmLayout);
    // 获取个人说明书统一设置对象，并保存到 settings。
    const auto settings = profileSettings();
    // 解析本地保存的 JSON 数据，并把结果存入 history。
    const QJsonArray history = QJsonDocument::fromJson(settings.value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/health/history")).toByteArray()).array();
    QHash<QString, double> values;
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (const auto &entry : history) {
        // 计算、读取或保存当前步骤所需的数据到 object。
        const auto object = entry.toObject();
        // 把当前数据加入集合，并保持业务要求的顺序。
        values.insert(
            // 指定当前界面文案、对象键或持久化配置键。
            object.value(QStringLiteral("date")).toString(),
            // 指定当前界面文案、对象键或持久化配置键。
            object.value(QStringLiteral("average")).toDouble());
    }

    // 计算、读取或保存当前步骤所需的数据到 recordedDays。
    int recordedDays = 0;
    // 计算、读取或保存当前步骤所需的数据到 recordedTotal。
    double recordedTotal = 0.0;
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int offset = 6; offset >= 0; --offset) {
        // 实现 currentDate，完成该类对应的业务步骤。
        const QDate date = QDate::currentDate().addDays(-offset);
        // 计算、读取或保存当前步骤所需的数据到 key。
        const QString key = date.toString(Qt::ISODate);
        // 计算、读取或保存当前步骤所需的数据到 recorded。
        const bool recorded = values.contains(key);
        // 计算、读取或保存当前步骤所需的数据到 value。
        const double value = values.value(key, 0.0);
        recordedDays += recorded ? 1 : 0;
        recordedTotal += recorded ? value : 0.0;

        // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
        auto *row = new QWidget;
        // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
        row->setObjectName("HealthRhythmRow");
        // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
        auto *layout = new QHBoxLayout(row);
        // 设置布局内边距，控制内容与容器边缘的留白。
        layout->setContentsMargins(0, 0, 0, 0);
        // 设置布局中相邻元素的间距，保持视觉节奏一致。
        layout->setSpacing(8);
        // 计算、读取或保存当前步骤所需的数据到 dateLabel。
        auto *dateLabel = makeLabel(
            offset == 0 ? QStringLiteral("今天") : date.toString(QStringLiteral("M/d")),
            "HealthRhythmDate");
        // 固定控件尺寸，避免内容变化引起布局抖动。
        dateLabel->setFixedWidth(34);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        layout->addWidget(dateLabel);
        // 创建 QProgressBar 对象，并保存引用供后续配置和布局使用。
        auto *bar = new QProgressBar;
        // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
        bar->setObjectName("HealthRhythmBar");
        // 设置控件允许的最小值和最大值范围。
        bar->setRange(0, 100);
        // 更新控件数值，使进度或评分显示最新计算结果。
        bar->setValue(recorded ? qRound(value * 10.0) : 0);
        // 控制进度条内部是否显示默认百分比文字。
        bar->setTextVisible(false);
        // 设置动态属性，用于保存业务元数据或驱动 QSS 状态样式。
        bar->setProperty("empty", !recorded);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        layout->addWidget(bar, 1);
        // 计算、读取或保存当前步骤所需的数据到 valueLabel。
        auto *valueLabel = makeLabel(
            recorded ? QString::number(value, 'f', 1) : QStringLiteral("未记录"),
            "HealthRhythmValue");
        // 设置内容对齐方式，保证文字或图形位置统一。
        valueLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        // 固定控件尺寸，避免内容变化引起布局抖动。
        valueLabel->setFixedWidth(43);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        layout->addWidget(valueLabel);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        m_healthRhythmLayout->addWidget(row);
    }
    // 更新控件显示文本，使界面反映最新业务状态。
    m_healthRhythmMeta->setText(
        recordedDays == 0
            ? QStringLiteral("等待第一条记录")
            : QStringLiteral("%1 天记录 · 均值 %2")
                .arg(recordedDays)
                .arg(QString::number(recordedTotal / recordedDays, 'f', 1)));
}
