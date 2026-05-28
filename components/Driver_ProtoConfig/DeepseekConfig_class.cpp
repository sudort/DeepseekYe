#include "DeepseekConfig_class.h"

/*****************************************************************
* 函数名称： DeepseekConfig_class
* 功能描述： 构造函数，初始化配置为默认值
******************************************************************/
DeepseekConfig_class::DeepseekConfig_class()
{
    DeepseekConfig_type temp = DeepseekConfig_type_init_default;
    this->Data = temp;
}

DeepseekConfig_class::~DeepseekConfig_class()
{
}

/*****************************************************************
* 函数名称： MakeCRC
* 功能描述： 计算 CRC16 校验值（CRC-16/MODBUS）
* 参数说明： buffer - 数据缓冲区
*            len    - 数据长度
* 返回值：   CRC16 校验值
******************************************************************/
unsigned short DeepseekConfig_class::MakeCRC(const QByteArray &buffer, size_t len)
{
    unsigned short crc = 0xFFFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= (unsigned char)buffer.at(i);
        for (int j = 0; j < 8; j++) {
            if (crc & 0x0001) {
                crc = (crc >> 1) ^ 0xA001;
            } else {
                crc = crc >> 1;
            }
        }
    }
    return crc;
}

/*****************************************************************
* 函数名称： Encode
* 功能描述： 将配置数据编码为 protobuf 二进制格式
* 参数说明： status - 输出编码状态（可选）
* 返回值：   编码后的二进制数据
******************************************************************/
QByteArray DeepseekConfig_class::Encode(bool *status)
{
    pb_ostream_t stream;
    size_t buffer_size;
    QByteArray buffer;

    buffer_size = DeepseekConfig_type_size;
    buffer.resize(buffer_size);

    stream = pb_ostream_from_buffer((pb_byte_t *)buffer.data(), buffer_size);
    bool ok = pb_encode(&stream, DeepseekConfig_type_fields, &Data);
    if (!ok) {
        qWarning() << "DeepseekConfig Encode 失败:" << PB_GET_ERROR(&stream);
        if (status) *status = false;
        return QByteArray();
    }

    buffer.resize(stream.bytes_written);
    if (status) *status = true;
    return buffer;
}

/*****************************************************************
* 函数名称： Decode
* 功能描述： 从 protobuf 二进制数据解码配置
* 参数说明： buffer - 编码后的二进制数据
*            len    - 数据长度
* 返回值：   解码是否成功
******************************************************************/
bool DeepseekConfig_class::Decode(const QByteArray &buffer, size_t len)
{
    pb_istream_t stream = pb_istream_from_buffer((const pb_byte_t *)buffer.data(), len);
    bool ok = pb_decode(&stream, DeepseekConfig_type_fields, &Data);
    if (!ok) {
        qWarning() << "DeepseekConfig Decode 失败:" << PB_GET_ERROR(&stream);
        return false;
    }
    return true;
}

/*****************************************************************
* 函数名称： Load
* 功能描述： 从文件加载配置数据
*           文件格式：[CRC16(2字节)] [Protobuf数据]
* 参数说明： filePath - 配置文件路径
* 返回值：   加载是否成功
******************************************************************/
bool DeepseekConfig_class::Load(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "无法打开配置文件:" << filePath;
        return false;
    }

    QByteArray allData = file.readAll();
    file.close();

    if (allData.size() < 3) {
        qWarning() << "配置文件格式错误（数据过短）";
        return false;
    }

    unsigned short fileCRC = (unsigned char)allData.at(0)
                            | ((unsigned char)allData.at(1) << 8);
    QByteArray protoData = allData.mid(2);

    unsigned short calcCRC = MakeCRC(protoData, protoData.size());
    if (fileCRC != calcCRC) {
        qWarning() << "配置文件 CRC 校验失败";
        return false;
    }

    return Decode(protoData, protoData.size());
}

/*****************************************************************
* 函数名称： Save
* 功能描述： 将配置数据保存到文件
*           文件格式：[CRC16(2字节)] [Protobuf数据]
* 参数说明： filePath - 配置文件路径
* 返回值：   保存是否成功
******************************************************************/
bool DeepseekConfig_class::Save(const QString &filePath)
{
    bool status = false;
    QByteArray protoData = Encode(&status);
    if (!status || protoData.isEmpty()) {
        qWarning() << "配置编码失败，无法保存";
        return false;
    }

    unsigned short crc = MakeCRC(protoData, protoData.size());

    QByteArray fileData;
    fileData.append((char)(crc & 0xFF));
    fileData.append((char)((crc >> 8) & 0xFF));
    fileData.append(protoData);

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "无法写入配置文件:" << filePath;
        return false;
    }

    file.write(fileData);
    file.close();
    return true;
}
