#include "signalfilter.h"
#include <cmath>
#include <complex>
#include <algorithm>

SignalFilter::SignalFilter(QObject *parent) : QObject(parent), m_sampleRate(15000.0)
{
}

void SignalFilter::setSampleRate(double sampleRate)
{
    if (sampleRate > 0) {
        m_sampleRate = sampleRate;
    } else {
        qWarning() << "Invalid sample rate, using default value 1000 Hz";
    }
}

QVector<double> SignalFilter::lowPassFilter(const QVector<double>& signal, double cutoffFreq)
{
    if (cutoffFreq <= 0 || cutoffFreq >= m_sampleRate / 2) {
        qWarning() << "Invalid cutoff frequency for low pass filter";
        return signal; // 返回原始信号
    }
    
    // 使用一阶IIR滤波器，时间复杂度O(n)
    return firstOrderLowPass(signal, cutoffFreq);
}

QVector<double> SignalFilter::highPassFilter(const QVector<double>& signal, double cutoffFreq)
{
    if (cutoffFreq <= 0 || cutoffFreq >= m_sampleRate / 2) {
        qWarning() << "Invalid cutoff frequency for high pass filter";
        return signal; // 返回原始信号
    }
    
    // 使用一阶IIR滤波器，时间复杂度O(n)
    return firstOrderHighPass(signal, cutoffFreq);
}

QVector<double> SignalFilter::notchFilter(const QVector<double>& signal, double centerFreq, double bandwidth)
{
    if (centerFreq <= 0 || centerFreq >= m_sampleRate / 2 || bandwidth <= 0) {
        qWarning() << "Invalid parameters for notch filter";
        return signal; // 返回原始信号
    }
    
    // 使用二阶IIR滤波器，时间复杂度O(n)
    return secondOrderNotch(signal, centerFreq, bandwidth);
}

QVector<double> SignalFilter::firstOrderLowPass(const QVector<double>& signal, double cutoffFreq)
{
    QVector<double> filtered(signal.size());
    if (signal.isEmpty()) return filtered;
    
    // 计算滤波器系数
    const double dt = 1.0 / m_sampleRate;
    const double RC = 1.0 / (2 * M_PI * cutoffFreq);
    const double alpha = dt / (RC + dt);
    
    // 初始化第一个值
    filtered[0] = signal[0];
    
    // 应用滤波器，O(n)时间复杂度
    for (int i = 1; i < signal.size(); ++i) {
        filtered[i] = filtered[i-1] + alpha * (signal[i] - filtered[i-1]);
    }
    
    return filtered;
}

QVector<double> SignalFilter::firstOrderHighPass(const QVector<double>& signal, double cutoffFreq)
{
    QVector<double> filtered(signal.size());
    if (signal.isEmpty()) return filtered;
    
    // 计算滤波器系数
    const double dt = 1.0 / m_sampleRate;
    const double RC = 1.0 / (2 * M_PI * cutoffFreq);
    const double alpha = RC / (RC + dt);
    
    // 初始化第一个值
    filtered[0] = signal[0];
    
    // 应用滤波器，O(n)时间复杂度
    for (int i = 1; i < signal.size(); ++i) {
        filtered[i] = alpha * (filtered[i-1] + signal[i] - signal[i-1]);
    }
    
    return filtered;
}

QVector<double> SignalFilter::secondOrderNotch(const QVector<double>& signal, double centerFreq, double bandwidth)
{
    QVector<double> filtered(signal.size());
    if (signal.size() < 3) return signal; // 信号太短，无法应用二阶滤波器
    
    // 计算滤波器系数
    const double dt = 1.0 / m_sampleRate;
    const double omega0 = 2 * M_PI * centerFreq / m_sampleRate;
    const double alpha = sin(omega0) * sinh(M_LN2 / 2 * bandwidth * omega0 / sin(omega0));
    
    const double b0 = 1;
    const double b1 = -2 * cos(omega0);
    const double b2 = 1;
    const double a0 = 1 + alpha;
    const double a1 = -2 * cos(omega0);
    const double a2 = 1 - alpha;
    
    // 初始化前两个值
    filtered[0] = signal[0];
    filtered[1] = signal[1];
    
    // 应用滤波器，O(n)时间复杂度
    for (int i = 2; i < signal.size(); ++i) {
        filtered[i] = (b0*signal[i] + b1*signal[i-1] + b2*signal[i-2]
                      - a1*filtered[i-1] - a2*filtered[i-2]) / a0;
    }

    return filtered;
}

