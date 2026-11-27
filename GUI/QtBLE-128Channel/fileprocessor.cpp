#include "fileprocessor.h"

#include <QDebug>

constexpr char COMMAND[] = "bc"; // 指令标识
constexpr int COMMAND_INDEX = 10; // 指令固定位置
constexpr int FLAG_LENGTH = 1;
constexpr int DATA_LENGTH = 8;
constexpr int MIN_SIZE_WITH_SPIKE = 360;
constexpr int MIN_SIZE_WITHOUT_SPIKE = 148;
constexpr int PACKET_NUMBER_POS = 3;
constexpr int PACKET_NUMBER_LENGTH = 4;
constexpr int DATA_START_POS = 19;
constexpr int RAW_DATA_LENGTH = 240;
constexpr int SPIKE_DATA_POS = 259;
constexpr int SPIKE_DATA_LENGTH = 128;
constexpr int VALUES_CONVERSION_FACTOR = 120;
constexpr double VALUE_SCALE_FACTOR = 0.195;
constexpr int VALUE_OFFSET = 32767;

FileProcessor::FileProcessor(QObject *parent)
    : QObject(parent)
    , m_cancelRequested(false)
{
    // qRegisterMetaType<DataBlock>("DataBlock");
}

FileProcessor::~FileProcessor()
{
    if (m_file.isOpen()) {
        m_file.close();
    }
}

QVector<QVector<double>> FileProcessor::readRawBufferfile()
{
    QMutexLocker locker(&m_mutex);
    QVector<QVector<double>> data = m_rawbufferfile;
    return data;

}

QVector<QVector<uint8_t> > FileProcessor::readSpikeBufferfile()
{
    QMutexLocker locker(&m_mutex);
    QVector<QVector<uint8_t>> data = m_spikebufferfile;
    return data;
}

void FileProcessor::processFile(const QString &filePath)
{

    m_file.setFileName(filePath);
    if (!m_file.open(QIODevice::ReadOnly)) {
        emit errorOccurred(tr("无法打开文件: %1").arg(filePath));
        return;
    }

    qint64 fileSize = m_file.size();
    qDebug()<<"fileSize"<<fileSize;

    // 设置数据块大小（根据实际需求调整）
    const int CHUNK_SIZE = 387; // 假设每次读取387字节，模拟蓝牙MTU

    // 读取并处理数据
    int chunkCount = 0;
    qint64 totalBytesRead = 0;

    while (!m_file.atEnd()) {
        // 读取一个数据块
        QByteArray chunk = m_file.read(CHUNK_SIZE);
        totalBytesRead = chunk.size();

        qDebug() << "Chunk in hex: " << chunk.toHex();
        if(totalBytesRead>380)
        {
            FileBLEData data;
            convertRawData(chunk,data);
        }
        chunkCount++;
    }
    // 短暂休眠，让UI有机会处理事件
    QThread::msleep(10);
    m_file.close();
    // emit processingFinished();

}

void FileProcessor::cancelProcessing()
{
    m_cancelRequested = true;
}

void FileProcessor::convertRawData(const QByteArray &raw, FileBLEData &data)
{

    // 1. 验证指令位置
    if (COMMAND_INDEX >= raw.size()) {
        qCritical() << "错误: 数据长度不足，无法定位指令";
        return;
    }

    // 2. 检查数据长度是否足够提取基础数据
    if (COMMAND_INDEX + DATA_LENGTH > raw.size()) {
        qCritical() << "错误: 数据长度不足"
                    << "\n需要长度:" << DATA_LENGTH
                    << "\n实际长度:" << raw.size();
        return;
    }

    // 3. 提取包序号（小端转换）
    if (PACKET_NUMBER_POS + PACKET_NUMBER_LENGTH <= raw.size()) {
        QByteArray byteArray = raw.sliced(PACKET_NUMBER_POS, PACKET_NUMBER_LENGTH);
        std::reverse(byteArray.begin(), byteArray.end());
        quint32 result = 0;
        for (int i = 0; i < PACKET_NUMBER_LENGTH; ++i) {
            result = (result << 8) | static_cast<quint8>(byteArray[i]);
        }
        data.index = result / VALUES_CONVERSION_FACTOR;
    } else {
        qWarning() << "警告: 无法提取包序号，数据长度不足";
    }

    // 4. 根据数据长度处理不同类型的数据
    const int rawSize = raw.size();

    if (rawSize >= MIN_SIZE_WITH_SPIKE) {

        processRawData(raw, data, DATA_START_POS, RAW_DATA_LENGTH);
        data.Bytespike = raw.sliced(SPIKE_DATA_POS, SPIKE_DATA_LENGTH);
        qDebug() << "data.Bytespike: " << data.Bytespike.toHex();
        data.spike = parseSpikeData(data.Bytespike);
    } else if (rawSize > MIN_SIZE_WITHOUT_SPIKE) {
        processRawData(raw, data, DATA_START_POS, RAW_DATA_LENGTH);
    } else if (rawSize > DATA_START_POS) {
        data.Bytespike = raw.sliced(DATA_START_POS, rawSize - DATA_START_POS);
        data.spike = parseSpikeData(data.Bytespike);
    }

    // 6. 更新缓冲区
    updateBuffers(data);

}

