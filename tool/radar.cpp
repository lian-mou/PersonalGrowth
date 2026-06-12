#include "radar.h"

#include <QApplication>
#include <QLineSeries>
#include <QPen>
#include <QBrush>
#include <QFont>
#include <QTimer>
#include <QResizeEvent>
#include <QtMath>

/*用圆周率转成弧度制*/

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

Radar::Radar(QWidget *parent)
    : QChartView{parent}
{
    m_chart = new QChart();

    setChart(m_chart);

    setRenderHint(QPainter::Antialiasing, true);

    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    m_chart->legend()->hide();

    m_chart->setBackgroundVisible(false);
    m_chart->setPlotAreaBackgroundVisible(false);

    m_chart->setMargins(QMargins(0, 0, 0, 0));

    m_axisX = new QValueAxis();
    m_axisY = new QValueAxis();

    m_axisX->setRange(-1.65,1.65);
    m_axisY->setRange(-1.65,1.65);

    m_axisX->setVisible(false);
    m_axisY->setVisible(false);

    m_chart->addAxis(m_axisX,Qt::AlignBottom);
    m_chart->addAxis(m_axisY,Qt::AlignLeft);

    QTimer::singleShot(0, this, [this]() {
        updateSquarePlotArea();
        updateOverlayItems();
    });
}

void Radar::setRadarData(const QStringList &labels, const QVector<double> &values, double maxValue)
{
    m_labels = labels;  //保存能力名称
    m_values = values;  //保存能力数值
    m_maxValues = maxValue; //保存最大值

    drawRadar();    //绘制雷达图
}

void Radar::setMiniMode(bool enabled)
{
    m_miniMode = enabled;

    if (m_miniMode)
    {
        // 小卡片里给文字留更大坐标空间
        m_axisX->setRange(-1.95, 1.95);
        m_axisY->setRange(-1.80, 1.80);
    }
    else
    {
        m_axisX->setRange(-1.65, 1.65);
        m_axisY->setRange(-1.65, 1.65);
    }

    drawRadar();
}

void Radar::resizeEvent(QResizeEvent *event)
{
    QChartView::resizeEvent(event);

    // 延迟更新覆盖层，等待图表布局完成
    QTimer::singleShot(0, this, [this]() {
        updateSquarePlotArea();
        updateOverlayItems();
    });
}

void Radar::drawRadar()
{
    m_chart->removeAllSeries(); //去掉所有轴线

    //删除旧的能力填充区域
    if(m_valuePolygonItem){
        delete m_valuePolygonItem;
        m_valuePolygonItem = nullptr;
    }

    //删除旧的能力边框
    if(m_valueBorderItem){
        delete m_valueBorderItem;
        m_valueBorderItem = nullptr;
    }

    //删除旧的文字标签
    for (auto it = m_labelItems.begin(); it != m_labelItems.end(); ++it)
    {
        delete *it;
    }

    m_labelItems.clear();

    int n = m_labels.size();

    if(n < 3 || m_values.size() != n || m_maxValues <= 0.0){
        return ;
    }

    QColor gridColor(215,218,210);

    QColor axisColor(198,203,193);

    QPen gridPen(gridColor);
    gridPen.setWidthF(1.0);

    QPen axisPen(axisColor);
    axisPen.setWidthF(1.0);

    const int levels = 4;

    for(int level=1;level <= levels ;level++){
        double rate = static_cast<double>(level) / levels;

        QLineSeries *gridSeries = new QLineSeries;

        for(int i=0;i < n;i++){
            QPointF p = radarPoint(i, rate);
            gridSeries->append(p.x(),p.y());
        }

        QPointF first(0,rate);
        gridSeries->append(first.x(),first.y());

        gridSeries->setPen(gridPen);

        m_chart->addSeries(gridSeries);

        gridSeries->attachAxis(m_axisX);
        gridSeries->attachAxis(m_axisY);
    }

    for(int i = 0; i < n; i++){
        QLineSeries* axisSeries = new QLineSeries;

        QPointF center(0.0,0.0);

        QPointF end = radarPoint(i ,1.0);

        axisSeries->append(center.x(),center.y());
        axisSeries->append(end.x(),end.y());

        axisSeries->setPen(axisPen);

        m_chart->addSeries(axisSeries);

        axisSeries->attachAxis(m_axisX);
        axisSeries->attachAxis(m_axisY);
    }

    QTimer::singleShot(0, this, [this]() {
        updateOverlayItems();
    });
}

