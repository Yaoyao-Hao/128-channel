#ifndef APDETECTOR_H
#define APDETECTOR_H

#include <QVector>
#include <QObject>
#include <algorithm>
#include <cmath>

class APDetector : public QObject
{
    Q_OBJECT

public:
    explicit APDetector(QObject *parent = nullptr);

    // TKEO计算函数
    QVector<double> tkeo(const QVector<double> &x);

    // 动作电位检测函数
    struct DetectionResult {
        QVector<int> peaks;
        QVector<double> tkSignal;
        double threshold;
    };

    DetectionResult detect_ap_neo(const QVector<double> &signal, double fs,
                                  double threshold_factor = 6.4, double ref_period = 0.002);

private:
    // 辅助函数：计算中位数
    double calculateMedian(QVector<double> data);
    // 辅助函数：计算标准差
    double calculateStdDev(const QVector<double> &data, double mean);
    // 辅助函数：寻找峰值
    QVector<int> findPeaks(const QVector<double> &signal, double height, int distance);
};

#endif // APDETECTOR_H
