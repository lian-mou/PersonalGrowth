#include "../personintropage.h"

#include <QApplication>
#include <QComboBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QShortcut>
#include <QTemporaryDir>
#include <QTextStream>
#include <QTest>

// 价值观页面回归测试。
// 重点覆盖选择上限、控件稳定性、键盘与鼠标排序、持久化和表单校验。
namespace {

// 统一断言出口：失败时打印可读原因，并把结果返回给调用处。
bool require(bool condition, const QString &message)
{
    // 判断“!condition”是否成立，成立时执行该分支。
    if (!condition) {
        // 调用 QTextStream 完成本步骤对应的数据处理或界面更新。
        QTextStream(stderr) << message << Qt::endl;
    }
    // 将当前计算或创建结果返回给调用方。
    return condition;
}

// 刷新 Qt 事件队列，使点击、布局和信号处理结果在断言前生效。
void settle()
{
    // 处理待执行的 Qt 事件，确保界面状态在后续检查前完成更新。
    QApplication::sendPostedEvents();
    // 处理待执行的 Qt 事件，确保界面状态在后续检查前完成更新。
    QApplication::processEvents();
}

// 返回与生产代码相同命名空间的设置对象，但路径已重定向到临时目录。
QSettings settings()
{
    // 将当前计算或创建结果返回给调用方。
    return QSettings(QStringLiteral("Sequence"), QStringLiteral("PersonalGrowthSystem"));
}

}

