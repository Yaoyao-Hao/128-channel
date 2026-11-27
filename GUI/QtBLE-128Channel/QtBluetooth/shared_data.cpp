#include "shared_data.h"

#include <QSharedMemory>
#include <QBuffer>
#include <QDataStream>
#include <QtEndian>

#include <QDateTime>

// 初始化共享内存
QSharedMemory sharedMem("BLE_DATA_SHM");
QSharedMemory BLEStatusDataMem("BLE_Status_DATA");


constexpr char COMMAND[] = "bc"; // 指令标识
constexpr int COMMAND_INDEX = 10; // 指令固定位置
constexpr int CHANNEL_INDEX = 7; // 指令固定位置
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

QByteArray header = QByteArray::fromHex("91c6");

shared_data::shared_data()
{
    index = 0;
    losspacketindex = 0;
    preindex = currentindex = 0;
    losspacketNum = 2000;
}

QVector<uint8_t> shared_data::parseSpikeData(const QByteArray& data) {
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

            // qDebug() << ch<<"byteIndex " << byteIndex;
            // 直接计算结果位置并赋值
            resultData[resultBase + t] = (byte >> bitPos) & 1;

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

            // qDebug() << ch<<"byteIndex " << byteIndex;

            // 直接计算结果位置并赋值
            resultData[resultBase + t] = (byte >> bitPos) & 1;
            // qDebug() << "resultData[" << resultBase + t << "] = " << resultData[resultBase + t];
        }
    }

    return result;
}


void shared_data::WienerConvert(const QByteArray& data,double &X,double &Y) {
    // 验证数据长度
    QByteArray byteArray = data;
    QMap<double,double> result = {};
    if (byteArray.size() < 8) {
        qWarning() << "数据不足8字节";
        return;
    }

    QDataStream stream(byteArray);
    stream.setByteOrder(QDataStream::LittleEndian);

    qint32 value1, value2;
    stream >> value1 >> value2;
    X = static_cast<double>(value1);
    Y = static_cast<double>(value2);
    qDebug()<< "X::"<<X;
    qDebug()<< "Y::"<<Y;

}

