#include "APDetector.h"
#include <QDebug>

APDetector::APDetector(QObject *parent) : QObject(parent)
{
}

QVector<double> APDetector::tkeo(const QVector<double> &x)
{
    int n = x.size();
    QVector<double> tk(n, 0.0);

    if (n < 3) {
        qWarning() << "Signal length must be at least 3 for TKEO calculation";
        return tk;
    }

    // 计算TKEO：x[n]^2 - x[n-1]*x[n+1]
    for (int i = 1; i < n - 1; i++) {
        double x_sq = x[i] * x[i];  // x^2[n]
        double x_prod = x[i-1] * x[i+1];  // x[n-1]*x[n+1]
        tk[i] = x_sq - x_prod;
    }

    // 首尾保持为0（相当于Python中的pad操作）
    tk[0] = x[0];
    tk[n-1] = x[n-1];

    return tk;
}

APDetector::DetectionResult APDetector::detect_ap_neo(const QVector<double> &signal, double fs,
                                                      double threshold_factor, double ref_period)
{
    DetectionResult result;

    if (signal.isEmpty()) {
        qWarning() << "Input signal is empty";
        return result;
    }

    // 1. 计算TKEO能量信号
    // result.tkSignal = tkeo(signal);

    result.tkSignal = signal;

    // 2. 计算阈值：中位数 + threshold_factor * 标准差
    double median = calculateMedian(result.tkSignal);
    double mean = 0.0;
    for (double value : result.tkSignal) {
        mean += value;
    }
    mean /= result.tkSignal.size();

    double std_dev = calculateStdDev(result.tkSignal, mean);
    result.threshold = median + threshold_factor * std_dev;

    // 3. 计算最小峰值间隔（不应期）
    int min_peak_interval = static_cast<int>(ref_period * fs);

    // 4. 寻找峰值
    result.peaks = findPeaks(result.tkSignal, result.threshold, min_peak_interval);

    return result;
}

double APDetector::calculateMedian(QVector<double> data)
{
    if (data.isEmpty()) return 0.0;

    // 排序数据
    std::sort(data.begin(), data.end());

    int n = data.size();
    if (n % 2 == 0) {
        // 偶数个元素：取中间两个的平均值
        return (data[n/2 - 1] + data[n/2]) / 2.0;
    } else {
        // 奇数个元素：取中间值
        return data[n/2];
    }
}

double APDetector::calculateStdDev(const QVector<double> &data, double mean)
{
    if (data.size() <= 1) return 0.0;

    double variance = 0.0;
    for (double value : data) {
        variance += (value - mean) * (value - mean);
    }
    variance /= (data.size() - 1);

    return std::sqrt(variance);
}

QVector<int> APDetector::findPeaks(const QVector<double> &signal, double height, int distance)
{
    QVector<int> peaks;
    int n = signal.size();

    if (n == 0) return peaks;

    // 简单的峰值检测：寻找局部最大值
    for (int i = 1; i < n - 1; i++) {
        // 检查是否超过阈值且是局部最大值
        if (signal[i] > height &&
            signal[i] > signal[i-1] &&
            signal[i] > signal[i+1]) {

            // 检查距离条件
            bool valid = true;
            for (int peak : peaks) {
                if (std::abs(i - peak) < distance) {
                    valid = false;
                    // 保留较高的峰值
                    if (signal[i] > signal[peak]) {
                        peaks.removeOne(peak);
                        peaks.append(i);
                    }
                    break;
                }
            }

            if (valid) {
                peaks.append(i);
            }
        }
    }

    // 对峰值索引排序
    std::sort(peaks.begin(), peaks.end());

    return peaks;
}
