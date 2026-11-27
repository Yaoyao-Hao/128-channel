#ifndef FILEPROCESSOR_H
#define FILEPROCESSOR_H

#include <QObject>
#include <QFile>
#include <QVector>
#include <QThread>
#include <QtConcurrent/QtConcurrent>
#include <QMutex>

struct FileBLEData {
    QByteArray ByteRaws;  // 每个数据包存储蓝牙数据点，8ms的数据
    QVector<double> values;  // 每个数据包存储蓝牙数据点，8ms的数据

    QByteArray Bytespike;  // 每个数据包存储蓝牙数据点，8ms的数据
    QVector<uint8_t> spike;  // 每个数据包存储蓝牙128通道spike数据
    bool isUpdated = false;  // 标记数据是否更新
    quint32 index;  // 包的序号
};

class FileProcessor : public QObject
{
    Q_OBJECT

public:
    explicit FileProcessor(QObject *parent = nullptr);
    ~FileProcessor();
    QVector<QVector<double>> readRawBufferfile();
    QVector<QVector<uint8_t>> readSpikeBufferfile();


public slots:
    void processFile(const QString &filePath);
    void cancelProcessing();

    void convertRawData(const QByteArray& raw,FileBLEData& data);
    void processRawData(const QByteArray& raw, FileBLEData& data, int startPos, int length);
    void updateBuffers(const FileBLEData& data);
    QVector<uint8_t> parseSpikeData(const QByteArray& data);

signals:
    void progressUpdated(int value);
    void dataChunkProcessed(const QVector<double> &xData, const QVector<double> &yData);
    void processingFinished();
    void errorOccurred(const QString &error);

private:
    QFile m_file;
    bool m_cancelRequested;
    QMutex m_mutex;  // 声明互斥锁成员变量
    QVector<QVector<double>> m_rawbufferfile;
    QVector<QVector<uint8_t>> m_spikebufferfile;
};

#endif // FILEPROCESSOR_H