void shared_data::convertRawData(const QByteArray &raw, SharedBLEData& data)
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

    qDebug()<<"raw.indexOf(header):::"<<raw.indexOf(header);
    // 3. 检查是否包含数据头
    if (raw.indexOf(header) == -1) {
        qCritical() << "错误: 不包含数据头";
        return;
    }


    QByteArray ChannelbyteArray = raw.sliced(CHANNEL_INDEX, 2);
    // qDebug()<<"ChannelbyteArray::::"<<ChannelbyteArray.toHex();
    quint32 Channelresult = (ChannelbyteArray[1] << 8) | static_cast<quint8>(ChannelbyteArray[0]);

    data.channel = static_cast<int>(Channelresult);

    // qDebug()<<"data.channel:::"<<data.channel;

    // 3. 提取数据
    data.wienerData.wienerFlag = static_cast<quint8>(raw[COMMAND_INDEX]);
    data.wienerData.wienerResult = raw.sliced(COMMAND_INDEX + 1, DATA_LENGTH);
    qDebug()<<"data.wienerData.wienerResult:::"<<data.wienerData.wienerResult.toHex();

    qDebug()<<"data.wienerData.wienerFlag:::"<<data.wienerData.wienerFlag;

    // qDebug()<<"data.wienerData.wienerResult"<<data.wienerData.wienerResult;

    if(data.wienerData.wienerFlag == true)
    {
        WienerConvert(data.wienerData.wienerResult,data.wienerData.wienerX,data.wienerData.wienerY);
    }

    // 4. 提取包序号（小端转换）
    if (PACKET_NUMBER_POS + PACKET_NUMBER_LENGTH <= raw.size()) {
        QByteArray byteArray = raw.sliced(PACKET_NUMBER_POS, PACKET_NUMBER_LENGTH);
        std::reverse(byteArray.begin(), byteArray.end());
        quint32 result = 0;
        for (int i = 0; i < PACKET_NUMBER_LENGTH; ++i) {
            result = (result << 8) | static_cast<quint8>(byteArray[i]);
        }
        m_currentindex = result / VALUES_CONVERSION_FACTOR;
        data.index = m_currentindex;
    } else {
        qWarning() << "警告: 无法提取包序号，数据长度不足";
    }

    // 更新包丢失统计
    updatePacketLossStats(data.index);

    // 5. 丢包检测和填充
    if (m_lastPacketIndex != UINT32_MAX && m_currentindex > m_lastPacketIndex + 128) {
        quint32 lostPackets = (m_currentindex - m_lastPacketIndex)/128;
        qWarning() << "检测到丢包: 丢失" << lostPackets << "个数据包, 从"
                   << m_lastPacketIndex + 1 << "到" << m_currentindex - 1;

        if(lostPackets>100)
        {
            lostPackets = 100;
        }
        // 填充全零数据包
        for (quint32 i = m_lastPacketIndex + 1; i < m_lastPacketIndex+lostPackets; ++i) {
            SharedBLEData zeroData = createZeroData(i);
            updateBuffers(zeroData);
        }
    }

    // 更新最后接收到的包序号
    if (m_currentindex > m_lastPacketIndex) {
        m_lastPacketIndex = m_currentindex;
    }


    // 5. 根据数据长度处理不同类型的数据
    const int rawSize = raw.size();

    if (rawSize >= MIN_SIZE_WITH_SPIKE) {

        processRawData(raw, data, DATA_START_POS, RAW_DATA_LENGTH);
        data.Bytespike = raw.sliced(SPIKE_DATA_POS, SPIKE_DATA_LENGTH);
        qDebug()<<"data.Bytespike"<<data.Bytespike.toHex();
        data.spike = parseSpikeData(data.Bytespike);
    } else if (rawSize > MIN_SIZE_WITHOUT_SPIKE) {
        // qDebug()<<"rawSize2"<<rawSize;
        processRawData(raw, data, DATA_START_POS, RAW_DATA_LENGTH);
    } else if (rawSize > DATA_START_POS) {
        // qDebug()<<"rawSize3"<<rawSize;
        data.Bytespike = raw.sliced(DATA_START_POS, rawSize - DATA_START_POS);
        data.spike = parseSpikeData(data.Bytespike);
    }

    // 6. 更新缓冲区
    updateBuffers(data);
}
// 创建全零数据包
SharedBLEData shared_data::createZeroData(quint32 packetIndex)
{
    SharedBLEData zeroData;
    zeroData.index = packetIndex;
    zeroData.wienerData.wienerFlag = 0;
    zeroData.wienerData.wienerResult = QByteArray(DATA_LENGTH, 0);
    zeroData.wienerData.wienerX = 0;
    zeroData.wienerData.wienerY = 0;
    zeroData.ByteRaws = QByteArray(RAW_DATA_LENGTH, 0);
    zeroData.Bytespike = QByteArray(SPIKE_DATA_LENGTH, 0);

    // 填充零值
    zeroData.values.resize(RAW_DATA_LENGTH / 2);
    for (int i = 0; i < zeroData.values.size(); ++i) {
        zeroData.values[i] = 0.0;
    }
    // 解析零值的spike数据
    zeroData.spike = parseSpikeData(zeroData.Bytespike);

    return zeroData;
}

// 提取出的数据处理函数
void shared_data::processRawData(const QByteArray& raw, SharedBLEData& data, int startPos, int length)
{
    data.ByteRaws = raw.sliced(startPos, length);

    qDebug()<<"data.ByteRaws"<< data.ByteRaws.toHex();
    data.values.clear();
    data.values.reserve(length);

    for (int i = startPos; i < startPos + length - 1; i += 2) {
        quint8 lowByte = static_cast<quint8>(raw[i]);
        quint8 highByte = static_cast<quint8>(raw[i + 1]);
        quint16 combined = (static_cast<quint16>(highByte) << 8) | lowByte;
        double value = (static_cast<double>(combined) - 32767.0) * 0.195;
        data.values.push_back(value);
    }
}