void Radar::updateOverlayItems()
{
    //删除旧的能力填充区域
    if(m_valuePolygonItem){
        delete m_valuePolygonItem;
        m_valuePolygonItem = nullptr;
    }

    //删除旧的能力边框
    if(m_valueBorderItem){
        delete m_valueBorderItem;
        m_valueBorderItem = nullptr;
    }

    //删除旧的文字标签
    for (auto it = m_labelItems.begin(); it != m_labelItems.end(); ++it)
    {
        delete *it;
    }

    m_labelItems.clear();

    int n = m_labels.size();

    if(n < 3 || m_values.size() != n || m_maxValues <= 0.0){
        return ;
    }
    updateSquarePlotArea();

    QColor valueBorderColor(72,112,101);

    QColor valueFillColor(110,158,143,85);

    QColor textColor(86,94,89);

    QPen valuePen(valueBorderColor);
    valuePen.setWidthF(2.4);

    QPolygonF polygon;

    for(int i=0;i<n;i++){
        double value = qBound(0.0,m_values[i],m_maxValues);

        double rate = value / m_maxValues;

        QPointF dataPoint = radarPoint(i,rate);

        QPointF scenePoint = m_chart->mapToPosition(dataPoint);

        polygon << scenePoint;
    }

    m_valuePolygonItem = new QGraphicsPolygonItem(polygon, m_chart);
    m_valuePolygonItem->setPen(Qt::NoPen);
    m_valuePolygonItem->setBrush(QBrush(valueFillColor));

    m_valuePolygonItem->setZValue(10);

    m_valueBorderItem = new QGraphicsPolygonItem(polygon, m_chart);
    m_valueBorderItem->setPen(valuePen);
    m_valueBorderItem->setBrush(Qt::NoBrush);

    m_valueBorderItem->setZValue(11);

    QFont font = QApplication::font();
    font.setPixelSize(m_miniMode ? 10 : 13);

    for (int i = 0; i < n; ++i)
    {
        // 小卡片模式下，文字不要放太外面
        const double labelRadius = m_miniMode ? 1.10 : 1.17;

        QPointF dataPoint = radarPoint(i, labelRadius);
        QPointF scenePoint = m_chart->mapToPosition(dataPoint);

        QString text = QString("%1 %2").arg(
            m_labels[i],
            QString::number(m_values[i], 'f', 0)
            );

        QGraphicsSimpleTextItem *textItem = new QGraphicsSimpleTextItem(text, m_chart);
        textItem->setFont(font);
        textItem->setBrush(QBrush(textColor));
        textItem->setZValue(20);

        QRectF rect = textItem->boundingRect();
        double angle = angleForIndex(i);

        QPointF pos = scenePoint;

        const int offset = m_miniMode ? 3 : 8;

        if (qAbs(angle - M_PI / 2.0) < 0.01)
        {
            pos.setX(pos.x() - rect.width() / 2.0);
            pos.setY(pos.y() - rect.height() - offset);
        }
        else if (qAbs(angle + M_PI / 2.0) < 0.01 ||
                 qAbs(angle - 3.0 * M_PI / 2.0) < 0.01)
        {
            pos.setX(pos.x() - rect.width() / 2.0);
            pos.setY(pos.y() + offset);
        }
        else if (qCos(angle) > 0)
        {
            pos.setX(pos.x() + offset);
            pos.setY(pos.y() - rect.height() / 2.0);
        }
        else
        {
            pos.setX(pos.x() - rect.width() - offset);
            pos.setY(pos.y() - rect.height() / 2.0);
        }

        textItem->setPos(pos);
        m_labelItems.append(textItem);
    }

}

void Radar::updateSquarePlotArea()
{
    if (!m_chart)
        return;

    const int w = viewport()->width();
    const int h = viewport()->height();

    if (w <= 0 || h <= 0)
        return;

    const int minSide = qMin(w, h);

    int padding = 0;

    if (m_miniMode)
    {
        // 首页小卡片模式
        padding = qMax(12, minSide / 18);
    }
    else
    {
        // 普通大图模式
        padding = qMax(24, minSide / 10);
    }

    int side = minSide - padding * 2;
    side = qMax(side, 120);

    const int x = (w - side) / 2;
    const int y = (h - side) / 2;

    m_chart->setPlotArea(QRectF(x, y, side, side));
}

QPointF Radar::radarPoint(int index, double radiusRate) const
{
    /*计算每个能力项的坐标*/

    double angle = angleForIndex(index);

    double x = radiusRate * qCos(angle);
    double y = radiusRate * qSin(angle);

    return QPointF(x,y);
}

double Radar::angleForIndex(int index) const
{
    /*计算每个能力项的角度值*/

    int n = m_labels.size();

    if(n <= 0){
        return 0.0;
    }
    return M_PI / 2.0 - index * 2.0 * M_PI / n;
}
