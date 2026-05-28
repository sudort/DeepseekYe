#include "UI_config.h"
#include "ui_UI_config.h"
#include "Driver_deepseek.h"
#include <QCoreApplication>

// 预定义曲线颜色选项
struct ColorOption {
    QString name;
    int rgb;
};

static const ColorOption colorOptions[] = {
    {"蓝色",   0x2E86DE},
    {"红色",   0xE74C3C},
    {"绿色",   0x27AE60},
    {"橙色",   0xE67E22},
    {"紫色",   0x8E44AD},
    {"青色",   0x00BCD4},
    {"黑色",   0x2C3E50},
};
static const int colorOptionCount = sizeof(colorOptions) / sizeof(colorOptions[0]);

/*****************************************************************
* 函数名称： UI_config
* 功能描述： 构造函数，初始化界面控件并加载现有配置
* 参数说明： parent - 父窗口部件
******************************************************************/
UI_config::UI_config(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::UI_config)
{
    ui->setupUi(this);
    setWindowTitle("Deepseek 配置");

    // 填充颜色下拉框
    for (int i = 0; i < colorOptionCount; ++i) {
        ui->comboCurveColor->addItem(colorOptions[i].name, colorOptions[i].rgb);
        ui->comboConsumptionColor->addItem(colorOptions[i].name, colorOptions[i].rgb);
    }

    m_configPath = QCoreApplication::applicationDirPath() + "/" CONFIG_FILE_NAME;

    // 从 protobuf 文件加载配置到界面控件
    if (m_config.Load(m_configPath)) {
        ui->editApiKey->setText(QString::fromUtf8(m_config.Data.api_key));
        ui->spinQueryInterval->setValue(m_config.Data.query_interval);
        ui->spinMaxDataPoints->setValue(m_config.Data.max_data_points);

        // 余额曲线颜色
        int idx = ui->comboCurveColor->findData(m_config.Data.curve_color);
        ui->comboCurveColor->setCurrentIndex(idx >= 0 ? idx : 0);

        // 消耗曲线颜色
        idx = ui->comboConsumptionColor->findData(m_config.Data.consumption_color);
        ui->comboConsumptionColor->setCurrentIndex(idx >= 0 ? idx : 1); // 默认红色

        // Y轴范围
        ui->spinBalanceAxisMin->setValue(m_config.Data.balance_axis_min);
        ui->spinBalanceAxisMax->setValue(m_config.Data.balance_axis_max);
        ui->spinConsumptionAxisMin->setValue(m_config.Data.consumption_axis_min);
        ui->spinConsumptionAxisMax->setValue(m_config.Data.consumption_axis_max);
    } else {
        // 默认值
        ui->editApiKey->setPlaceholderText("请输入 Deepseek API Key");
        ui->spinQueryInterval->setValue(60);
        ui->spinMaxDataPoints->setValue(500);
        ui->comboCurveColor->setCurrentIndex(0);
        ui->comboConsumptionColor->setCurrentIndex(1); // 红色
        ui->spinBalanceAxisMin->setValue(0);
        ui->spinBalanceAxisMax->setValue(0);
        ui->spinConsumptionAxisMin->setValue(0);
        ui->spinConsumptionAxisMax->setValue(0);
    }
}

/*****************************************************************
* 函数名称： ~UI_config
* 功能描述： 析构函数
******************************************************************/
UI_config::~UI_config()
{
    delete ui;
}

/*****************************************************************
* 函数名称： SetCurrentConsumption
* 功能描述： 设置当前今日消耗值到编辑控件
* 参数说明： value - 当前消耗值
******************************************************************/
void UI_config::SetCurrentConsumption(double value)
{
    ui->spinConfigConsumption->setValue(value);
    m_editedConsumption = value;
}

/*****************************************************************
* 函数名称： GetEditedConsumption
* 功能描述： 获取编辑后的今日消耗值
* 返回值：   消耗值
******************************************************************/
double UI_config::GetEditedConsumption() const
{
    return m_editedConsumption;
}

/*****************************************************************
* 函数名称： on_btnSave_clicked
* 功能描述： 保存按钮响应，将配置保存到 protobuf 文件并更新驱动
******************************************************************/
void UI_config::on_btnSave_clicked()
{
    QString apiKey = ui->editApiKey->text().trimmed();
    if (apiKey.isEmpty()) {
        ui->editApiKey->setFocus();
        return;
    }

    // 更新配置数据
    qstrncpy(m_config.Data.api_key, apiKey.toUtf8().constData(),
             sizeof(m_config.Data.api_key));
    m_config.Data.query_interval = ui->spinQueryInterval->value();
    m_config.Data.max_data_points = ui->spinMaxDataPoints->value();
    m_config.Data.curve_color = ui->comboCurveColor->currentData().toInt();
    m_config.Data.consumption_color = ui->comboConsumptionColor->currentData().toInt();
    m_config.Data.balance_axis_min = ui->spinBalanceAxisMin->value();
    m_config.Data.balance_axis_max = ui->spinBalanceAxisMax->value();
    m_config.Data.consumption_axis_min = ui->spinConsumptionAxisMin->value();
    m_config.Data.consumption_axis_max = ui->spinConsumptionAxisMax->value();

    // 今日消耗（运行时值，不保存到配置文件）
    m_editedConsumption = ui->spinConfigConsumption->value();

    // 保存到 protobuf 文件（所有参数已写入）
    m_config.Save(m_configPath);

    // 更新驱动配置
    Driver_deepseek *driver = Driver_deepseek::getInstance();
    driver->SetApiKey(apiKey);
    driver->SetQueryInterval(m_config.Data.query_interval);
    driver->SetCurveParams(m_config.Data.max_data_points,
                           m_config.Data.curve_color,
                           m_config.Data.consumption_color);
    driver->SetAxisRanges(m_config.Data.balance_axis_min,
                          m_config.Data.balance_axis_max,
                          m_config.Data.consumption_axis_min,
                          m_config.Data.consumption_axis_max);

    accept();
}

/*****************************************************************
* 函数名称： on_btnCancel_clicked
* 功能描述： 取消按钮响应，不保存配置直接关闭对话框
******************************************************************/
void UI_config::on_btnCancel_clicked()
{
    reject();
}
