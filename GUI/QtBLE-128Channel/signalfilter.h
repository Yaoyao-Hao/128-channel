#ifndef SIGNALFILTER_H
#define SIGNALFILTER_H

#include <QObject>
#include <QVector>
#include <QDebug>

class SignalFilter : public QObject
{
    Q_OBJECT
public:
    explicit SignalFilter(QObject *parent = nullptr);
    
    // 设置采样频率
    void setSampleRate(double sampleRate);
    
    // 低通滤波
    QVector<double> lowPassFilter(const QVector<double>& signal, double cutoffFreq);
    
    // 高通滤波
    QVector<double> highPassFilter(const QVector<double>& signal, double cutoffFreq);
    
    // 陷波滤波
    QVector<double> notchFilter(const QVector<double>& signal, double centerFreq, double bandwidth);

    // 4阶Butterworth带通滤波 (等价于MATLAB butter(4, [f1 f2]/(Fs/2), 'bandpass'))
    QVector<double> butterworthBandpass(const QVector<double>& signal,
                                         double lowCut, double highCut, int order = 4);

    // 零相位滤波 (等价于MATLAB filtfilt)
    QVector<double> filtfilt(const QVector<double>& b, const QVector<double>& a,
                              const QVector<double>& signal);

    // Butterworth带通滤波器系数设计 (public供测试用)
    void designButterworthBandpass(int order, double lowCut, double highCut,
                                   QVector<double>& b, QVector<double>& a);

private:
    double m_sampleRate; // 采样频率
    
    // 一阶IIR滤波器实现（低通）
    QVector<double> firstOrderLowPass(const QVector<double>& signal, double cutoffFreq);
    
    // 一阶IIR滤波器实现（高通）
    QVector<double> firstOrderHighPass(const QVector<double>& signal, double cutoffFreq);
    
    // 二阶陷波滤波器实现
    QVector<double> secondOrderNotch(const QVector<double>& signal, double centerFreq, double bandwidth);

    // 单次IIR滤波 (Direct Form II Transposed, 零初态)
    QVector<double> filterSinglePass(const QVector<double>& b, const QVector<double>& a,
                                      const QVector<double>& signal);

    // 单次IIR滤波 (Direct Form II Transposed, 指定初态)
    QVector<double> filterSinglePass(const QVector<double>& b, const QVector<double>& a,
                                      const QVector<double>& signal,
                                      const QVector<double>& initialState);

    // 计算滤波器对恒定输入的稳态初态 (等价于MATLAB filtic)
    static QVector<double> computeSteadyState(const QVector<double>& b, const QVector<double>& a,
                                              double inputValue);
};

#endif // SIGNALFILTER_H