// 提取出的缓冲区更新函数
void shared_data::updateBuffers(const SharedBLEData& data)
{
    try {
        if(impedanceflag)
        {
            if (m_impedancebuffer.size() < impedancepacket)
            {
                m_impedancebuffer.append(data.values);
            }
            else {
                int replaceIndex = impedanceindex % impedancepacket;
                m_impedancebuffer.replace(replaceIndex, data.values);
            }
            impedanceindex = (impedanceindex + 1) % impedancepacket;
        }
        if (m_buffer.size() < packet) {
            m_buffer.append(data.values);
            m_Rawbuffer.append(data.ByteRaws);
            m_spikebuffer.append(data.spike);
            m_spbuffer.append(data.Bytespike);
        } else {
            int replaceIndex = index % packet;
            m_buffer.replace(replaceIndex, data.values);
            m_Rawbuffer.replace(replaceIndex, data.ByteRaws);
            m_spikebuffer.replace(replaceIndex, data.spike);
            m_spbuffer.replace(replaceIndex, data.Bytespike);
        }
        index = (index + 1) % packet;

        if (m_wienerbuffer.size() < wienerpacket) {
            m_wienerbuffer.append(data.wienerData);

        } else {
            int replaceIndex = wienerindex % wienerpacket;
            m_wienerbuffer.replace(replaceIndex, data.wienerData);
        }
        wienerindex = (wienerindex + 1) % wienerpacket;

        m_currentChannel = data.channel;

    } catch (const std::exception& e) {
        qWarning() << "写入失败:" << e.what();
    }
}

// 提取出的包丢失统计函数
void shared_data::updatePacketLossStats(quint32 currentPacketIndex)
{


    // 如果队列大小超过窗口大小，移除最旧的包序号
    // if (packetHistory.size() >= losspacketNum) {
    //     packetHistory.dequeue();
    // }

    // packetHistory.enqueue(currentPacketIndex);

    // // 当队列达到窗口大小时，开始计算丢包率
    // if (packetHistory.size() == losspacketNum) {
    //     int oldestPacket = static_cast<int>(packetHistory.first());
    //     int newestPacket = static_cast<int>(packetHistory.last());

    //     int diff;

    //     // 处理包序号回绕的情况
    //     if (newestPacket >= oldestPacket) {
    //         diff = newestPacket - oldestPacket;
    //     } else {
    //         // 序号回绕处理
    //         diff = (0xFFFFFFFF - oldestPacket) + newestPacket + 1;
    //     }

    //     if (diff > 0) {
    //         // 期望接收的包数应该是窗口大小减1（从最旧到最新的跨度）
    //         int expectedPackets = losspacketNum;

    //         // 实际接收到的包数
    //         int actualPackets = diff+1;

    //         // 计算丢失的包数
    //         int lostPackets = std::abs(actualPackets - expectedPackets);
    //         packetloss = (lostPackets / static_cast<double>(expectedPackets)) * 100.0;

    //         qDebug() << "Packet loss rate:" << packetloss << "%"

    //                  << "newestPacket:" << newestPacket
    //                  << "oldestPacket:" << oldestPacket

    //                  << "Expected:" << expectedPackets << "packets,"
    //                  << "Received:" << actualPackets << "packets,"
    //                  << "Sequence span:" << diff + 1
    //                  << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    //     } /*else {
    //         // 序号异常
    //         packetloss = 100.0;
    //         qWarning() << "Invalid packet sequence difference:" << diff
    //                    << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    //     }*/
    // }

    if (losspacketindex == 0) {
        preindex = currentPacketIndex;
    } else if (losspacketindex == losspacketNum - 1) {
        int diff  = 0;
        if (currentindex >= preindex) {
            diff = currentindex - preindex;
        } else {
            // 序号回绕处理
            diff = (0xFFFFFFFF - preindex) + currentindex;
        }
        if(diff>0)
        {
            int expectedDiff = losspacketNum;
            packetloss = std::abs(diff - expectedDiff) / static_cast<double>(expectedDiff);

            qDebug() << "Packet loss rate:" << packetloss << "%"
                     << "Expected:" << expectedDiff << "packets,"
                     << "Sequence span:" << diff
                     << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
        }
        else{
            packetloss = 100;
            qWarning() << "当前报序号小于上一次包序号"<< QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
        }

    }
    currentindex = currentPacketIndex;
    losspacketindex = (losspacketindex + 1) % losspacketNum;


}



