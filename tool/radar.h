#ifndef RADAR_H
#define RADAR_H

#include <QWidget>
#include <QtCharts/QChartView>
#include <QtCharts/QValueAxis>
#include <QGraphicsPolygonItem>
#include <QGraphicsSimpleTextItem>

#include <QStringList>
#include <QVector>
#include <QPointF>

class Radar : public QChartView
{
    Q_OBJECT
public:
    explicit Radar(QWidget *parent = nullptr);

public:
    void setRadarData(const QStringList& labels,const QVector<double>& values,double maxValue=100.0);   //设置雷达图数据
    void setMiniMode(bool enabled);


protected:
    void resizeEvent(QResizeEvent* event)override;  //窗口变大变小后，文字和多边形位置需要重新计算

private:
    void drawRadar();   //绘制雷达图基础结构（网格线、中心轴线）
    void updateOverlayItems();  //更新覆盖层图形(中间填充多边形、边框、文字标签)
    void updateSquarePlotArea();
    QPointF radarPoint(int index,double radiusRate)const;   //根据第几个能力项和半径比例，计算这个点在坐标系中的位置
    double angleForIndex(int index)const;   //根据第几个能力项，计算对应角度


private:
    QChart* m_chart = nullptr;  //图表对象

    QValueAxis* m_axisX = nullptr;
    QValueAxis* m_axisY = nullptr;

    QStringList m_labels;   //能力名称

    QVector<double> m_values;   //能力分值

    double m_maxValues = 100.0; //最大分值

    bool m_miniMode = false;

    QGraphicsPolygonItem* m_valuePolygonItem = nullptr; //中间能力区域的半透明填充多边形

    QGraphicsPolygonItem* m_valueBorderItem = nullptr;  //中间能力区域的深绿色边框

    QList<QGraphicsSimpleTextItem *> m_labelItems;  //外围文字标签

signals:
};

#endif // RADAR_H