// 测试入口按真实用户操作顺序执行价值选择、排序和表单保存。
int main(int argc, char *argv[])
{
    // 使用临时 QSettings 目录，确保测试不读取或污染用户真实数据。
    QApplication app(argc, argv);
    QTemporaryDir settingsDir;
    // 判断“!require(settingsDir.isValid(), QStringLiteral("Cannot crea...”是否成立，成立时执行该分支。
    if (!require(settingsDir.isValid(), QStringLiteral("Cannot create temporary settings directory."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }

    // 配置测试使用的本地设置格式或存储路径。
    QSettings::setDefaultFormat(QSettings::IniFormat);
    // 配置测试使用的本地设置格式或存储路径。
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
    // 清空旧内容或旧选择，避免与新数据混合。
    settings().clear();

    PersonIntroPage page;
    // 设置测试页面尺寸，模拟目标窗口显示环境。
    page.resize(1450, 1000);
    // 显示测试页面，使控件完成布局和绘制。
    page.show();
    // 处理 Qt 事件队列，使界面更新完成后再继续测试。
    settle();
    // 通过稳定 objectName 查找目标控件，并保存到 tabs。
    const auto tabs = page.findChildren<QPushButton *>(QStringLiteral("TabButton"));
    // 判断“tabs.size() > 2”是否成立，成立时执行该分支。
    if (tabs.size() > 2) {
        tabs[2]->click();
        // 处理 Qt 事件队列，使界面更新完成后再继续测试。
        settle();
    }

    // 验证最多选择五个价值，并确认选择过程不会重建稳定标签控件。
    const auto initialChips = page.findChildren<QPushButton *>(QStringLiteral("ValueChip"));
    // 通过稳定 objectName 查找目标控件，并保存到 priorityList。
    auto *priorityList = page.findChild<QListWidget *>(QStringLiteral("ValuePriorityList"));
    // 判断“!require(priorityList != nullptr, QStringLiteral("Priority ...”是否成立，成立时执行该分支。
    if (!require(priorityList != nullptr, QStringLiteral("Priority drag list is missing."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 计算、读取或保存当前步骤所需的数据到 stablePriorityHeight。
    const int stablePriorityHeight = priorityList->height();
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int count = 0; count < 6; ++count) {
        // 通过稳定 objectName 查找目标控件，并保存到 chips。
        const auto chips = page.findChildren<QPushButton *>(QStringLiteral("ValueChip"));
        // 计算、读取或保存当前步骤所需的数据到 unchecked。
        auto *unchecked = static_cast<QPushButton *>(nullptr);
        // 遍历当前数据集合，对每个元素执行相同处理。
        for (auto *chip : chips) {
            // 判断“!chip->isChecked()”是否成立，成立时执行该分支。
            if (!chip->isChecked()) {
                unchecked = chip;
                break;
            }
        }
        // 判断“!require(unchecked != nullptr, QStringLiteral("No unchecked...”是否成立，成立时执行该分支。
        if (!require(unchecked != nullptr, QStringLiteral("No unchecked value chip found."))) {
            // 将当前计算或创建结果返回给调用方。
            return 1;
        }
        // 模拟用户点击控件，触发其信号和业务逻辑。
        unchecked->click();
        // 处理 Qt 事件队列，使界面更新完成后再继续测试。
        settle();
    }

    // 从本地 QSettings 读取持久化数据，并保存到 selected。
    QStringList selected = settings().value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/values/selected")).toStringList();
    // 判断“!require(selected.size() == 5, QStringLiteral("Value select...”是否成立，成立时执行该分支。
    if (!require(selected.size() == 5, QStringLiteral("Value selection limit was not enforced."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 计算、读取或保存当前步骤所需的数据到 checkedCount。
    int checkedCount = 0;
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (auto *chip : page.findChildren<QPushButton *>(QStringLiteral("ValueChip"))) {
        checkedCount += chip->isChecked() ? 1 : 0;
    }
    // 判断“!require(checkedCount == 5,”是否成立，成立时执行该分支。
    if (!require(checkedCount == 5,
            QStringLiteral("Visual chip state diverged from stored selection."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 通过稳定 objectName 查找目标控件，并保存到 currentChipObjects。
    const auto currentChipObjects = page.findChildren<QPushButton *>(QStringLiteral("ValueChip"));
    // 判断“!require(currentChipObjects.size() == initialChips.size(”是否成立，成立时执行该分支。
    if (!require(currentChipObjects.size() == initialChips.size(),
            QStringLiteral("Value chip library changed size during selection."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int index = 0; index < initialChips.size(); ++index) {
        // 判断“!require(initialChips[index] == currentChipObjects[index],”是否成立，成立时执行该分支。
        if (!require(initialChips[index] == currentChipObjects[index],
                QStringLiteral("Value chips were rebuilt during selection."))) {
            // 将当前计算或创建结果返回给调用方。
            return 1;
        }
    }

    // 计算、读取或保存当前步骤所需的数据到 originalOrder。
    const QStringList originalOrder = selected;
    // 判断“!require(priorityList && priorityList->count(”是否成立，成立时执行该分支。
    if (!require(priorityList && priorityList->count() == 5,
            QStringLiteral("Priority drag list is missing or incomplete."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 判断“!require(priorityList->height(”是否成立，成立时执行该分支。
    if (!require(priorityList->height() == stablePriorityHeight,
            QStringLiteral("Priority list height changed during selection."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int row = 0; row < priorityList->count(); ++row) {
        // 判断“!require(!(priorityList->item(row)->flags() & Qt::ItemIsDro...”是否成立，成立时执行该分支。
        if (!require(!(priorityList->item(row)->flags() & Qt::ItemIsDropEnabled),
                QStringLiteral("Priority item incorrectly accepts drops."))) {
            // 将当前计算或创建结果返回给调用方。
            return 1;
        }
        // 判断“row + 1 < priorityList->count()”是否成立，成立时执行该分支。
        if (row + 1 < priorityList->count()) {
            // 计算、读取或保存当前步骤所需的数据到 currentRect。
            const QRect currentRect = priorityList->visualItemRect(priorityList->item(row));
            // 计算、读取或保存当前步骤所需的数据到 nextRect。
            const QRect nextRect = priorityList->visualItemRect(priorityList->item(row + 1));
            // 判断“!require(currentRect.bottom() < nextRect.top(”是否成立，成立时执行该分支。
            if (!require(currentRect.bottom() < nextRect.top(),
                    QStringLiteral("Priority item geometry overlaps."))) {
                // 将当前计算或创建结果返回给调用方。
                return 1;
            }
        }
    }
    // 验证键盘排序可重复执行，列表项数量和几何保持稳定。
    priorityList->setCurrentRow(0);
    // 通过稳定 objectName 查找目标控件，并保存到 shortcuts。
    const auto shortcuts = priorityList->findChildren<QShortcut *>();
    // 判断“!require(shortcuts.size() == 2, QStringLiteral("Priority sh...”是否成立，成立时执行该分支。
    if (!require(shortcuts.size() == 2, QStringLiteral("Priority shortcuts are missing."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 计算、读取或保存当前步骤所需的数据到 moveDownShortcut。
    auto *moveDownShortcut = shortcuts[1];
    // 直接触发 Qt 元对象方法，模拟快捷键或信号调用。
    QMetaObject::invokeMethod(moveDownShortcut, "activated", Qt::DirectConnection);
    // 处理 Qt 事件队列，使界面更新完成后再继续测试。
    settle();
    // 从本地 QSettings 读取持久化数据，并保存到 selected。
    selected = settings().value(QStringLiteral("personIntro/values/selected")).toStringList();
    // 判断“!require(selected != originalOrder, QStringLiteral("Value p...”是否成立，成立时执行该分支。
    if (!require(selected != originalOrder, QStringLiteral("Value priority did not change."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int iteration = 0; iteration < 30; ++iteration) {
        // 切换当前选中项，使控件定位到目标数据。
        priorityList->setCurrentRow(iteration % 2 == 0 ? 0 : 1);
        // 直接触发 Qt 元对象方法，模拟快捷键或信号调用。
        QMetaObject::invokeMethod(moveDownShortcut, "activated", Qt::DirectConnection);
        // 处理 Qt 事件队列，使界面更新完成后再继续测试。
        settle();
        // 判断“!require(priorityList->count(”是否成立，成立时执行该分支。
        if (!require(priorityList->count() == 5,
                QStringLiteral("Priority item disappeared during repeated moves."))) {
            // 将当前计算或创建结果返回给调用方。
            return 1;
        }
    }

    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int iteration = 0; iteration < 20; ++iteration) {
        // 通过稳定 objectName 查找目标控件，并保存到 chip。
        auto *chip = page.findChildren<QPushButton *>(QStringLiteral("ValueChip")).first();
        // 模拟用户点击控件，触发其信号和业务逻辑。
        chip->click();
        // 处理 Qt 事件队列，使界面更新完成后再继续测试。
        settle();
        // 模拟用户点击控件，触发其信号和业务逻辑。
        chip->click();
        // 处理 Qt 事件队列，使界面更新完成后再继续测试。
        settle();
        // 判断“!require(priorityList->height(”是否成立，成立时执行该分支。
        if (!require(priorityList->height() == stablePriorityHeight,
                QStringLiteral("Priority list height became unstable."))) {
            // 将当前计算或创建结果返回给调用方。
            return 1;
        }
    }
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    QStringList priorityValues;
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int row = 0; row < priorityList->count(); ++row) {
        // 把当前数据加入集合，并保持业务要求的顺序。
        priorityValues.append(priorityList->item(row)->data(Qt::UserRole).toString());
    }
    // 调用 removeDuplicates 从当前集合中移除目标元素。
    priorityValues.removeDuplicates();
    // 判断“!require(priorityValues.size() == priorityList->count(”是否成立，成立时执行该分支。
    if (!require(priorityValues.size() == priorityList->count(),
            QStringLiteral("Priority list contains merged or duplicate items."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int row = 0; row + 1 < priorityList->count(); ++row) {
        // 计算、读取或保存当前步骤所需的数据到 currentRect。
        const QRect currentRect = priorityList->visualItemRect(priorityList->item(row));
        // 计算、读取或保存当前步骤所需的数据到 nextRect。
        const QRect nextRect = priorityList->visualItemRect(priorityList->item(row + 1));
        // 判断“!require(currentRect.bottom() < nextRect.top(”是否成立，成立时执行该分支。
        if (!require(currentRect.bottom() < nextRect.top(),
                QStringLiteral("Priority geometry overlapped after repeated moves."))) {
            // 将当前计算或创建结果返回给调用方。
            return 1;
        }
    }
    // 计算、读取或保存当前步骤所需的数据到 lastItemRect。
    const QRect lastItemRect = priorityList->visualItemRect(
        // 调用 count 完成本步骤对应的数据处理或界面更新。
        priorityList->item(priorityList->count() - 1));
    // 判断“!require(lastItemRect.bottom() <= priorityList->viewport()-...”是否成立，成立时执行该分支。
    if (!require(lastItemRect.bottom() <= priorityList->viewport()->height(),
            QStringLiteral("The fifth priority item is clipped."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }

    // 验证鼠标向上拖动时，视觉反馈、最终顺序和持久化数据一致。
    const QStringList beforeUpwardDrag = settings().value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/values/selected")).toStringList();
    // 计算、读取或保存当前步骤所需的数据到 firstRect。
    const QRect firstRect = priorityList->visualItemRect(priorityList->item(0));
    // 计算、读取或保存当前步骤所需的数据到 fifthRect。
    const QRect fifthRect = priorityList->visualItemRect(priorityList->item(4));
    // 模拟真实用户输入，验证控件交互行为。
    QTest::mousePress(
        // 调用 center 完成本步骤对应的数据处理或界面更新。
        priorityList->viewport(), Qt::LeftButton, Qt::NoModifier, fifthRect.center());
    // 模拟真实用户输入，验证控件交互行为。
    QTest::mouseMove(
        // 计算或读取本步骤需要的 viewport，供后续判断和界面更新使用。
        priorityList->viewport(), QPoint(fifthRect.center().x(), firstRect.bottom()), 80);
    // 模拟真实用户输入，验证控件交互行为。
    QTest::mouseMove(
        // 计算或读取本步骤需要的 viewport，供后续判断和界面更新使用。
        priorityList->viewport(), QPoint(firstRect.center().x(), firstRect.top() + 2), 80);
    // 通过稳定 objectName 查找目标控件，并保存到 dragHint。
    auto *dragHint = page.findChild<QLabel *>(QStringLiteral("ValueDragHint"));
    // 判断“!require(dragHint && dragHint->property("dragActive").toBool(”是否成立，成立时执行该分支。
    if (!require(dragHint && dragHint->property("dragActive").toBool()
            && dragHint->text().contains(QStringLiteral("第 1 位")),
            QStringLiteral("Drag target feedback is missing or incorrect."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 模拟真实用户输入，验证控件交互行为。
    QTest::mouseRelease(
        // 调用 viewport 完成本步骤对应的数据处理或界面更新。
        priorityList->viewport(), Qt::LeftButton, Qt::NoModifier,
        // 计算或读取本步骤需要的 QPoint，供后续判断和界面更新使用。
        QPoint(firstRect.center().x(), firstRect.top() + 2));
    // 处理 Qt 事件队列，使界面更新完成后再继续测试。
    settle();

    // 从本地 QSettings 读取持久化数据，并保存到 afterUpwardDrag。
    const QStringList afterUpwardDrag = settings().value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/values/selected")).toStringList();
    // 判断“!require(priorityList->count() == 5 && afterUpwardDrag.size(”是否成立，成立时执行该分支。
    if (!require(priorityList->count() == 5 && afterUpwardDrag.size() == 5,
            QStringLiteral("An item disappeared after dragging upward."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 判断“!require(afterUpwardDrag.first() == beforeUpwardDrag.last(”是否成立，成立时执行该分支。
    if (!require(afterUpwardDrag.first() == beforeUpwardDrag.last(),
            QStringLiteral("Dragging the fifth item upward did not persist correctly."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    QStringList visibleValues;
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int row = 0; row < priorityList->count(); ++row) {
        // 把当前数据加入集合，并保持业务要求的顺序。
        visibleValues.append(priorityList->item(row)->data(Qt::UserRole).toString());
    }
    // 判断“!require(visibleValues == afterUpwardDrag,”是否成立，成立时执行该分支。
    if (!require(visibleValues == afterUpwardDrag,
            QStringLiteral("Visible priority items diverged after upward drag."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }

    // 验证中间插槽和反复双向拖动，防止项目丢失或顺序分叉。
    QStringList beforeMiddleDrag = afterUpwardDrag;
    // 计算、读取或保存当前步骤所需的数据到 middleSourceRect。
    const QRect middleSourceRect = priorityList->visualItemRect(priorityList->item(4));
    // 计算、读取或保存当前步骤所需的数据到 middleTargetRect。
    const QRect middleTargetRect = priorityList->visualItemRect(priorityList->item(2));
    // 模拟真实用户输入，验证控件交互行为。
    QTest::mousePress(
        // 调用 viewport 完成本步骤对应的数据处理或界面更新。
        priorityList->viewport(), Qt::LeftButton, Qt::NoModifier,
        // 调用 center 完成本步骤对应的数据处理或界面更新。
        middleSourceRect.center());
    // 模拟真实用户输入，验证控件交互行为。
    QTest::mouseMove(
        // 调用 viewport 完成本步骤对应的数据处理或界面更新。
        priorityList->viewport(),
        // 计算或读取本步骤需要的 QPoint，供后续判断和界面更新使用。
        QPoint(middleTargetRect.center().x(), middleTargetRect.top() + 2), 80);
    // 模拟真实用户输入，验证控件交互行为。
    QTest::mouseRelease(
        // 调用 viewport 完成本步骤对应的数据处理或界面更新。
        priorityList->viewport(), Qt::LeftButton, Qt::NoModifier,
        // 计算或读取本步骤需要的 QPoint，供后续判断和界面更新使用。
        QPoint(middleTargetRect.center().x(), middleTargetRect.top() + 2));
    // 处理 Qt 事件队列，使界面更新完成后再继续测试。
    settle();
    // 从集合中移除目标数据，并更新剩余元素顺序。
    const QString movedToMiddle = beforeMiddleDrag.takeLast();
    // 把当前数据加入集合，并保持业务要求的顺序。
    beforeMiddleDrag.insert(2, movedToMiddle);
    // 判断“!require(settings(”是否成立，成立时执行该分支。
    if (!require(settings().value(
            QStringLiteral("personIntro/values/selected")).toStringList()
            == beforeMiddleDrag,
            QStringLiteral("Dragging to a middle insertion slot produced the wrong order."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int iteration = 0; iteration < 20; ++iteration) {
        // 计算、读取或保存当前步骤所需的数据到 upward。
        const bool upward = iteration % 2 == 0;
        // 计算、读取或保存当前步骤所需的数据到 sourceRow。
        const int sourceRow = upward ? priorityList->count() - 1 : 0;
        // 计算、读取或保存当前步骤所需的数据到 targetRow。
        const int targetRow = upward ? 0 : priorityList->count() - 1;
        // 计算、读取或保存当前步骤所需的数据到 sourceRect。
        const QRect sourceRect = priorityList->visualItemRect(
            // 调用 item 完成本步骤对应的数据处理或界面更新。
            priorityList->item(sourceRow));
        // 计算、读取或保存当前步骤所需的数据到 targetRect。
        const QRect targetRect = priorityList->visualItemRect(
            // 调用 item 完成本步骤对应的数据处理或界面更新。
            priorityList->item(targetRow));
        // 模拟真实用户输入，验证控件交互行为。
        QTest::mousePress(
            // 调用 viewport 完成本步骤对应的数据处理或界面更新。
            priorityList->viewport(), Qt::LeftButton, Qt::NoModifier,
            // 调用 center 完成本步骤对应的数据处理或界面更新。
            sourceRect.center());
        // 模拟真实用户输入，验证控件交互行为。
        QTest::mouseMove(
            // 调用 center 完成本步骤对应的数据处理或界面更新。
            priorityList->viewport(), targetRect.center(), 80);
        // 模拟真实用户输入，验证控件交互行为。
        QTest::mouseRelease(
            // 调用 viewport 完成本步骤对应的数据处理或界面更新。
            priorityList->viewport(), Qt::LeftButton, Qt::NoModifier,
            // 调用 center 完成本步骤对应的数据处理或界面更新。
            targetRect.center());
        // 处理 Qt 事件队列，使界面更新完成后再继续测试。
        settle();

        // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
        QStringList valuesAfterDrag;
        // 遍历当前数据集合，对每个元素执行相同处理。
        for (int row = 0; row < priorityList->count(); ++row) {
            // 把当前数据加入集合，并保持业务要求的顺序。
            valuesAfterDrag.append(
                // 调用 toString 完成本步骤对应的数据处理或界面更新。
                priorityList->item(row)->data(Qt::UserRole).toString());
        }
        // 计算、读取或保存当前步骤所需的数据到 uniqueValues。
        QStringList uniqueValues = valuesAfterDrag;
        // 调用 removeDuplicates 从当前集合中移除目标元素。
        uniqueValues.removeDuplicates();
        // 判断“!require(priorityList->count() == 5 && uniqueValues.size(”是否成立，成立时执行该分支。
        if (!require(priorityList->count() == 5 && uniqueValues.size() == 5,
                QStringLiteral("An item disappeared during repeated mouse dragging."))) {
            // 将当前计算或创建结果返回给调用方。
            return 1;
        }
        // 判断“!require(valuesAfterDrag == settings(”是否成立，成立时执行该分支。
        if (!require(valuesAfterDrag == settings().value(
                QStringLiteral("personIntro/values/selected")).toStringList(),
                QStringLiteral("Mouse drag order diverged from persisted data."))) {
            // 将当前计算或创建结果返回给调用方。
            return 1;
        }
    }

    // 验证价值证据、冲突记录和个人宣言三类核心业务数据可保存。
    auto *evidenceCombo = page.findChild<QComboBox *>(QStringLiteral("ValuesEvidenceCombo"));
    // 通过稳定 objectName 查找目标控件，并保存到 evidenceEdit。
    auto *evidenceEdit = page.findChild<QLineEdit *>(QStringLiteral("ValuesEvidenceEdit"));
    // 通过稳定 objectName 查找目标控件，并保存到 evidenceButton。
    auto *evidenceButton = page.findChild<QPushButton *>(QStringLiteral("ValuesEvidenceButton"));
    // 判断“!require(evidenceCombo && evidenceEdit && evidenceButton,”是否成立，成立时执行该分支。
    if (!require(evidenceCombo && evidenceEdit && evidenceButton,
            QStringLiteral("Evidence controls are missing."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 切换当前选中项，使控件定位到目标数据。
    evidenceCombo->setCurrentIndex(1);
    // 更新控件显示文本，使界面反映最新业务状态。
    evidenceEdit->setText(QStringLiteral("在一次真实选择中坚持了这个价值。"));
    // 模拟用户点击控件，触发其信号和业务逻辑。
    evidenceButton->click();
    // 处理 Qt 事件队列，使界面更新完成后再继续测试。
    settle();
    // 解析本地保存的 JSON 数据，并把结果存入 evidence。
    const auto evidence = QJsonDocument::fromJson(settings().value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/values/evidence")).toByteArray()).array();
    // 判断“!require(evidence.size() == 1, QStringLiteral("Evidence was...”是否成立，成立时执行该分支。
    if (!require(evidence.size() == 1, QStringLiteral("Evidence was not saved."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }

    // 通过稳定 objectName 查找目标控件，并保存到 firstCombo。
    auto *firstCombo = page.findChild<QComboBox *>(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("ValuesConflictFirstCombo"));
    // 通过稳定 objectName 查找目标控件，并保存到 secondCombo。
    auto *secondCombo = page.findChild<QComboBox *>(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("ValuesConflictSecondCombo"));
    // 通过稳定 objectName 查找目标控件，并保存到 scenarioEdit。
    auto *scenarioEdit = page.findChild<QLineEdit *>(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("ValuesConflictScenarioEdit"));
    // 通过稳定 objectName 查找目标控件，并保存到 decisionEdit。
    auto *decisionEdit = page.findChild<QLineEdit *>(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("ValuesConflictDecisionEdit"));
    // 通过稳定 objectName 查找目标控件，并保存到 conflictButton。
    auto *conflictButton = page.findChild<QPushButton *>(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("ValuesConflictButton"));
    // 判断“!require(firstCombo && secondCombo && scenarioEdit && decis...”是否成立，成立时执行该分支。
    if (!require(firstCombo && secondCombo && scenarioEdit && decisionEdit && conflictButton,
            QStringLiteral("Conflict controls are missing."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 切换当前选中项，使控件定位到目标数据。
    firstCombo->setCurrentIndex(0);
    // 切换当前选中项，使控件定位到目标数据。
    secondCombo->setCurrentIndex(0);
    // 判断“!require(firstCombo->currentIndex() != secondCombo->current...”是否成立，成立时执行该分支。
    if (!require(firstCombo->currentIndex() != secondCombo->currentIndex(),
            QStringLiteral("Conflict selectors allowed the same value."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 更新控件显示文本，使界面反映最新业务状态。
    scenarioEdit->setText(QStringLiteral("时间不足，只能优先满足一个目标。"));
    // 更新控件显示文本，使界面反映最新业务状态。
    decisionEdit->setText(QStringLiteral("选择更符合长期方向的一项。"));
    // 模拟用户点击控件，触发其信号和业务逻辑。
    conflictButton->click();
    // 处理 Qt 事件队列，使界面更新完成后再继续测试。
    settle();
    // 解析本地保存的 JSON 数据，并把结果存入 conflicts。
    const auto conflicts = QJsonDocument::fromJson(settings().value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/values/conflicts")).toByteArray()).array();
    // 判断“!require(conflicts.size() == 1, QStringLiteral("Conflict re...”是否成立，成立时执行该分支。
    if (!require(conflicts.size() == 1, QStringLiteral("Conflict record was not saved."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }

    // 通过稳定 objectName 查找目标控件，并保存到 declarationEdit。
    auto *declarationEdit = page.findChild<QPlainTextEdit *>(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("ValuesDeclarationEdit"));
    // 通过稳定 objectName 查找目标控件，并保存到 declarationButton。
    auto *declarationButton = page.findChild<QPushButton *>(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("ValuesDeclarationButton"));
    // 判断“!require(declarationEdit && declarationButton,”是否成立，成立时执行该分支。
    if (!require(declarationEdit && declarationButton,
            QStringLiteral("Declaration controls are missing."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 更新控件显示文本，使界面反映最新业务状态。
    declarationEdit->setPlainText(QStringLiteral("重要选择以长期健康和诚实为先。"));
    // 模拟用户点击控件，触发其信号和业务逻辑。
    declarationButton->click();
    // 处理 Qt 事件队列，使界面更新完成后再继续测试。
    settle();
    // 判断“!require(!settings(”是否成立，成立时执行该分支。
    if (!require(!settings().value(
            QStringLiteral("personIntro/values/declaration")).toString().isEmpty(),
            QStringLiteral("Declaration was not saved."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }

    // 释放一个选择名额后，验证自定义价值可加入候选库并持久化。
    const auto currentChips = page.findChildren<QPushButton *>(QStringLiteral("ValueChip"));
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (auto *chip : currentChips) {
        // 判断“chip->isChecked()”是否成立，成立时执行该分支。
        if (chip->isChecked()) {
            // 模拟用户点击控件，触发其信号和业务逻辑。
            chip->click();
            break;
        }
    }
    // 处理 Qt 事件队列，使界面更新完成后再继续测试。
    settle();
    // 通过稳定 objectName 查找目标控件，并保存到 customEdit。
    auto *customEdit = page.findChild<QLineEdit *>(QStringLiteral("ValuesCustomEdit"));
    // 判断“!require(customEdit != nullptr, QStringLiteral("Custom valu...”是否成立，成立时执行该分支。
    if (!require(customEdit != nullptr, QStringLiteral("Custom value editor is missing."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 更新控件显示文本，使界面反映最新业务状态。
    customEdit->setText(QStringLiteral("耐心"));
    // 直接触发 Qt 元对象方法，模拟快捷键或信号调用。
    QMetaObject::invokeMethod(customEdit, "returnPressed", Qt::DirectConnection);
    // 处理 Qt 事件队列，使界面更新完成后再继续测试。
    settle();
    // 判断“!require(settings(”是否成立，成立时执行该分支。
    if (!require(settings().value(
            QStringLiteral("personIntro/values/custom")).toStringList().contains(
                QStringLiteral("耐心")),
            QStringLiteral("Custom value was not saved."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }

    // 计算、读取或保存当前步骤所需的数据到 screenshotPath。
    const QString screenshotPath = qEnvironmentVariable("PERSONALGROWTH_TEST_SCREENSHOT");
    // 判断“!screenshotPath.isEmpty()”是否成立，成立时执行该分支。
    if (!screenshotPath.isEmpty()) {
        // 按环境变量要求保存当前界面截图，供视觉回归检查。
        page.grab().save(screenshotPath);
    }

    // 将当前计算或创建结果返回给调用方。
    return 0;
}
