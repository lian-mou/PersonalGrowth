#include "../personintropage.h"
#include "../homepage.h"
#include "../settings/settingsstore.h"
#include "../tool/radar.h"
#include "../ui/theme.h"

#include <QApplication>
#include <QCheckBox>
#include <QColor>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QSlider>
#include <QTemporaryDir>
#include <QTextStream>
#include <QTest>

// 健康页面回归测试。
// 重点覆盖滑块几何稳定性、页面滚动位置、选中反馈和数据持久化。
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

// 刷新 Qt 事件队列，使控件绘制、布局和信号处理在断言前完成。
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

// 测试入口模拟评分、拖动、勾选、保存快照和保存手册的完整流程。
int main(int argc, char *argv[])
{
    // 测试使用独立临时配置目录，保证每次执行都有可重复的初始状态。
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
    page.resize(1180, 860);
    // 显示测试页面，使控件完成布局和绘制。
    page.show();
    // 处理 Qt 事件队列，使界面更新完成后再继续测试。
    settle();

    // 通过稳定 objectName 查找目标控件，并保存到 tabs。
    const auto tabs = page.findChildren<QPushButton *>(QStringLiteral("TabButton"));
    QPushButton *healthTab = nullptr;
    for (auto *tab : tabs) {
        if (tab->text() == QStringLiteral("健康状态")) {
            healthTab = tab;
            break;
        }
    }
    // 判断“!require(healthTab != nullptr, QStringLiteral("Health tab is mi...”是否成立，成立时执行该分支。
    if (!require(healthTab != nullptr, QStringLiteral("Health tab is missing."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    healthTab->click();
    // 处理 Qt 事件队列，使界面更新完成后再继续测试。
    settle();

    // 模拟用户切换到紫色主题，验证 QSS 控件和自绘控件使用同一应用调色板。
    SettingsState purpleTheme;
    purpleTheme.appearanceIndex = 2;
    UiTheme::apply(app, purpleTheme);
    settle();

    // 分值从 1 到 10 变化时，摘要文案不能导致布局跳动。
    const auto sliders = page.findChildren<QSlider *>(QStringLiteral("HealthSlider"));
    // 判断“!require(sliders.size() == 4, QStringLiteral("Health metric...”是否成立，成立时执行该分支。
    if (!require(sliders.size() == 4, QStringLiteral("Health metrics are incomplete."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 通过稳定 objectName 查找目标控件，并保存到 scoreBlock。
    auto *scoreBlock = page.findChild<QWidget *>(QStringLiteral("HealthScoreBlock"));
    // 通过稳定 objectName 查找目标控件，并保存到 healthState。
    auto *healthState = page.findChild<QLabel *>(QStringLiteral("HealthState"));
    // 通过稳定 objectName 查找目标控件，并保存到 healthGuidance。
    auto *healthGuidance = page.findChild<QLabel *>(QStringLiteral("HealthGuidance"));
    // 判断“!require(scoreBlock && healthState && healthGuidance,”是否成立，成立时执行该分支。
    if (!require(scoreBlock && healthState && healthGuidance,
            QStringLiteral("Health summary is incomplete."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 计算、读取或保存当前步骤所需的数据到 stableScoreBlockGeometry。
    const QRect stableScoreBlockGeometry = scoreBlock->geometry();
    // 计算、读取或保存当前步骤所需的数据到 stableStateSize。
    const QSize stableStateSize = healthState->size();
    // 计算、读取或保存当前步骤所需的数据到 stableGuidanceSize。
    const QSize stableGuidanceSize = healthGuidance->size();
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int score = 1; score <= 10; ++score) {
        // 遍历当前数据集合，对每个元素执行相同处理。
        for (auto *slider : sliders) {
            // 更新控件数值，使进度或评分显示最新计算结果。
            slider->setValue(score);
        }
        // 处理 Qt 事件队列，使界面更新完成后再继续测试。
        settle();
        // 判断“!require(scoreBlock->geometry(”是否成立，成立时执行该分支。
        if (!require(scoreBlock->geometry() == stableScoreBlockGeometry
                && healthState->size() == stableStateSize
                && healthGuidance->size() == stableGuidanceSize
                && !healthState->wordWrap()
                && !healthGuidance->wordWrap(),
                QStringLiteral("Health summary geometry changed with score text."))) {
            // 将当前计算或创建结果返回给调用方。
            return 1;
        }
    }
    // 更新控件数值，使进度或评分显示最新计算结果。
    sliders[0]->setValue(4);
    // 更新控件数值，使进度或评分显示最新计算结果。
    sliders[1]->setValue(5);
    // 更新控件数值，使进度或评分显示最新计算结果。
    sliders[2]->setValue(6);
    // 更新控件数值，使进度或评分显示最新计算结果。
    sliders[3]->setValue(7);

    // 通过稳定 objectName 查找目标控件，并保存到 scrollArea。
    auto *scrollArea = page.findChild<QScrollArea *>(QStringLiteral("IntroScrollArea"));
    // 判断“!require(scrollArea != nullptr, QStringLiteral("Intro scrol...”是否成立，成立时执行该分支。
    if (!require(scrollArea != nullptr, QStringLiteral("Intro scroll area is missing."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 更新控件数值，使进度或评分显示最新计算结果。
    scrollArea->verticalScrollBar()->setValue(
        // 调用 maximum 完成本步骤对应的数据处理或界面更新。
        qMin(120, scrollArea->verticalScrollBar()->maximum()));
    // 计算、读取或保存当前步骤所需的数据到 scrollPosition。
    const int scrollPosition = scrollArea->verticalScrollBar()->value();
    // 计算、读取或保存当前步骤所需的数据到 stableSliderSize。
    const QSize stableSliderSize = sliders[0]->size();
    // 计算、读取或保存当前步骤所需的数据到 stableSliderGeometry。
    const QRect stableSliderGeometry = sliders[0]->geometry();
    // 通过稳定 objectName 查找目标控件，并保存到 metricRows。
    const auto metricRows = page.findChildren<QWidget *>(QStringLiteral("HealthMetricRow"));
    // 判断“!require(metricRows.size() == 4, QStringLiteral("Health met...”是否成立，成立时执行该分支。
    if (!require(metricRows.size() == 4, QStringLiteral("Health metric rows are incomplete."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    QList<QRect> stableRowGeometries;
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (auto *row : metricRows) {
        // 把当前数据加入集合，并保持业务要求的顺序。
        stableRowGeometries.append(row->geometry());
    }
    // 模拟真实拖动，确保滑块和指标行不变形，页面也不会跟随滚动。
    QTest::mousePress(
        sliders[0], Qt::LeftButton, Qt::NoModifier,
        // 计算或读取本步骤需要的 QPoint，供后续判断和界面更新使用。
        QPoint(sliders[0]->width() / 3, sliders[0]->height() / 2));
    // 模拟真实用户输入，验证控件交互行为。
    QTest::mouseMove(
        sliders[0], QPoint(sliders[0]->width() * 2 / 3, sliders[0]->height() / 2), 80);
    // 处理 Qt 事件队列，使界面更新完成后再继续测试。
    settle();
    // 判断“!require(sliders[0]->size(”是否成立，成立时执行该分支。
    if (!require(sliders[0]->size() == stableSliderSize
            && sliders[0]->geometry() == stableSliderGeometry,
            QStringLiteral("Health slider geometry changed while dragging."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int index = 0; index < metricRows.size(); ++index) {
        // 判断“!require(metricRows[index]->geometry(”是否成立，成立时执行该分支。
        if (!require(metricRows[index]->geometry() == stableRowGeometries[index],
                QStringLiteral("Health metric row deformed while dragging."))) {
            // 将当前计算或创建结果返回给调用方。
            return 1;
        }
    }
    // 模拟真实用户输入，验证控件交互行为。
    QTest::mouseRelease(
        sliders[0], Qt::LeftButton, Qt::NoModifier,
        // 计算或读取本步骤需要的 QPoint，供后续判断和界面更新使用。
        QPoint(sliders[0]->width() * 2 / 3, sliders[0]->height() / 2));
    // 处理 Qt 事件队列，使界面更新完成后再继续测试。
    settle();
    // 判断“!require(scrollArea->verticalScrollBar()->value(”是否成立，成立时执行该分支。
    if (!require(scrollArea->verticalScrollBar()->value() == scrollPosition,
            QStringLiteral("Dragging a health slider moved the page."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }

    // 截取复选框图像并检查颜色像素，验证自绘勾选标记实际可见。
    const auto baselineChecks = page.findChildren<QCheckBox *>(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("HealthBaselineCheck"));
    // 判断“!require(baselineChecks.size() == 4, QStringLiteral("Health...”是否成立，成立时执行该分支。
    if (!require(baselineChecks.size() == 4, QStringLiteral("Health baseline checks are incomplete."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 同步控件选中状态，使视觉状态与业务数据保持一致。
    baselineChecks[0]->setChecked(true);
    // 处理 Qt 事件队列，使界面更新完成后再继续测试。
    settle();
    // 按环境变量要求保存当前界面截图，供视觉回归检查。
    const QImage checkedImage = baselineChecks[0]->grab().toImage().convertToFormat(
        QImage::Format_ARGB32);
    // 计算、读取或保存当前步骤所需的数据到 greenPixels。
    int accentPixels = 0;
    // 计算、读取或保存当前步骤所需的数据到 whitePixels。
    int whitePixels = 0;
    // 计算、读取或保存当前步骤所需的数据到 scanWidth。
    const int scanWidth = qMin(18, checkedImage.width());
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int y = 4; y < qMin(checkedImage.height() - 4, 22); ++y) {
        // 遍历当前数据集合，对每个元素执行相同处理。
        for (int x = 2; x < scanWidth; ++x) {
            // 计算、读取或保存当前步骤所需的数据到 pixel。
            const QColor pixel = checkedImage.pixelColor(x, y);
            // 判断“pixel.green() > 80 && pixel.green() > pixel.red() + 15”是否成立，成立时执行该分支。
            const QColor accent = app.palette().color(QPalette::Highlight);
            const int accentDistance = qAbs(pixel.red() - accent.red())
                + qAbs(pixel.green() - accent.green())
                + qAbs(pixel.blue() - accent.blue());
            if (accentDistance < 36) {
                ++accentPixels;
            }
            // 判断“pixel.red() > 235 && pixel.green() > 235 && pixel.blue() > 235”是否成立，成立时执行该分支。
            if (pixel.red() > 235 && pixel.green() > 235 && pixel.blue() > 235) {
                ++whitePixels;
            }
        }
    }
    // 判断“!require(greenPixels > 30 && whitePixels > 2,”是否成立，成立时执行该分支。
    if (!require(accentPixels > 30 && whitePixels > 2,
            QStringLiteral("Checked health baseline has no visible check mark."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }

    // 保存健康快照并检查 JSON 历史记录是否落盘。
    QPushButton *saveSnapshot = nullptr;
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (auto *button : page.findChildren<QPushButton *>(QStringLiteral("PrimaryButton"))) {
        // 判断“button->text() == QStringLiteral("保存今日状态")”是否成立，成立时执行该分支。
        if (button->text() == QStringLiteral("保存今日状态")) {
            saveSnapshot = button;
            break;
        }
    }
    // 判断“!require(saveSnapshot != nullptr, QStringLiteral("Health sa...”是否成立，成立时执行该分支。
    if (!require(saveSnapshot != nullptr, QStringLiteral("Health save action is missing."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 模拟用户点击控件，触发其信号和业务逻辑。
    saveSnapshot->click();
    // 处理 Qt 事件队列，使界面更新完成后再继续测试。
    settle();

    // 解析本地保存的 JSON 数据，并把结果存入 history。
    const QJsonArray history = QJsonDocument::fromJson(settings().value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/health/history")).toByteArray()).array();
    // 判断“!require(history.size() == 1, QStringLiteral("Health snapsh...”是否成立，成立时执行该分支。
    if (!require(history.size() == 1, QStringLiteral("Health snapshot was not saved."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }

    // 恢复行动最多选择两项，并要求选中状态有明确文字标记。
    const auto recoveryButtons = page.findChildren<QPushButton *>(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("HealthRecoveryButton"));
    // 判断“!require(recoveryButtons.size() == 4, QStringLiteral("Recov...”是否成立，成立时执行该分支。
    if (!require(recoveryButtons.size() == 4, QStringLiteral("Recovery actions are incomplete."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    recoveryButtons[0]->click();
    recoveryButtons[1]->click();
    recoveryButtons[2]->click();
    // 处理 Qt 事件队列，使界面更新完成后再继续测试。
    settle();
    // 计算、读取或保存当前步骤所需的数据到 selectedRecovery。
    int selectedRecovery = 0;
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (auto *button : recoveryButtons) {
        selectedRecovery += button->isChecked() ? 1 : 0;
    }
    // 判断“!require(selectedRecovery == 2, QStringLiteral("Recovery ac...”是否成立，成立时执行该分支。
    if (!require(selectedRecovery == 2, QStringLiteral("Recovery action limit was not enforced."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 判断“!require(recoveryButtons[0]->text().startsWith(QStringLiter...”是否成立，成立时执行该分支。
    if (!require(recoveryButtons[0]->text().startsWith(QStringLiteral("✓"))
            && recoveryButtons[1]->text().startsWith(QStringLiteral("✓"))
            && !recoveryButtons[2]->text().startsWith(QStringLiteral("✓")),
            QStringLiteral("Selected recovery actions have no visible marker."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }

    // 保存个人恢复手册，验证字段使用稳定键写入本地设置。
    const auto manualEdits = page.findChildren<QPlainTextEdit *>(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("HealthManualEdit"));
    // 判断“!require(manualEdits.size() == 3, QStringLiteral("Health ma...”是否成立，成立时执行该分支。
    if (!require(manualEdits.size() == 3, QStringLiteral("Health manual fields are incomplete."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 更新控件显示文本，使界面反映最新业务状态。
    manualEdits[0]->setPlainText(QStringLiteral("肩颈紧，开始反复拖延。"));
    // 通过稳定 objectName 查找目标控件，并保存到 secondaryButtons。
    const auto secondaryButtons = page.findChildren<QPushButton *>(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("SecondaryButton"));
    QPushButton *saveManual = nullptr;
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (auto *button : secondaryButtons) {
        // 判断“button->text() == QStringLiteral("保存说明书")”是否成立，成立时执行该分支。
        if (button->text() == QStringLiteral("保存说明书")) {
            saveManual = button;
            break;
        }
    }
    // 判断“!require(saveManual != nullptr, QStringLiteral("Manual save...”是否成立，成立时执行该分支。
    if (!require(saveManual != nullptr, QStringLiteral("Manual save action is missing."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }
    // 模拟用户点击控件，触发其信号和业务逻辑。
    saveManual->click();
    // 处理 Qt 事件队列，使界面更新完成后再继续测试。
    settle();
    // 判断“!require(!settings(”是否成立，成立时执行该分支。
    if (!require(!settings().value(
            QStringLiteral("personIntro/health/manual/signals")).toString().isEmpty(),
            QStringLiteral("Health manual was not saved."))) {
        // 将当前计算或创建结果返回给调用方。
        return 1;
    }

    // 检查滑杆已选区是否使用紫色主题，而不是自绘代码中的固定森林绿。
    const QImage sliderImage = sliders[0]->grab().toImage().convertToFormat(
        QImage::Format_ARGB32);
    const QColor accent = app.palette().color(QPalette::Highlight);
    int themedSliderPixels = 0;
    for (int y = 0; y < sliderImage.height(); ++y) {
        for (int x = 0; x < sliderImage.width(); ++x) {
            const QColor pixel = sliderImage.pixelColor(x, y);
            const int distance = qAbs(pixel.red() - accent.red())
                + qAbs(pixel.green() - accent.green())
                + qAbs(pixel.blue() - accent.blue());
            themedSliderPixels += distance < 70 ? 1 : 0;
        }
    }
    if (!require(themedSliderPixels > 20,
            QStringLiteral("Health slider did not follow the active theme."))) {
        return 1;
    }

    // 雷达图覆盖层由 QGraphicsItem 绘制，单独验证调色板变化后确实重建为当前主题色。
    Radar radar;
    radar.setFixedSize(240, 240);
    radar.setMiniMode(true);
    radar.setRadarData(
        {QStringLiteral("A"), QStringLiteral("B"), QStringLiteral("C"),
         QStringLiteral("D"), QStringLiteral("E"), QStringLiteral("F")},
        {72, 48, 46, 63, 41, 54},
        100.0);
    radar.show();
    settle();
    const QImage radarImage = radar.grab().toImage().convertToFormat(QImage::Format_ARGB32);
    int themedRadarPixels = 0;
    for (int y = 0; y < radarImage.height(); ++y) {
        for (int x = 0; x < radarImage.width(); ++x) {
            const QColor pixel = radarImage.pixelColor(x, y);
            const bool purpleDominant = pixel.red() > pixel.green() + 5
                && pixel.blue() > pixel.green() + 5
                && pixel.alpha() > 40;
            themedRadarPixels += purpleDominant ? 1 : 0;
        }
    }
    if (!require(themedRadarPixels > 40,
            QStringLiteral("Radar chart did not follow the active theme."))) {
        return 1;
    }

    // 首页任务复选框必须使用应用主题色，不能回退到 Windows 系统青色。
    HomePage homePage;
    homePage.resize(1000, 720);
    homePage.show();
    settle();
    auto *homeTaskCheck = homePage.findChild<QCheckBox *>(QStringLiteral("HomeTaskCheck"));
    if (!require(homeTaskCheck != nullptr,
            QStringLiteral("Home task checkbox is missing."))) {
        return 1;
    }
    const QColor checkedCenter = homeTaskCheck->grab().toImage().pixelColor(10, 10);
    const int checkboxDistance = qAbs(checkedCenter.red() - accent.red())
        + qAbs(checkedCenter.green() - accent.green())
        + qAbs(checkedCenter.blue() - accent.blue());
    if (!require(checkboxDistance < 36,
            QStringLiteral("Home task checkbox did not follow the active theme."))) {
        return 1;
    }

    // 计算、读取或保存当前步骤所需的数据到 screenshotPath。
    const QString screenshotPath = qEnvironmentVariable("PERSONALGROWTH_HEALTH_SCREENSHOT");
    // 判断“!screenshotPath.isEmpty()”是否成立，成立时执行该分支。
    if (!screenshotPath.isEmpty()) {
        // 按环境变量要求保存当前界面截图，供视觉回归检查。
        page.grab().save(screenshotPath);
    }
    // 将当前计算或创建结果返回给调用方。
    return 0;
}
