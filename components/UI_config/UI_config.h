#ifndef UI_config_H
#define UI_config_H

#include <QDialog>
#include "DeepseekConfig_class.h"

QT_BEGIN_NAMESPACE
namespace Ui { class UI_config; }
QT_END_NAMESPACE

/*****************************************************************
* 类名称： UI_config
* 功能描述： Deepseek 配置对话框，用于配置 API Key、查询间隔等参数
*           配置通过 protobuf 序列化保存到 DeepseekConfig.bin 文件
******************************************************************/
class UI_config : public QDialog
{
    Q_OBJECT

public:
    /*****************************************************************
    * 函数名称： UI_config
    * 功能描述： 构造函数，初始化配置界面并加载现有配置
    * 参数说明： parent - 父窗口部件
    ******************************************************************/
    explicit UI_config(QWidget *parent = nullptr);

    /*****************************************************************
    * 函数名称： ~UI_config
    * 功能描述： 析构函数
    ******************************************************************/
    ~UI_config();

    void SetCurrentConsumption(double value);
    double GetEditedConsumption() const;

private slots:
    /*****************************************************************
    * 函数名称： on_btnSave_clicked
    * 功能描述： 保存按钮点击响应，保存配置并关闭对话框
    ******************************************************************/
    void on_btnSave_clicked();

    /*****************************************************************
    * 函数名称： on_btnCancel_clicked
    * 功能描述： 取消按钮点击响应，关闭对话框但不保存
    ******************************************************************/
    void on_btnCancel_clicked();

private:
    Ui::UI_config *ui;

    DeepseekConfig_class m_config;  // Protobuf 配置对象
    QString m_configPath;           // 配置文件路径
    double m_editedConsumption;     // 编辑后的今日消耗值
};

#endif // UI_config_H