float hexStringToFloat(const QString &hexString) {

    float result;
    bool ok;
    uint32_t value = hexString.toUInt(&ok, 16);
    if (!ok) {
        qWarning() << "无效的十六进制字符串";
        return 0;
    }

    int sign = (value >> 31) & 0x1;

    // 提取指数位 (8位)
    int exponent = (value >> 23) & 0xFF;

    // 提取尾数位 (23位)
    uint32_t mantissa = value & 0x7FFFFF;

    // 计算尾数对应的十进制小数
    float mantissaValue = 0.0f;
    for (int i = 0; i < 23; ++i) {
        if (mantissa & (1 << (22 - i))) {
            mantissaValue += 1.0f / (1 << (i + 1));
        }
    }
    // 计算最终结果: (-1)^sign × (1 + 尾数值) × 2^(exponent-127)
    result = (sign == 0 ? 1 : -1) * (1 + mantissaValue) * pow(2, exponent - 127);

    return result;

}


void convertstatusData(const QByteArray& statusData,struct BLEStatusData &data) {

    int length = statusData.size();
    qDebug()<<"statusData.size()"<<length;
    if(length!=15)
    {
        return;
    }
    int index =  0;
    while(index < length){
        //读取opcode数据
        uint8_t opcode = static_cast<uint8_t>(statusData[index++]);
        try {
            switch (opcode) {
            case 0x00: { // Battery level (u16)
                if (index + 2 > length) {
                    throw std::runtime_error("Insufficient data for battery level");
                }
                short battery;
                QByteArray byteArray = statusData.mid(index,sizeof(battery));
                // memcpy(&battery, statusData.constData() + index, sizeof(battery));
                bool ok;
                int value = byteArray.toHex().toInt(&ok, 16); // 16 表示十六进制
                if (ok) {
                    battery = static_cast<short>(value);
                    // 使用 shortValue
                } else {
                    qWarning() << "无效";
                }
                data.BatteryLevel = battery;
                index += 2;

                qDebug()<<"battery::"<<data.BatteryLevel ;
                break;
            }
            case 0x01: { // Charge Indicator (u8)
                if (index >= length) {
                    throw std::runtime_error("Insufficient data for charge indicator");
                }
                data.ChargeIndicator = static_cast<uint8_t>(statusData.at(index));
                qDebug()<<"ChargeIndicator::"<<data.ChargeIndicator;
                index += 1;
                break;
            }

            case 0x02: { // temperature (float)
                if (index + 4 > length) {
                    throw std::runtime_error("Insufficient data for temperature");
                }
                float temp;
                QByteArray byteArray = statusData.mid(index,sizeof(temp));
                temp = hexStringToFloat(byteArray.toHex());

                // qDebug()<<"temp"<<byteArray.toHex().toFloat();
                data.temprature = temp;
                qDebug()<<"temprature::"<<data.temprature;
                index += 4;
                break;
            }
            case 0x03: { // humidity (float)
                if (index + 4 > length) {
                    throw std::runtime_error("Insufficient data for humidity");
                }
                float hum;
                QByteArray byteArray = statusData.mid(index,sizeof(hum));
                hum = hexStringToFloat(byteArray.toHex());
                data.humidity = hum;
                qDebug()<<"humidity::"<<data.humidity;
                index += 4;
                break;
            }
            default:
                throw std::runtime_error("Unknown opcode: 0x" +
                                       QString::number(opcode, 16).toStdString());
           }

        } catch (const std::exception& e) {
                qWarning() << "Error parsing opcode 0x" << Qt::hex << opcode
                                      << ":" << e.what();
            }

        }

    //000ff7010102c234000002c0bc75bc
    //000ff7010102c234000002c0b282d3


}

void shared_data::writeBLEDataToSharedMemory(const QByteArray &value)
{
    SharedBLEData data;
    convertRawData(value,data);
    data.isUpdated = true;

    QBuffer buffer;
    buffer.open(QBuffer::ReadWrite);
    QDataStream stream(&buffer);
    stream << data.values << data.spike<<data.isUpdated;  // 序列化数据

    // 锁定共享内存并写入
    if (!sharedMem.isAttached()) {
        if (!sharedMem.create(buffer.size())) {
            qDebug() << "Failed to create shared memory:" << sharedMem.errorString();
            return;
        }
    }

    sharedMem.lock();
    memcpy(sharedMem.data(), buffer.data().data(), buffer.size());
    sharedMem.unlock();

}

