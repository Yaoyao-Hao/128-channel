#ifndef SPIKEDETECTOR_H
#define SPIKEDETECTOR_H

#include <QObject>
#include <QVector>
#include <QQueue>
#include <cmath>
#include <algorithm>

class SpikeDetector : public QObject
{
    Q_OBJECT

public:
    explicit SpikeDetector(QObject *parent = nullptr);
    ~SpikeDetector();

    // 配置参数
    struct Config {
        double sampleRate = 15000.0;      // 采样率 (Hz)
        double lowCutFreq = 300.0;        // 高通滤波截止频率 (Hz)
        double highCutFreq = 3000.0;      // 低通滤波截止频率 (Hz)
        double thresholdMultiplier = 4.5; // 阈值乘数
        double refractoryPeriod = 0.002;  // 不应期 (秒)
        int filterOrder = 4;              // 滤波器阶数
        int detectionWindowPre = 30;      // 检测窗口前采样点数 (1ms @30kHz)
        int detectionWindowPost = 60;     // 检测窗口后采样点数 (2ms @30kHz)
        bool useNEO = true;               // 是否使用NEO预处理
        double NEOThreshold = 0.1;        // NEO输出的最小能量阈值
    };

    void setConfig(const Config &config);
    void processData(const QVector<double> &rawData);
    void reset();

signals:
    void spikeDetected(int64_t timestamp, const QVector<double> &waveform);
    void processingStats(double currentThreshold, int spikesCount);

private:
    // 滤波器相关
    void designBandpassFilter();
    QVector<double> applyFilter(const QVector<double> &data);

    // NEO计算
    double calculateNEO(double x_prev, double x_curr, double x_next);
    QVector<double> applyNEO(const QVector<double> &data);

    // 阈值计算
    double calculateRobustThreshold(const QVector<double> &data);
    double calculateMAD(const QVector<double> &data);

    // 检测算法
    void detectSpikes(const QVector<double> &filteredData);

    Config m_config;

    // 滤波器系数
    QVector<double> m_bCoeffs; // 分子系数
    QVector<double> m_aCoeffs; // 分母系数

    // 滤波器状态
    QVector<double> m_filterState;

    // 检测状态
    int64_t m_globalSampleCounter;
    int64_t m_lastSpikeSample;
    QVector<double> m_signalBuffer;

    // 统计信息
    int m_spikesCount;
    double m_currentThreshold;
};

#endif // SPIKEDETECTOR_H