// ============================================================================
// 4阶 Butterworth 带通滤波 + 零相位滤波 (filtfilt)
// 等价于 MATLAB: [b,a]=butter(4,[f1 f2]/(Fs/2),'bandpass'); data_filt=filtfilt(b,a,data);
// ============================================================================

// 多项式乘法: result = p1 * p2 (系数按升幂排列, 即 p[0] + p[1]*z^{-1} + ...)
static void polyMul(const QVector<double>& p1, const QVector<double>& p2, QVector<double>& result)
{
    int n1 = p1.size() - 1;
    int n2 = p2.size() - 1;
    result.resize(n1 + n2 + 1);
    result.fill(0.0);
    for (int i = 0; i <= n1; ++i) {
        for (int j = 0; j <= n2; ++j) {
            result[i + j] += p1[i] * p2[j];
        }
    }
}

// 计算 H(z) = B(z)/A(z) 在频率 omega (rad/sample, 数字频率) 处的复数值
static std::complex<double> evalHz(const QVector<double>& b, const QVector<double>& a, double omega)
{
    // z^{-1} = e^{-j*omega} = cos(omega) - j*sin(omega)
    std::complex<double> zInv(std::cos(omega), -std::sin(omega));

    std::complex<double> num(0.0, 0.0);
    std::complex<double> zPow(1.0, 0.0);
    for (int i = 0; i < b.size(); ++i) {
        num += b[i] * zPow;
        zPow *= zInv;
    }

    std::complex<double> den(0.0, 0.0);
    zPow = std::complex<double>(1.0, 0.0);
    for (int i = 0; i < a.size(); ++i) {
        den += a[i] * zPow;
        zPow *= zInv;
    }

    return num / den;
}