SharedBLEData shared_data::readBLEDataFromSharedMemory()
{
    QSharedMemory sharedMem("BLE_DATA_SHM");
    SharedBLEData data;

    if (!sharedMem.attach()) {
        qDebug() << "Failed to attach shared memory:" << sharedMem.errorString();
        return data;
    }

    sharedMem.lock();
    QByteArray shmData(static_cast<const char*>(sharedMem.constData()), sharedMem.size());
    sharedMem.unlock();

    QBuffer buffer(&shmData);
    buffer.open(QBuffer::ReadOnly);
    QDataStream stream(&buffer);
    stream >> data.values >> data.spike >>data.isUpdated;  // 反序列化数据

    return data;

}

void shared_data::writeBLEStatusDataSharedMemory(const QByteArray &value)
{
    BLEStatusData data;
    convertstatusData(value,data);

    QBuffer buffer;
    buffer.open(QBuffer::ReadWrite);
    QDataStream stream(&buffer);
    stream << data.BatteryLevel << data.ChargeIndicator<<data.temprature<<data.humidity;  // 序列化数据

    // 锁定共享内存并写入
    if (!BLEStatusDataMem.isAttached()) {
        if (!BLEStatusDataMem.create(buffer.size())) {
            qDebug() << "Failed to create shared memory:" << BLEStatusDataMem.errorString();
            return;
        }
    }
    BLEStatusDataMem.lock();
    memcpy(BLEStatusDataMem.data(), buffer.data().data(), buffer.size());
    BLEStatusDataMem.unlock();

}

BLEStatusData shared_data::readBLEStatusDataSharedMemory()
{

    QSharedMemory BLEStatusDataMem("BLE_Status_DATA");
    BLEStatusData data;

    if (!BLEStatusDataMem.attach()) {
        qDebug() << "Failed to attach shared memory:" << BLEStatusDataMem.errorString();
        return data;
    }

    BLEStatusDataMem.lock();
    QByteArray shmData(static_cast<const char*>(BLEStatusDataMem.constData()), BLEStatusDataMem.size());
    BLEStatusDataMem.unlock();

    QBuffer buffer(&shmData);
    buffer.open(QBuffer::ReadOnly);
    QDataStream stream(&buffer);
    stream >> data.BatteryLevel >> data.ChargeIndicator>>data.temprature>>data.humidity;  // 反序列化数据
    return data;
}

double shared_data::Calculateimpedance(const QVector<double>& data)
{
    if (data.isEmpty()) {
        return 0.0;
    }
    double maxVal = data[0];
    double minVal = data[0];
    double D = 0;
    double impedanceValue;

    // 找到最大值和最小值
    for (double value : data) {
        if (value > maxVal) {
            maxVal = value;
        }
        if (value < minVal) {
            minVal = value;
        }
    }
    qDebug()<<"maxvalue"<<maxVal;
    qDebug()<<"minVal"<<minVal;
    D = (maxVal - minVal);
    qDebug()<<"---D----"<<D;

    // 输入 data 已经是 uV 单位 (由 processRawData 转换)
    //impedanceValue = ((D * 10 / pow(2, 15))/ dacpower)*pow(10, 6);

    // 阻抗 = 峰峰值/2 / 激励电流  (uV / uA = Ω)
    // 等价于 MATLAB: pp = peak2peak(data_filt); impedance = pp/2/dacpower;
    impedanceValue = ((D / 2.0) / dacpower)*pow(10, 3);

    return impedanceValue;

}

bool shared_data::SaveRawData()
{
    // QString filename = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss")+".bin";
    /*QFile file(filename);
    if (!file.open(QIODevice::WriteOnly)) {
        return false; // 文件打开失败
    }
    qDebug()<<"m_Rawbuffer.size():"<<m_Rawbuffer.size();

    if(m_Rawbuffer.size()<1)
    {
        return false;
    }

    qDebug()<<"start save:";
    // 遍历所有字节数组并写入文件
    for (const QByteArray &byteArray : m_Rawbuffer) {
        if (file.write(byteArray) == -1) {  // 写入失败
            file.close();
            return false;
        }
    }

    // 关闭文件（析构函数也会自动关闭，但显式关闭更清晰）
    file.close();*/
    return true;  // 保存成功

}
