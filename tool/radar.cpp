#include "radar.h"

#include <QApplication>
#include <QLineSeries>
#include <QPen>
#include <QBrush>
#include <QEvent>
#include <QFont>
#include <QTimer>
#include <QResizeEvent>
#include <QtMath>

// 部分编译环境未提供 M_PI，因此在本文件内补充圆周率常量。
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace {

/// 为雷达网格和数据层生成同一主题色的不同明度，保持层级清晰。
QColor blendRadarColor(
    const QColor &foreground,
    const QColor &background,
    qreal backgroundRatio)
{
    const qreal foregroundRatio = 1.0 - backgroundRatio;
    return QColor::fromRgbF(
        foreground.redF() * foregroundRatio + background.redF() * backgroundRatio,
        foreground.greenF() * foregroundRatio + background.greenF() * backgroundRatio,
        foreground.blueF() * foregroundRatio + background.blueF() * backgroundRatio);
}

}

// 雷达图使用 Qt Charts 管理坐标系，QGraphicsItem 绘制数据覆盖层。
Radar::Radar(QWidget *parent)
    : QChartView{parent}
{
    // 图表负责坐标系统，数据多边形和标签作为场景覆盖项单独维护。
    m_chart = new QChart();

    // 调用 setChart 设置控件属性，使其符合当前交互或视觉要求。
    setChart(m_chart);

    // 启用抗锯齿等绘制优化，提高图形显示质量。
    setRenderHint(QPainter::Antialiasing, true);

    // 设置尺寸策略，控制控件在布局中的伸缩方式。
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    // 调用 hide 完成本步骤对应的数据处理或界面更新。
    m_chart->legend()->hide();

    // 调用 setBackgroundVisible 设置控件属性，使其符合当前交互或视觉要求。
    m_chart->setBackgroundVisible(false);
    // 调用 setPlotAreaBackgroundVisible 设置控件属性，使其符合当前交互或视觉要求。
    m_chart->setPlotAreaBackgroundVisible(false);

    // 调用 QMargins 完成本步骤对应的数据处理或界面更新。
    m_chart->setMargins(QMargins(0, 0, 0, 0));

    // 创建 QValueAxis 对象，交由 Qt 父子对象机制管理生命周期。
    m_axisX = new QValueAxis();
    // 创建 QValueAxis 对象，交由 Qt 父子对象机制管理生命周期。
    m_axisY = new QValueAxis();

    // 设置控件允许的最小值和最大值范围。
    m_axisX->setRange(-1.65,1.65);
    // 设置控件允许的最小值和最大值范围。
    m_axisY->setRange(-1.65,1.65);

    // 根据当前业务状态显示或隐藏控件。
    m_axisX->setVisible(false);
    // 根据当前业务状态显示或隐藏控件。
    m_axisY->setVisible(false);

    // 调用 addAxis 把当前元素加入目标容器。
    m_chart->addAxis(m_axisX,Qt::AlignBottom);
    // 调用 addAxis 把当前元素加入目标容器。
    m_chart->addAxis(m_axisY,Qt::AlignLeft);

    QTimer::singleShot(0, this, [this]() {
        // 调用 updateSquarePlotArea，根据最新数据刷新对应界面状态。
        updateSquarePlotArea();
        // 调用 updateOverlayItems，根据最新数据刷新对应界面状态。
        updateOverlayItems();
    });
}

void Radar::setRadarData(const QStringList &labels, const QVector<double> &values, double maxValue)
{
    // 先保存模型数据，再统一重绘，调用方无需关心图元生命周期。
    m_labels = labels;  //保存能力名称
    // 更新成员 m_values，供后续事件回调持续使用。
    m_values = values;  //保存能力数值
    // 更新成员 m_maxValues，供后续事件回调持续使用。
    m_maxValues = maxValue; //保存最大值

    drawRadar();    //绘制雷达图
}

