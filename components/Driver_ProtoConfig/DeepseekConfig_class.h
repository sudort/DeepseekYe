#ifndef DEEPSEEKCONFIG_CLASS_H
#define DEEPSEEKCONFIG_CLASS_H

#include <QObject>
#include <QDebug>
#include <QFile>
#include "pb.h"
#include "pb_encode.h"
#include "pb_decode.h"
#include "DeepseekConfig.pb.h"

/*****************************************************************
* 类名称： DeepseekConfig_class
* 功能描述： Deepseek 配置类，提供 protobuf 序列化的配置加载/保存
*           配置以二进制文件存储（含 CRC16 校验）
******************************************************************/
class DeepseekConfig_class : public QObject
{
    Q_OBJECT
public:
    DeepseekConfig_type Data;  // 配置数据

    bool Load(const QString &filePath);
    bool Save(const QString &filePath);

    DeepseekConfig_class();
    ~DeepseekConfig_class();

private:
    unsigned short MakeCRC(const QByteArray &buffer, size_t len);
    QByteArray Encode(bool *status = nullptr);
    bool Decode(const QByteArray &buffer, size_t len);
};

#endif // DEEPSEEKCONFIG_CLASS_H
