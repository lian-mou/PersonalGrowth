#ifndef RADAR_H
#define RADAR_H

// 自定义雷达图控件：基于 QChartView 绘制网格、数据多边形和外围标签。
// 控件支持完整模式与首页紧凑模式，并在缩放时重新计算正方形绘图区。

#include <QGraphicsPolygonItem>
#include <QGraphicsSimpleTextItem>
#include <QPointF>
#include <QStringList>
#include <QVector>
#include <QWidget>
#include <QtCharts/QChartView>
#include <QtCharts/QValueAxis>

class Radar : public QChartView
{
    Q_OBJECT

public:
    /// 创建图表、坐标轴和覆盖图元，并设置默认绘制参数。
    explicit Radar(QWidget *parent = nullptr);

    /// 设置维度标签、分值和最大量程，然后重建雷达结构与数据层。
    void setRadarData(
        const QStringList &labels,
        const QVector<double> &values,
        double maxValue = 100.0);
    /// 切换紧凑展示模式，并调整留白、字号和控件尺寸。
    void setMiniMode(bool enabled);

protected:
    /// 图表尺寸变化后重新计算正方形绘图区和覆盖图元位置。
    void resizeEvent(QResizeEvent *event) override;
    /// 应用主题调色板变化后重建所有自绘图元，避免保留旧主题颜色。
    void changeEvent(QEvent *event) override;

private:
    /// 创建雷达网格、维度轴线和基础坐标范围。
    void drawRadar();
    /// 根据当前分值更新填充多边形、边框和外围标签。
    void updateOverlayItems();
    /// 将 Qt Charts 默认绘图区校正为居中的正方形。
    void updateSquarePlotArea();
    /// 把维度索引和半径比例转换为场景坐标点。
    QPointF radarPoint(int index, double radiusRate) const;
    /// 计算指定维度相对顶部起点的弧度角。
    double angleForIndex(int index) const;

    // Qt Charts 基础图表和隐藏坐标轴。
    QChart *m_chart = nullptr;
    QValueAxis *m_axisX = nullptr;
    QValueAxis *m_axisY = nullptr;
    QStringList m_labels;          // 各雷达维度的显示名称。
    QVector<double> m_values;      // 与标签按索引对应的能力分值。
    double m_maxValues = 100.0;    // 分值归一化使用的最大量程。
    bool m_miniMode = false;       // 是否使用首页紧凑布局。

    // 数据覆盖层由 QGraphicsItem 绘制，避免每次更新重建整个图表。
    QGraphicsPolygonItem *m_valuePolygonItem = nullptr;
    QGraphicsPolygonItem *m_valueBorderItem = nullptr;
    QList<QGraphicsSimpleTextItem *> m_labelItems;
};

#endif // RADAR_H
