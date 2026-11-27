#ifndef SHARED_DATA_H
#define SHARED_DATA_H

#include <QVector>
#include <QQueue>
#include<qdebug.h>
#include <QFile>
#include <QDataStream>


struct wiener {
    QByteArray  wienerResult;
    double wienerX;
    double wienerY;
    bool wienerFlag;

};

struct SharedBLEData {
    QByteArray ByteRaws;  // 每个数据包存储蓝牙数据点，8ms的数据
    QVector<double> values;  // 每个数据包存储蓝牙数据点，8ms的数据
    QVector<double> impendanceData;  // 每个数据包存储蓝牙数据点，8ms的数据
    QByteArray Bytespike;  // 每个数据包存储蓝牙数据点，8ms的数据
    QVector<uint8_t> spike;  // 每个数据包存储蓝牙128通道spike数据
    bool isUpdated = false;  // 标记数据是否更新
    quint32 index;  // 包的序号
    int channel;  //通道号
    wiener wienerData;
};

struct BLEStatusData {
    short BatteryLevel;  // 电量
    uint8_t ChargeIndicator;  // 充电状态
    float temprature;  // 温度
    float humidity;  // 湿度
};
class shared_data
{
public:
    shared_data();

    // 定义常量
    const int TIME_MS = 8;        // 8ms 数据
    const int CHANNELS = 128;     // 128 个通道
    const int BYTES_PER_MS = 16;  // 每毫秒 16 字节 (128 通道 / 8)

    int packet = 250;//数据包的个数

    int wienerpacket = 625;//数据包的个数

    int impedancepacket = 25;//阻抗测试数据包的个数

    bool impedanceflag = false;//阻抗测试数据包的个数

    int index = 0;

    int wienerindex = 0;

    int impedanceindex = 0;

    int losspacketindex = 0;

    quint32 preindex;
    quint32 currentindex;

    quint32 m_currentindex;

    int m_currentChannel = 0;

    QQueue<quint32> packetHistory; // 存储最近2000个包的序号
    int losspacketNum = 2000;
    double packetloss = 0;

    double dacpower = 3.6125;//阻抗激励电流

    quint32 m_lastPacketIndex = 0;
    QVector<QVector<double>> m_buffer;
    QVector<QVector<double>> m_impedancebuffer;
    QVector<QVector<uint8_t>> m_spikebuffer;
    QVector<QByteArray> m_Rawbuffer;
    QVector<QByteArray> m_spbuffer;

    QVector<wiener> m_wienerbuffer;

    void convertRawData(const QByteArray& raw,SharedBLEData& data);
    void writeBLEDataToSharedMemory(const QByteArray &value);

    SharedBLEData readBLEDataFromSharedMemory();

    void writeBLEStatusDataSharedMemory(const QByteArray &value);

    BLEStatusData readBLEStatusDataSharedMemory();

    SharedBLEData createZeroData(quint32 packetIndex);

    double Calculateimpedance(const QVector<double>& data);

    bool SaveRawData();

    void processRawData(const QByteArray& raw, SharedBLEData& data, int startPos, int length);
    void updateBuffers(const SharedBLEData& data);
    void updatePacketLossStats(quint32 currentPacketIndex);
    QVector<uint8_t> parseSpikeData(const QByteArray& data);
    void  WienerConvert(const QByteArray& data,double &X,double &Y);

};

#endif // SHARED_DATA_H