void Radar::setMiniMode(bool enabled)
{
    // 紧凑模式减少外围留白与字号，用于首页卡片等空间受限场景。
    m_miniMode = enabled;

    // 判断“m_miniMode”是否成立，成立时执行该分支。
    if (m_miniMode)
    {
        // 小卡片里给文字留更大坐标空间
        m_axisX->setRange(-1.95, 1.95);
        // 设置控件允许的最小值和最大值范围。
        m_axisY->setRange(-1.80, 1.80);
    }
    // 当前面的条件不成立时，执行备用处理逻辑。
    else
    {
        // 设置控件允许的最小值和最大值范围。
        m_axisX->setRange(-1.65, 1.65);
        // 设置控件允许的最小值和最大值范围。
        m_axisY->setRange(-1.65, 1.65);
    }

    // 调用 drawRadar 完成本步骤对应的数据处理或界面更新。
    drawRadar();
}

void Radar::resizeEvent(QResizeEvent *event)
{
    // 先让基类完成布局，再校正绘图区并更新覆盖图元。
    QChartView::resizeEvent(event);

    // 延迟更新覆盖层，等待图表布局完成
    QTimer::singleShot(0, this, [this]() {
        // 调用 updateSquarePlotArea，根据最新数据刷新对应界面状态。
        updateSquarePlotArea();
        // 调用 updateOverlayItems，根据最新数据刷新对应界面状态。
        updateOverlayItems();
    });
}

void Radar::changeEvent(QEvent *event)
{
    QChartView::changeEvent(event);

    // 雷达数据层由 QGraphicsItem 缓存，调色板变化时必须主动重建才能立即切换主题。
    if (event->type() == QEvent::PaletteChange
        || event->type() == QEvent::ApplicationPaletteChange) {
        drawRadar();
    }
}

void Radar::drawRadar()
{
    // 基础网格只在结构变化时重建，数据变化由覆盖层单独处理。
    m_chart->removeAllSeries(); //去掉所有轴线

    //删除旧的能力填充区域
    if(m_valuePolygonItem){
        // 释放已经从布局中移除的动态对象，避免内存泄漏。
        delete m_valuePolygonItem;
        // 更新成员 m_valuePolygonItem，供后续事件回调持续使用。
        m_valuePolygonItem = nullptr;
    }

    //删除旧的能力边框
    if(m_valueBorderItem){
        // 释放已经从布局中移除的动态对象，避免内存泄漏。
        delete m_valueBorderItem;
        // 更新成员 m_valueBorderItem，供后续事件回调持续使用。
        m_valueBorderItem = nullptr;
    }

    //删除旧的文字标签
    for (auto it = m_labelItems.begin(); it != m_labelItems.end(); ++it)
    {
        // 释放已经从布局中移除的动态对象，避免内存泄漏。
        delete *it;
    }

    // 清空旧内容或旧选择，避免与新数据混合。
    m_labelItems.clear();

    // 计算、读取或保存当前步骤所需的数据到 n。
    int n = m_labels.size();

    // 判断“n < 3 || m_values.size() != n || m_maxValues <= 0.0”是否成立，成立时执行该分支。
    if(n < 3 || m_values.size() != n || m_maxValues <= 0.0){
        // 将当前计算或创建结果返回给调用方。
        return ;
    }

    // 网格使用主题强调色的浅色阶，既能响应主题，又不会与数据多边形争夺视觉焦点。
    const QColor accent = palette().color(QPalette::Highlight);
    // 雷达图嵌在浅色卡片中，使用稳定白色表面生成网格，避免平台深色 Base 污染图表。
    const QColor surface(Qt::white);
    const QColor gridColor = blendRadarColor(accent, surface, 0.84);
    const QColor axisColor = blendRadarColor(accent, surface, 0.72);

    // 创建画笔 gridPen，定义后续线条的颜色、宽度和样式。
    QPen gridPen(gridColor);
    // 调用 setWidthF 设置控件属性，使其符合当前交互或视觉要求。
    gridPen.setWidthF(1.0);

    // 创建画笔 axisPen，定义后续线条的颜色、宽度和样式。
    QPen axisPen(axisColor);
    // 调用 setWidthF 设置控件属性，使其符合当前交互或视觉要求。
    axisPen.setWidthF(1.0);

    // 计算、读取或保存当前步骤所需的数据到 levels。
    const int levels = 4;

    // 遍历当前数据集合，对每个元素执行相同处理。
    for(int level=1;level <= levels ;level++){
        // 计算、读取或保存当前步骤所需的数据到 rate。
        double rate = static_cast<double>(level) / levels;

        // 创建 QLineSeries 对象，并保存引用供后续配置和布局使用。
        QLineSeries *gridSeries = new QLineSeries;

        // 遍历当前数据集合，对每个元素执行相同处理。
        for(int i=0;i < n;i++){
            // 计算当前网格层在第 i 个维度上的顶点坐标。
            QPointF p = radarPoint(i, rate);
            // 把该顶点加入折线序列，逐点组成多边形网格。
            gridSeries->append(p.x(),p.y());
        }

        // 保存网格多边形的第一个点，用于闭合折线。
        QPointF first(0,rate);
        // 再次加入首点，使最后一条边连接回起点。
        gridSeries->append(first.x(),first.y());

        // 设置画笔颜色、宽度和线条样式。
        gridSeries->setPen(gridPen);

        // 调用 addSeries 把当前元素加入目标容器。
        m_chart->addSeries(gridSeries);

        // 调用 attachAxis 完成本步骤对应的数据处理或界面更新。
        gridSeries->attachAxis(m_axisX);
        // 调用 attachAxis 完成本步骤对应的数据处理或界面更新。
        gridSeries->attachAxis(m_axisY);
    }

    // 遍历当前数据集合，对每个元素执行相同处理。
    for(int i = 0; i < n; i++){
        // 创建 QLineSeries 对象，交由 Qt 父子对象机制管理生命周期。
        QLineSeries* axisSeries = new QLineSeries;

        // 雷达轴线从坐标原点开始。
        QPointF center(0.0,0.0);

        // 计算当前维度在最外层半径上的轴线终点。
        QPointF end = radarPoint(i ,1.0);

        // 把中心点加入轴线序列。
        axisSeries->append(center.x(),center.y());
        // 把维度终点加入轴线序列，形成一条中心射线。
        axisSeries->append(end.x(),end.y());

        // 设置画笔颜色、宽度和线条样式。
        axisSeries->setPen(axisPen);

        // 调用 addSeries 把当前元素加入目标容器。
        m_chart->addSeries(axisSeries);

        // 调用 attachAxis 完成本步骤对应的数据处理或界面更新。
        axisSeries->attachAxis(m_axisX);
        // 调用 attachAxis 完成本步骤对应的数据处理或界面更新。
        axisSeries->attachAxis(m_axisY);
    }

    QTimer::singleShot(0, this, [this]() {
        // 调用 updateOverlayItems，根据最新数据刷新对应界面状态。
        updateOverlayItems();
    });
}