void FileProcessor::processRawData(const QByteArray &raw, FileBLEData &data, int startPos, int length)
{
    data.ByteRaws = raw.sliced(startPos, length);

    qDebug() << "data.ByteRaws: " << data.ByteRaws.toHex();
    data.values.clear();
    data.values.reserve(length / 2);

    for (int i = startPos; i < startPos + length - 1; i += 2) {
        quint8 lowByte = static_cast<quint8>(raw[i]);
        quint8 highByte = static_cast<quint8>(raw[i + 1]);
        quint16 combined = (static_cast<quint16>(highByte) << 8) | lowByte;
        double value = (static_cast<double>(combined) - 32767.0) * 0.195;
        data.values.push_back(value);
    }

}

void FileProcessor::updateBuffers(const FileBLEData &data)
{
    try {

        QMutexLocker locker(&m_mutex);
        m_rawbufferfile.append(data.values);
        m_spikebufferfile.append(data.spike);

    } catch (const std::exception& e) {
        qWarning() << "写入失败:" << e.what();
    }

}

/**
 spike协议：
前64个字节表示前64通道的spike数据：每8个字节共64位数表示64个通道的spike数据，64个字节表示8ms的数据
后64个字节表示后64通道的spike数据
*/

QVector<uint8_t> FileProcessor::parseSpikeData(const QByteArray &data)
{
    // 验证数据长度
    constexpr int kTotalBytes = 128;
    constexpr int kChannels = 128;
    constexpr int kTimePoints = 8;
    constexpr int kBytesPerMs = 8;

    if (data.size() < kTotalBytes) {
        return {};
    }

    // 预分配结果数组 (128通道 × 8时间点)
    QVector<uint8_t> result(kChannels * kTimePoints, 0);

    // 获取原始数据的指针，避免重复调用data[]
    const uint8_t* rawData = reinterpret_cast<const uint8_t*>(data.constData());
    uint8_t* resultData = result.data();

    // 解析前64字节（0-63通道）
    for (int ch = 0; ch < 64; ++ch) {
        const int group = ch / 8;      // 字节组 (0-7)
        const int bitPos = ch % 8;     // 字节中的位位置 (0-7)
        const int resultBase = ch * kTimePoints; // 结果数组中该通道的起始位置

        for (int t = 0; t < kTimePoints; ++t) {
            const int byteIndex = t * kBytesPerMs + group;
            const uint8_t byte = rawData[byteIndex];

            // qDebug() << "byteIndex " << byteIndex;

            // 直接计算结果位置并赋值
            resultData[resultBase + t] = (byte >> bitPos) & 1;

            // resultData[resultBase + t] = (byte >> bitPos) & 1;
            // qDebug() << "resultData[" << resultBase + t << "] = " << resultData[resultBase + t];
        }
    }

    // 解析后64字节（64-127通道）
    for (int ch = 64; ch < kChannels; ++ch) {
        const int relativeCh = ch - 64;
        const int group = relativeCh / 8;      // 字节组 (0-7)
        const int bitPos = relativeCh % 8;     // 字节中的位位置 (0-7)
        const int resultBase = ch * kTimePoints; // 结果数组中该通道的起始位置

        for (int t = 0; t < kTimePoints; ++t) {
            const int byteIndex = 64 + t * kBytesPerMs + group;
            const uint8_t byte = rawData[byteIndex];

            // qDebug() << "byteIndex " << byteIndex;

            // 直接计算结果位置并赋值
            resultData[resultBase + t] = (byte >> bitPos) & 1;
        }
    }

    return result;

}