void SignalFilter::designButterworthBandpass(int order, double lowCut, double highCut,
                                              QVector<double>& b, QVector<double>& a)
{
    // 基于标准DSP算法:
    // 1. 模拟低通原型极点 (Butterworth)
    // 2. 低通→带通频率变换
    // 3. 双线性变换 s→z
    // 4. 极点→多项式系数
    // 5. 分子 = (1 - z^{-2})^N
    // 6. 在中心频率处归一化增益

    const double Fs = m_sampleRate;
    const double pi = M_PI;

    // 预畸变截止频率 (双线性变换前)
    double w1 = 2.0 * Fs * std::tan(pi * lowCut / Fs);
    double w2 = 2.0 * Fs * std::tan(pi * highCut / Fs);
    double w0 = std::sqrt(w1 * w2);   // 几何中心频率 (预畸变后)
    double bw = w2 - w1;              // 带宽 (预畸变后)

    int N = order;

    // --- Step 1: 模拟低通原型极点 (Butterworth, 左半平面) ---
    // 极点位置: p_k = -sin(θ_k) + j*cos(θ_k), θ_k = (2k-1)π/(2N)
    QVector<std::complex<double>> lpPoles(N);
    for (int k = 1; k <= N; ++k) {
        double theta = pi * (2.0 * k - 1.0) / (2.0 * N);
        lpPoles[k - 1] = std::complex<double>(-std::sin(theta), std::cos(theta));
    }

    // --- Step 2: 低通→带通变换: s → (s² + w0²) / (s * bw) ---
    // 每个LP极点映射为2个BP极点: 求解 s² - p*bw*s + w0² = 0
    QVector<std::complex<double>> bpPoles;
    bpPoles.reserve(2 * N);
    for (int k = 0; k < N; ++k) {
        std::complex<double> p = lpPoles[k];
        std::complex<double> disc = std::sqrt(p * p * bw * bw - 4.0 * w0 * w0);
        bpPoles.append((p * bw + disc) / 2.0);
        bpPoles.append((p * bw - disc) / 2.0);
    }

    // --- Step 3: 双线性变换 s → z: z = (2*Fs + s) / (2*Fs - s) ---
    QVector<std::complex<double>> zPoles(bpPoles.size());
    for (int i = 0; i < bpPoles.size(); ++i) {
        std::complex<double> s = bpPoles[i];
        zPoles[i] = (2.0 * Fs + s) / (2.0 * Fs - s);
    }

    // --- Step 4: 将共轭极点配对, 构建分母多项式 a(z) ---
    // (1 - p·z⁻¹)(1 - p*·z⁻¹) = 1 - 2Re(p)·z⁻¹ + |p|²·z⁻²
    // 将所有二阶节乘起来
    a.clear();
    a.append(1.0);  // 初始多项式: a(z) = 1

    QVector<bool> paired(zPoles.size(), false);
    for (int i = 0; i < zPoles.size(); ++i) {
        if (paired[i]) continue;

        QVector<double> sos(3);  // second-order section: [1, a1, a2]
        sos[0] = 1.0;

        // 查找共轭极点
        bool foundConj = false;
        for (int j = i + 1; j < zPoles.size(); ++j) {
            if (paired[j]) continue;
            // 检查是否互为共轭 (虚部符号相反, 实部相近)
            if (std::abs(zPoles[i].real() - zPoles[j].real()) < 1e-10 &&
                std::abs(zPoles[i].imag() + zPoles[j].imag()) < 1e-10) {
                paired[j] = true;
                foundConj = true;
                // (1 - p·z⁻¹)(1 - p*·z⁻¹) = 1 - 2Re(p)·z⁻¹ + |p|²·z⁻²
                sos[1] = -2.0 * zPoles[i].real();
                sos[2] = std::norm(zPoles[i]);  // |p|²
                break;
            }
        }

        if (!foundConj) {
            // 实极点 (理论上Butterworth带通不应出现, 但作为安全处理)
            sos[1] = -zPoles[i].real();
            sos[2] = 0.0;
            sos.resize(2);
        }

        paired[i] = true;

        // 累乘: a(z) = a(z) * sos(z)
        QVector<double> temp;
        polyMul(a, sos, temp);
        a = temp;
    }

    // --- Step 5: 分子 b(z) = (1 - z^{-2})^N ---
    // N=4时: 1 - 4z⁻² + 6z⁻⁴ - 4z⁻⁶ + z⁻⁸
    // 即: [1, 0, -4, 0, 6, 0, -4, 0, 1]
    int numLen = 2 * N + 1;
    b.resize(numLen);
    b.fill(0.0);

    // 二项式展开: (1 - z^{-2})^N = Σ C(N,k) * (-1)^k * z^{-2k}
    for (int k = 0; k <= N; ++k) {
        // 计算组合数 C(N, k)
        double coeff = 1.0;
        for (int i = 1; i <= k; ++i) {
            coeff = coeff * (N - k + i) / i;
        }
        if (k % 2 == 1) coeff = -coeff;
        b[2 * k] = coeff;
    }

    // --- Step 6: 在中心频率处归一化增益为 1 (0 dB) ---
    double omegaCenter = 2.0 * pi * std::sqrt(lowCut * highCut) / Fs;
    std::complex<double> Hc = evalHz(b, a, omegaCenter);
    double gain = std::abs(Hc);
    if (gain > 1e-15) {
        for (int i = 0; i < b.size(); ++i) {
            b[i] /= gain;
        }
    }
}

QVector<double> SignalFilter::filterSinglePass(const QVector<double>& b, const QVector<double>& a,
                                                const QVector<double>& signal)
{
    // 零初态版本: 委托给带初态的版本
    return filterSinglePass(b, a, signal, QVector<double>());
}