void Radar::updateOverlayItems()
{
    // 数据值先归一化到 0~1，再转换为雷达图上的极坐标点。
    //删除旧的能力填充区域
    if(m_valuePolygonItem){
        // 释放已经从布局中移除的动态对象，避免内存泄漏。
        delete m_valuePolygonItem;
        // 更新成员 m_valuePolygonItem，供后续事件回调持续使用。
        m_valuePolygonItem = nullptr;
    }

    //删除旧的能力边框
    if(m_valueBorderItem){
        // 释放已经从布局中移除的动态对象，避免内存泄漏。
        delete m_valueBorderItem;
        // 更新成员 m_valueBorderItem，供后续事件回调持续使用。
        m_valueBorderItem = nullptr;
    }

    //删除旧的文字标签
    for (auto it = m_labelItems.begin(); it != m_labelItems.end(); ++it)
    {
        // 释放已经从布局中移除的动态对象，避免内存泄漏。
        delete *it;
    }

    // 清空旧内容或旧选择，避免与新数据混合。
    m_labelItems.clear();

    // 计算、读取或保存当前步骤所需的数据到 n。
    int n = m_labels.size();

    // 判断“n < 3 || m_values.size() != n || m_maxValues <= 0.0”是否成立，成立时执行该分支。
    if(n < 3 || m_values.size() != n || m_maxValues <= 0.0){
        // 将当前计算或创建结果返回给调用方。
        return ;
    }
    // 调用 updateSquarePlotArea，根据最新数据刷新对应界面状态。
    updateSquarePlotArea();

    // 数据边框、填充和标签统一从当前主题调色板派生，避免切换后残留森林绿。
    const QColor accent = palette().color(QPalette::Highlight);
    // 数据填充基于卡片白色表面混合，确保不同系统主题下仍保持相同明度。
    const QColor surface(Qt::white);
    const QColor ink = palette().color(QPalette::WindowText);
    const QColor valueBorderColor = blendRadarColor(accent, ink, 0.12);
    QColor valueFillColor = blendRadarColor(accent, surface, 0.20);
    valueFillColor.setAlpha(88);
    const QColor textColor = blendRadarColor(ink, surface, 0.22);

    // 创建画笔 valuePen，定义后续线条的颜色、宽度和样式。
    QPen valuePen(valueBorderColor);
    // 调用 setWidthF 设置控件属性，使其符合当前交互或视觉要求。
    valuePen.setWidthF(2.4);

    QPolygonF polygon;

    // 遍历当前数据集合，对每个元素执行相同处理。
    for(int i=0;i<n;i++){
        // 计算、读取或保存当前步骤所需的数据到 value。
        double value = qBound(0.0,m_values[i],m_maxValues);

        // 计算、读取或保存当前步骤所需的数据到 rate。
        double rate = value / m_maxValues;

        QPointF dataPoint = radarPoint(i,rate);

        QPointF scenePoint = m_chart->mapToPosition(dataPoint);

        polygon << scenePoint;
    }

    // 创建 QGraphicsPolygonItem 对象，交由 Qt 父子对象机制管理生命周期。
    m_valuePolygonItem = new QGraphicsPolygonItem(polygon, m_chart);
    // 设置画笔颜色、宽度和线条样式。
    m_valuePolygonItem->setPen(Qt::NoPen);
    // 调用 QBrush 完成本步骤对应的数据处理或界面更新。
    m_valuePolygonItem->setBrush(QBrush(valueFillColor));

    // 调用 setZValue 设置控件属性，使其符合当前交互或视觉要求。
    m_valuePolygonItem->setZValue(10);

    // 创建 QGraphicsPolygonItem 对象，交由 Qt 父子对象机制管理生命周期。
    m_valueBorderItem = new QGraphicsPolygonItem(polygon, m_chart);
    // 设置画笔颜色、宽度和线条样式。
    m_valueBorderItem->setPen(valuePen);
    // 设置图形内部填充颜色。
    m_valueBorderItem->setBrush(Qt::NoBrush);

    // 调用 setZValue 设置控件属性，使其符合当前交互或视觉要求。
    m_valueBorderItem->setZValue(11);

    // 实现 font，完成该类对应的业务步骤。
    QFont font = QApplication::font();
    // 调用 setPixelSize 设置控件属性，使其符合当前交互或视觉要求。
    font.setPixelSize(m_miniMode ? 10 : 13);

    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int i = 0; i < n; ++i)
    {
        // 小卡片模式下，文字不要放太外面
        const double labelRadius = m_miniMode ? 1.10 : 1.17;

        QPointF dataPoint = radarPoint(i, labelRadius);
        QPointF scenePoint = m_chart->mapToPosition(dataPoint);

        // 计算、读取或保存当前步骤所需的数据到 text。
        QString text = QString("%1 %2").arg(
            m_labels[i],
            // 计算或读取本步骤需要的 number，供后续判断和界面更新使用。
            QString::number(m_values[i], 'f', 0)
            );

        // 创建 QGraphicsSimpleTextItem 对象，并保存引用供后续配置和布局使用。
        QGraphicsSimpleTextItem *textItem = new QGraphicsSimpleTextItem(text, m_chart);
        // 调用 setFont 设置控件属性，使其符合当前交互或视觉要求。
        textItem->setFont(font);
        // 调用 QBrush 完成本步骤对应的数据处理或界面更新。
        textItem->setBrush(QBrush(textColor));
        // 调用 setZValue 设置控件属性，使其符合当前交互或视觉要求。
        textItem->setZValue(20);

        QRectF rect = textItem->boundingRect();
        // 计算、读取或保存当前步骤所需的数据到 angle。
        double angle = angleForIndex(i);

        QPointF pos = scenePoint;

        // 计算、读取或保存当前步骤所需的数据到 offset。
        const int offset = m_miniMode ? 3 : 8;

        // 判断“qAbs(angle - M_PI / 2.0) < 0.01”是否成立，成立时执行该分支。
        if (qAbs(angle - M_PI / 2.0) < 0.01)
        {
            // 顶部标签水平居中到雷达轴端点。
            pos.setX(pos.x() - rect.width() / 2.0);
            // 顶部标签向上偏移自身高度，避免覆盖轴端点。
            pos.setY(pos.y() - rect.height() - offset);
        }
        // 前一条件不成立时，继续判断“qAbs(angle + M_PI / 2.0”。
        else if (qAbs(angle + M_PI / 2.0) < 0.01 ||
                 qAbs(angle - 3.0 * M_PI / 2.0) < 0.01)
        {
            // 底部标签水平居中到雷达轴端点。
            pos.setX(pos.x() - rect.width() / 2.0);
            // 底部标签向下偏移，与轴端点保持间距。
            pos.setY(pos.y() + offset);
        }
        // 前一条件不成立时，继续判断“qCos(angle) > 0”。
        else if (qCos(angle) > 0)
        {
            // 右侧标签向右偏移，避免文字覆盖雷达图。
            pos.setX(pos.x() + offset);
            // 右侧标签按自身高度垂直居中。
            pos.setY(pos.y() - rect.height() / 2.0);
        }
        // 当前面的条件不成立时，执行备用处理逻辑。
        else
        {
            // 左侧标签向左偏移自身宽度和额外间距。
            pos.setX(pos.x() - rect.width() - offset);
            // 左侧标签按自身高度垂直居中。
            pos.setY(pos.y() - rect.height() / 2.0);
        }

        // 调用 setPos 设置控件属性，使其符合当前交互或视觉要求。
        textItem->setPos(pos);
        // 把当前数据加入集合，并保持业务要求的顺序。
        m_labelItems.append(textItem);
    }

}

