#ifndef Driver_deepseek_H
#define Driver_deepseek_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTimer>
#include "DeepseekConfig_class.h"

/*****************************************************************
* 类名称： Driver_deepseek
* 功能描述： Deepseek API 驱动类，负责获取账户余额等信息
*           支持定时自动刷新，配置通过 protobuf 文件持久化
******************************************************************/
class Driver_deepseek : public QObject
{
    Q_OBJECT

public:
    /*****************************************************************
    * 函数名称： getInstance
    * 功能描述： 获取单例实例
    * 返回值：   Driver_deepseek* 实例指针
    ******************************************************************/
    static Driver_deepseek* getInstance();

    /*****************************************************************
    * 函数名称： SetApiKey
    * 功能描述： 设置 Deepseek API Key 并保存配置
    * 参数说明： apiKey - API 密钥字符串
    ******************************************************************/
    void SetApiKey(const QString &apiKey);

    /*****************************************************************
    * 函数名称： GetApiKey
    * 功能描述： 获取当前设置的 API Key
    * 返回值：   QString API 密钥
    ******************************************************************/
    QString GetApiKey() const;

    /*****************************************************************
    * 函数名称： SetQueryInterval
    * 功能描述： 设置自动查询间隔（秒）
    * 参数说明： seconds - 间隔秒数（范围 10~3600）
    ******************************************************************/
    void SetQueryInterval(int seconds);

    /*****************************************************************
    * 函数名称： GetQueryInterval
    * 功能描述： 获取当前查询间隔（秒）
    * 返回值：   间隔秒数
    ******************************************************************/
    int GetQueryInterval() const;

    /*****************************************************************
    * 函数名称： GetMaxDataPoints
    * 功能描述： 获取曲线最大数据点数
    * 返回值：   最大数据点数
    ******************************************************************/
    int GetMaxDataPoints() const;

    /*****************************************************************
    * 函数名称： GetCurveColor
    * 功能描述： 获取余额曲线颜色 RGB 值
    * 返回值：   RGB 颜色值（0xRRGGBB）
    ******************************************************************/
    int GetCurveColor() const;

    /*****************************************************************
    * 函数名称： GetConsumptionColor
    * 功能描述： 获取消耗曲线颜色 RGB 值
    * 返回值：   RGB 颜色值（0xRRGGBB）
    ******************************************************************/
    int GetConsumptionColor() const;

    /*****************************************************************
    * 函数名称： SetCurveParams
    * 功能描述： 设置曲线参数（数据点数上限、余额颜色、消耗颜色）
    ******************************************************************/
    void SetCurveParams(int maxPoints, int balanceColor, int consumptionColor);

    /*****************************************************************
    * 函数名称： SetAxisRanges
    * 功能描述： 设置 Y 轴范围（0=自动）
    ******************************************************************/
    void SetAxisRanges(float balanceMin, float balanceMax,
                       float consumptionMin, float consumptionMax);

    /*****************************************************************
    * 函数名称： GetBalanceAxisMin / GetBalanceAxisMax
    * 功能描述： 获取余额 Y 轴范围
    ******************************************************************/
    float GetBalanceAxisMin() const;
    float GetBalanceAxisMax() const;

    /*****************************************************************
    * 函数名称： GetConsumptionAxisMin / GetConsumptionAxisMax
    * 功能描述： 获取消耗 Y 轴范围
    ******************************************************************/
    float GetConsumptionAxisMin() const;
    float GetConsumptionAxisMax() const;

    /*****************************************************************
    * 函数名称： SetAutoRefreshEnabled
    * 功能描述： 启用或禁用自动刷新
    * 参数说明： enabled - true 启用，false 禁用
    ******************************************************************/
    void SetAutoRefreshEnabled(bool enabled);

    /*****************************************************************
    * 函数名称： IsAutoRefreshEnabled
    * 功能描述： 获取自动刷新是否已启用
    * 返回值：   true 已启用
    ******************************************************************/
    bool IsAutoRefreshEnabled() const;

    /*****************************************************************
    * 函数名称： SetWindowTopMost
    * 功能描述： 设置窗口置顶开关并保存配置
    * 参数说明： enabled - true 窗口置顶
    ******************************************************************/
    void SetWindowTopMost(bool enabled);

    /*****************************************************************
    * 函数名称： GetWindowTopMost
    * 功能描述： 获取窗口置顶开关状态
    * 返回值：   true 窗口置顶
    ******************************************************************/
    bool GetWindowTopMost() const;

    /*****************************************************************
    * 函数名称： FetchBalance
    * 功能描述： 发起请求获取账户余额信息
    *           结果通过信号 balanceUpdated 返回
    ******************************************************************/
    void FetchBalance();

    /*****************************************************************
    * 函数名称： SaveConfig
    * 功能描述： 将当前配置保存到 protobuf 文件
    ******************************************************************/
    void SaveConfig();

    /*****************************************************************
    * 函数名称： LoadConfig
    * 功能描述： 从 protobuf 文件加载配置
    ******************************************************************/
    void LoadConfig();

signals:
    /*****************************************************************
    * 信号名称： balanceUpdated
    * 功能描述： 余额信息更新时触发
    * 参数说明： isAvailable - 账户是否可用
    *           totalBalance - 总余额
    ******************************************************************/
    void balanceUpdated(bool isAvailable,const QString &totalBalance);

    /*****************************************************************
    * 信号名称： requestError
    * 功能描述： 请求失败时触发
    * 参数说明： errorMsg - 错误描述信息
    ******************************************************************/
    void requestError(const QString &errorMsg);

    /*****************************************************************
    * 信号名称： apiKeyChanged
    * 功能描述： API Key 发生变更时触发
    ******************************************************************/
    void apiKeyChanged();

    /*****************************************************************
    * 信号名称： fetchStarted
    * 功能描述： 开始发起余额查询请求时触发，用于同步界面倒计时
    ******************************************************************/
    void fetchStarted();

private:
    explicit Driver_deepseek(QObject *parent = nullptr);
    ~Driver_deepseek();

    static Driver_deepseek* instance;

    QNetworkAccessManager *m_networkManager;
    QString m_apiKey;
    QTimer *m_timer;                    // 自动刷新定时器
    int m_queryInterval;                // 查询间隔（秒）
    int m_maxDataPoints;                // 曲线最大数据点数
    int m_curveColor;                   // 余额曲线颜色 RGB 值
    int m_consumptionColor;             // 消耗曲线颜色 RGB 值
    bool m_autoRefreshEnabled;          // 自动刷新开关
    bool m_windowTopMost;               // 窗口置顶开关
    float m_balanceAxisMin;             // 余额Y轴最小值
    float m_balanceAxisMax;             // 余额Y轴最大值
    float m_consumptionAxisMin;         // 消耗Y轴最小值
    float m_consumptionAxisMax;         // 消耗Y轴最大值
    DeepseekConfig_class m_config;      // Protobuf 配置对象
    QString m_configPath;               // 配置文件路径

    /*****************************************************************
    * 函数名称： StartAutoRefresh
    * 功能描述： 根据当前查询间隔启动自动刷新定时器
    *           仅当 API Key 已配置时启动
    ******************************************************************/
    void StartAutoRefresh();

    /*****************************************************************
    * 函数名称： StopAutoRefresh
    * 功能描述： 停止自动刷新定时器
    ******************************************************************/
    void StopAutoRefresh();
};

#endif // Driver_deepseek_H