QVector<double> SignalFilter::filterSinglePass(const QVector<double>& b, const QVector<double>& a,
                                                const QVector<double>& signal,
                                                const QVector<double>& initialState)
{
    // Direct Form II Transposed IIR 滤波器
    int n = signal.size();
    QVector<double> filtered(n, 0.0);

    int nb = b.size();
    int na = a.size();
    int order = qMax(nb, na) - 1;
    if (order <= 0) {
        double gain = (nb > 0) ? b[0] / a[0] : 1.0;
        for (int i = 0; i < n; ++i) {
            filtered[i] = signal[i] * gain;
        }
        return filtered;
    }

    // 归一化 a[0]
    double a0inv = 1.0 / a[0];
    QVector<double> bNorm(nb);
    QVector<double> aNorm(na);
    for (int i = 0; i < nb; ++i) bNorm[i] = b[i] * a0inv;
    for (int i = 0; i < na; ++i) aNorm[i] = a[i] * a0inv;

    // 状态向量 — 使用提供的初态或零初态
    QVector<double> state(order, 0.0);
    if (!initialState.isEmpty()) {
        int copyLen = qMin(initialState.size(), order);
        for (int i = 0; i < copyLen; ++i) {
            state[i] = initialState[i];
        }
        // 初态已归一化 (调用方负责归一化 a[0])
    }

    for (int i = 0; i < n; ++i) {
        double x = signal[i];

        // 计算输出
        double y = bNorm[0] * x + state[0];
        filtered[i] = y;

        // 更新状态
        for (int j = 0; j < order - 1; ++j) {
            double bj1 = (j + 1 < nb) ? bNorm[j + 1] : 0.0;
            double aj1 = (j + 1 < na) ? aNorm[j + 1] : 0.0;
            state[j] = bj1 * x - aj1 * y + state[j + 1];
        }
        if (order > 0) {
            double bLast = (order < nb) ? bNorm[order] : 0.0;
            double aLast = (order < na) ? aNorm[order] : 0.0;
            state[order - 1] = bLast * x - aLast * y;
        }
    }

    return filtered;
}

QVector<double> SignalFilter::computeSteadyState(const QVector<double>& b, const QVector<double>& a,
                                                  double inputValue)
{
    // 等价于 MATLAB filtic(b, a, y_ss, u_ss)
    // 计算滤波器对恒定输入 u_ss 的 Direct Form II Transposed 稳态状态向量
    //
    // 稳态输出: y_ss = u_ss * sum(b) / sum(a)
    // 在DF2T结构中:
    //   state[0] = b[1]*u + b[2]*u + ... - a[1]*y - a[2]*y - ... + state[1..]
    //   在稳态时 state[j] = state[j+1] for all j → 所有 state 相等
    //   设 state[i] = z for all i:
    //   z = sum(b[1..N])*u - sum(a[1..N])*y + z
    //   但这样的方程退化了...
    //
    // 正确方法: 使用DF2T结构在稳态的推导
    // state[N-1] = b[N]*u - a[N]*y  (最内层, 只有输入和输出)
    // state[N-2] = b[N-1]*u - a[N-1]*y + state[N-1]
    // ...
    // state[0]   = b[1]*u - a[1]*y + state[1]

    int nb = b.size();
    int na = a.size();
    int order = qMax(nb, na) - 1;
    if (order <= 0) return QVector<double>();

    // 归一化 a[0]
    double a0inv = 1.0 / a[0];
    QVector<double> bNorm(nb);
    QVector<double> aNorm(na);
    for (int i = 0; i < nb; ++i) bNorm[i] = b[i] * a0inv;
    for (int i = 0; i < na; ++i) aNorm[i] = a[i] * a0inv;

    double u = inputValue;

    // 稳态输出
    double sumB = 0.0;
    for (int i = 0; i < nb; ++i) sumB += bNorm[i];
    double sumA = 1.0;  // aNorm[0] = 1.0
    for (int i = 1; i < na; ++i) sumA += aNorm[i];
    double ySteady = u * sumB / sumA;

    // 从最内层状态开始计算 (reverse accumulation)
    QVector<double> state(order, 0.0);

    // state[order-1] 是最内层: 无下一级状态
    double bLast = (order < nb) ? bNorm[order] : 0.0;
    double aLast = (order < na) ? aNorm[order] : 0.0;
    state[order - 1] = bLast * u - aLast * ySteady;

    // 从内到外累加
    for (int j = order - 2; j >= 0; --j) {
        double bj1 = (j + 1 < nb) ? bNorm[j + 1] : 0.0;
        double aj1 = (j + 1 < na) ? aNorm[j + 1] : 0.0;
        state[j] = bj1 * u - aj1 * ySteady + state[j + 1];
    }

    return state;
}