void Radar::updateSquarePlotArea()
{
    // 雷达图必须使用正方形绘图区，否则各维度会被非等比拉伸。
    if (!m_chart)
        // 将当前计算或创建结果返回给调用方。
        return;

    // 计算、读取或保存当前步骤所需的数据到 w。
    const int w = viewport()->width();
    // 计算、读取或保存当前步骤所需的数据到 h。
    const int h = viewport()->height();

    // 判断“w <= 0 || h <= 0”是否成立，成立时执行该分支。
    if (w <= 0 || h <= 0)
        // 将当前计算或创建结果返回给调用方。
        return;

    // 计算、读取或保存当前步骤所需的数据到 minSide。
    const int minSide = qMin(w, h);

    // 计算、读取或保存当前步骤所需的数据到 padding。
    int padding = 0;

    // 判断“m_miniMode”是否成立，成立时执行该分支。
    if (m_miniMode)
    {
        // 首页小卡片模式
        padding = qMax(12, minSide / 18);
    }
    // 当前面的条件不成立时，执行备用处理逻辑。
    else
    {
        // 普通大图模式
        padding = qMax(24, minSide / 10);
    }

    // 计算、读取或保存当前步骤所需的数据到 side。
    int side = minSide - padding * 2;
    side = qMax(side, 120);

    // 计算、读取或保存当前步骤所需的数据到 x。
    const int x = (w - side) / 2;
    // 计算、读取或保存当前步骤所需的数据到 y。
    const int y = (h - side) / 2;

    // 计算或读取本步骤需要的 setPlotArea，供后续判断和界面更新使用。
    m_chart->setPlotArea(QRectF(x, y, side, side));
}

QPointF Radar::radarPoint(int index, double radiusRate) const
{
    // 以绘图区中心为原点，将维度角度和半径比例转换为场景坐标。
    /*计算每个能力项的坐标*/

    // 计算、读取或保存当前步骤所需的数据到 angle。
    double angle = angleForIndex(index);

    // 计算、读取或保存当前步骤所需的数据到 x。
    double x = radiusRate * qCos(angle);
    // 计算、读取或保存当前步骤所需的数据到 y。
    double y = radiusRate * qSin(angle);

    // 将当前计算或创建结果返回给调用方。
    return QPointF(x,y);
}

// 计算或读取本步骤需要的 angleForIndex，供后续判断和界面更新使用。
double Radar::angleForIndex(int index) const
{
    // 从正上方开始，将完整圆周平均分配给所有能力维度。
    /*计算每个能力项的角度值*/

    // 计算、读取或保存当前步骤所需的数据到 n。
    int n = m_labels.size();

    // 判断“n <= 0”是否成立，成立时执行该分支。
    if(n <= 0){
        // 将当前计算或创建结果返回给调用方。
        return 0.0;
    }
    // 将当前计算或创建结果返回给调用方。
    return M_PI / 2.0 - index * 2.0 * M_PI / n;
}