QVector<double> SignalFilter::butterworthBandpass(const QVector<double>& signal,
                                                   double lowCut, double highCut, int order)
{
    if (signal.size() < 3) return signal;
    if (lowCut <= 0 || highCut <= lowCut || highCut >= m_sampleRate / 2.0) {
        qWarning() << "Invalid bandpass parameters: lowCut=" << lowCut
                   << " highCut=" << highCut << " Fs=" << m_sampleRate;
        return signal;
    }

    QVector<double> b, a;
    designButterworthBandpass(order, lowCut, highCut, b, a);
    return filtfilt(b, a, signal);
}

QVector<double> SignalFilter::filtfilt(const QVector<double>& b, const QVector<double>& a,
                                        const QVector<double>& signal)
{
    // 零相位滤波: 等价于 MATLAB/scipy filtfilt(b, a, x)
    //
    // 算法:
    // 1. 奇对称反射延拓 (两端各 3*filter_order 点) — 与 MATLAB/SciPy 对齐
    // 2. 计算稳态初态使滤波器从延拓信号的初值平稳启动
    // 3. 正向滤波 → 反转 → 反向滤波 → 反转恢复
    // 4. 去除延拓

    int n = signal.size();
    int filterOrder = qMax(b.size(), a.size()) - 1;
    int padLen = 3 * filterOrder;
    if (padLen < 1) padLen = 1;
    // 对齐 MATLAB: padLen 始终为 3*nfilt，即使 padLen >= n
    if (padLen >= n) {
        padLen = n - 1;
        if (padLen < 1) padLen = 1;
    }

    // --- 构建延拓信号 (纯奇对称反射，无clamping — 对齐MATLAB) ---
    int totalLen = n + 2 * padLen;
    QVector<double> padded(totalLen);

    // 前缀: 2*x[0] - x[padLen], 2*x[0] - x[padLen-1], ..., 2*x[0] - x[1]
    for (int i = 0; i < padLen; ++i) {
        padded[padLen - 1 - i] = 2.0 * signal[0] - signal[i + 1];
    }
    // 中间: 原始信号
    for (int i = 0; i < n; ++i) {
        padded[padLen + i] = signal[i];
    }
    // 后缀: 2*x[n-1] - x[n-2], 2*x[n-1] - x[n-3], ..., 2*x[n-1] - x[n-1-padLen]
    for (int i = 0; i < padLen; ++i) {
        padded[padLen + n + i] = 2.0 * signal[n - 1] - signal[n - 2 - i];
    }

    // --- 1. 正向滤波 (带稳态初态) ---
    QVector<double> zi = computeSteadyState(b, a, padded[0]);
    QVector<double> forward = filterSinglePass(b, a, padded, zi);

    // --- 2. 时域反转 ---
    std::reverse(forward.begin(), forward.end());

    // --- 3. 反向滤波 (带稳态初态, 基于反转后的延拓初值) ---
    zi = computeSteadyState(b, a, forward[0]);
    QVector<double> backward = filterSinglePass(b, a, forward, zi);

    // --- 4. 再次反转恢复 ---
    std::reverse(backward.begin(), backward.end());

    // --- 提取中间部分 ---
    QVector<double> result(n);
    for (int i = 0; i < n; ++i) {
        result[i] = backward[padLen + i];
    }

    return result;
}
