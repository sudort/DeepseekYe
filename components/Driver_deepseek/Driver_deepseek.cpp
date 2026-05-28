#include "Driver_deepseek.h"
#include <QUrl>
#include <QNetworkRequest>
#include <QJsonParseError>
#include <QCoreApplication>

Driver_deepseek* Driver_deepseek::instance = nullptr;

/*****************************************************************
* 函数名称： getInstance
* 功能描述： 获取单例实例，如果实例不存在则创建
* 返回值：   Driver_deepseek* 实例指针
******************************************************************/
Driver_deepseek* Driver_deepseek::getInstance()
{
    if (!instance) {
        instance = new Driver_deepseek();
    }
    return instance;
}

/*****************************************************************
* 函数名称： Driver_deepseek
* 功能描述： 构造函数，初始化网络管理器、定时器并加载配置
* 参数说明： parent - 父对象
******************************************************************/
Driver_deepseek::Driver_deepseek(QObject *parent)
    : QObject(parent)
    , m_networkManager(new QNetworkAccessManager(this))
    , m_timer(new QTimer(this))
    , m_queryInterval(60)
    , m_maxDataPoints(500)
    , m_curveColor(3049182)
    , m_consumptionColor(15158332)
    , m_autoRefreshEnabled(true)
    , m_windowTopMost(false)
    , m_balanceAxisMin(0)
    , m_balanceAxisMax(0)
    , m_consumptionAxisMin(0)
    , m_consumptionAxisMax(0)
{
    m_configPath = QCoreApplication::applicationDirPath() + "/" CONFIG_FILE_NAME;
    LoadConfig();

    // 定时器到期时自动刷新余额
    connect(m_timer, &QTimer::timeout, this, &Driver_deepseek::FetchBalance);

    // 如果已配置 API Key，启动自动刷新
    if (!m_apiKey.isEmpty()) {
        StartAutoRefresh();
    }
}

/*****************************************************************
* 函数名称： ~Driver_deepseek
* 功能描述： 析构函数
******************************************************************/
Driver_deepseek::~Driver_deepseek()
{
}

/*****************************************************************
* 函数名称： SetApiKey
* 功能描述： 设置 Deepseek API Key 并保存配置
*           当 API Key 变更时自动重新配置定时器
* 参数说明： apiKey - API 密钥字符串
******************************************************************/
void Driver_deepseek::SetApiKey(const QString &apiKey)
{
    if (m_apiKey != apiKey) {
        m_apiKey = apiKey;
        SaveConfig();
        emit apiKeyChanged();

        // 根据 API Key 状态启停定时器
        if (m_apiKey.isEmpty()) {
            StopAutoRefresh();
        } else {
            StartAutoRefresh();
            // 设置后立即刷新一次
            FetchBalance();
        }
    }
}

/*****************************************************************
* 函数名称： GetApiKey
* 功能描述： 获取当前设置的 API Key
* 返回值：   QString API 密钥
******************************************************************/
QString Driver_deepseek::GetApiKey() const
{
    return m_apiKey;
}

/*****************************************************************
* 函数名称： SetQueryInterval
* 功能描述： 设置自动查询间隔
* 参数说明： seconds - 间隔秒数（范围 10~3600）
******************************************************************/
void Driver_deepseek::SetQueryInterval(int seconds)
{
    if (seconds < 10) seconds = 10;
    if (seconds > 3600) seconds = 3600;

    m_queryInterval = seconds;

    // 更新定时器间隔
    if (m_timer->isActive()) {
        StartAutoRefresh();
    }
}

/*****************************************************************
* 函数名称： GetQueryInterval
* 功能描述： 获取当前查询间隔（秒）
* 返回值：   间隔秒数
******************************************************************/
int Driver_deepseek::GetQueryInterval() const
{
    return m_queryInterval;
}

/*****************************************************************
* 函数名称： GetMaxDataPoints
* 功能描述： 获取曲线最大数据点数
* 返回值：   最大数据点数
******************************************************************/
int Driver_deepseek::GetMaxDataPoints() const
{
    return m_maxDataPoints;
}

/*****************************************************************
* 函数名称： GetCurveColor
* 功能描述： 获取余额曲线颜色 RGB 值
* 返回值：   RGB 颜色值
******************************************************************/
int Driver_deepseek::GetCurveColor() const
{
    return m_curveColor;
}

/*****************************************************************
* 函数名称： GetConsumptionColor
* 功能描述： 获取消耗曲线颜色 RGB 值
* 返回值：   RGB 颜色值
******************************************************************/
int Driver_deepseek::GetConsumptionColor() const
{
    return m_consumptionColor;
}

/*****************************************************************
* 函数名称： SetCurveParams
* 功能描述： 设置曲线参数并保存配置（数据点数上限、余额颜色、消耗颜色）
* 参数说明： maxPoints - 最大数据点数
*           balanceColor - 余额曲线颜色 RGB
*           consumptionColor - 消耗曲线颜色 RGB
******************************************************************/
void Driver_deepseek::SetCurveParams(int maxPoints, int balanceColor, int consumptionColor)
{
    if (maxPoints < 50) maxPoints = 50;
    if (maxPoints > 5000) maxPoints = 5000;
    m_maxDataPoints = maxPoints;
    m_curveColor = balanceColor;
    m_consumptionColor = consumptionColor;
    SaveConfig();
}

/*****************************************************************
* 函数名称： SetAxisRanges
* 功能描述： 设置 Y 轴范围（0=自动）
******************************************************************/
void Driver_deepseek::SetAxisRanges(float balanceMin, float balanceMax,
                                     float consumptionMin, float consumptionMax)
{
    m_balanceAxisMin = balanceMin;
    m_balanceAxisMax = balanceMax;
    m_consumptionAxisMin = consumptionMin;
    m_consumptionAxisMax = consumptionMax;
    SaveConfig();
}

/*****************************************************************
* 函数名称： GetBalanceAxisMin
* 功能描述： 获取余额 Y 轴最小值
******************************************************************/
float Driver_deepseek::GetBalanceAxisMin() const { return m_balanceAxisMin; }

/*****************************************************************
* 函数名称： GetBalanceAxisMax
* 功能描述： 获取余额 Y 轴最大值
******************************************************************/
float Driver_deepseek::GetBalanceAxisMax() const { return m_balanceAxisMax; }

/*****************************************************************
* 函数名称： GetConsumptionAxisMin
* 功能描述： 获取消耗 Y 轴最小值
******************************************************************/
float Driver_deepseek::GetConsumptionAxisMin() const { return m_consumptionAxisMin; }

/*****************************************************************
* 函数名称： GetConsumptionAxisMax
* 功能描述： 获取消耗 Y 轴最大值
******************************************************************/
float Driver_deepseek::GetConsumptionAxisMax() const { return m_consumptionAxisMax; }

/*****************************************************************
* 函数名称： SetAutoRefreshEnabled
* 功能描述： 启用或禁用自动刷新
* 参数说明： enabled - true 启动定时器，false 停止定时器
******************************************************************/
void Driver_deepseek::SetAutoRefreshEnabled(bool enabled)
{
    m_autoRefreshEnabled = enabled;
    SaveConfig();
    if (enabled) {
        StartAutoRefresh();
    } else {
        StopAutoRefresh();
    }
}

/*****************************************************************
* 函数名称： IsAutoRefreshEnabled
* 功能描述： 获取自动刷新是否已启用
* 返回值：   true 已启用
******************************************************************/
bool Driver_deepseek::IsAutoRefreshEnabled() const
{
    return m_autoRefreshEnabled;
}

/*****************************************************************
* 函数名称： SetWindowTopMost
* 功能描述： 设置窗口置顶开关并保存配置
* 参数说明： enabled - true 窗口置顶
******************************************************************/
void Driver_deepseek::SetWindowTopMost(bool enabled)
{
    if (m_windowTopMost != enabled) {
        m_windowTopMost = enabled;
        SaveConfig();
    }
}

/*****************************************************************
* 函数名称： GetWindowTopMost
* 功能描述： 获取窗口置顶开关状态
* 返回值：   true 窗口置顶
******************************************************************/
bool Driver_deepseek::GetWindowTopMost() const
{
    return m_windowTopMost;
}

/*****************************************************************
* 函数名称： FetchBalance
* 功能描述： 向 Deepseek API 发起 GET 请求，获取账户余额信息
*           请求地址：https://api.deepseek.com/user/balance
*           认证方式：Bearer Token
******************************************************************/
void Driver_deepseek::FetchBalance()
{
    if (m_apiKey.isEmpty()) {
        emit requestError("API Key 未配置，请在配置界面中设置 API Key");
        return;
    }

    emit fetchStarted();

    QUrl url("https://api.deepseek.com/user/balance");
    QNetworkRequest request(url);
    request.setRawHeader("Authorization", ("Bearer " + m_apiKey).toUtf8());
    request.setRawHeader("Accept", "application/json");

    QNetworkReply *reply = m_networkManager->get(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();

        int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() != QNetworkReply::NoError) {
            QString errorMsg = QString("请求失败 [%1]: %2")
                                   .arg(statusCode)
                                   .arg(reply->errorString());
            emit requestError(errorMsg);
            return;
        }

        QByteArray responseData = reply->readAll();
        QJsonParseError parseError;
        QJsonDocument doc = QJsonDocument::fromJson(responseData, &parseError);

        if (parseError.error != QJsonParseError::NoError) {
            emit requestError("JSON 解析失败: " + parseError.errorString());
            return;
        }

        QJsonObject rootObj = doc.object();

        bool isAvailable = rootObj.value("is_available").toBool();

        QJsonArray balanceInfos = rootObj.value("balance_infos").toArray();
        QString currency = "USD";
        QString totalBalance = "0.00";
        QString grantedBalance = "0.00";
        QString toppedUpBalance = "0.00";

        if (!balanceInfos.isEmpty()) {
            QJsonObject firstInfo = balanceInfos[0].toObject();
            currency = firstInfo.value("currency").toString("USD");
            totalBalance = firstInfo.value("total_balance").toString("0.00");
            grantedBalance = firstInfo.value("granted_balance").toString("0.00");
            toppedUpBalance = firstInfo.value("topped_up_balance").toString("0.00");
        }

        emit balanceUpdated(isAvailable,totalBalance);
    });
}

/*****************************************************************
* 函数名称： SaveConfig
* 功能描述： 将全部配置参数保存到 protobuf 配置文件
******************************************************************/
void Driver_deepseek::SaveConfig()
{
    qstrncpy(m_config.Data.api_key, m_apiKey.toUtf8().constData(),
             sizeof(m_config.Data.api_key));
    m_config.Data.query_interval = m_queryInterval;
    m_config.Data.max_data_points = m_maxDataPoints;
    m_config.Data.curve_color = m_curveColor;
    m_config.Data.consumption_color = m_consumptionColor;
    m_config.Data.auto_refresh_enabled = m_autoRefreshEnabled;
    m_config.Data.window_top_most = m_windowTopMost;
    m_config.Data.balance_axis_min = m_balanceAxisMin;
    m_config.Data.balance_axis_max = m_balanceAxisMax;
    m_config.Data.consumption_axis_min = m_consumptionAxisMin;
    m_config.Data.consumption_axis_max = m_consumptionAxisMax;
    m_config.Save(m_configPath);
}

/*****************************************************************
* 函数名称： LoadConfig
* 功能描述： 从 protobuf 配置文件加载全部配置参数
******************************************************************/
void Driver_deepseek::LoadConfig()
{
    if (m_config.Load(m_configPath)) {
        m_apiKey = QString::fromUtf8(m_config.Data.api_key);
        m_queryInterval = m_config.Data.query_interval;
        if (m_queryInterval < 10) m_queryInterval = 10;
        if (m_queryInterval > 3600) m_queryInterval = 3600;
        m_maxDataPoints = m_config.Data.max_data_points;
        if (m_maxDataPoints < 50) m_maxDataPoints = 50;
        if (m_maxDataPoints > 5000) m_maxDataPoints = 5000;
        m_curveColor = m_config.Data.curve_color;
        m_consumptionColor = m_config.Data.consumption_color;
        m_autoRefreshEnabled = m_config.Data.auto_refresh_enabled;
        m_windowTopMost = m_config.Data.window_top_most;
        m_balanceAxisMin = m_config.Data.balance_axis_min;
        m_balanceAxisMax = m_config.Data.balance_axis_max;
        m_consumptionAxisMin = m_config.Data.consumption_axis_min;
        m_consumptionAxisMax = m_config.Data.consumption_axis_max;
    } else {
        // 使用默认值
        m_apiKey.clear();
        m_queryInterval = 60;
        m_maxDataPoints = 500;
        m_curveColor = 3049182;
        m_consumptionColor = 15158332;
        m_windowTopMost = false;
        m_balanceAxisMin = 0;
        m_balanceAxisMax = 0;
        m_consumptionAxisMin = 0;
        m_consumptionAxisMax = 0;
    }
}

/*****************************************************************
* 函数名称： StartAutoRefresh
* 功能描述： 启动定时器，按查询间隔自动刷新余额
*           仅当 API Key 已配置且自动刷新开关打开时启动
******************************************************************/
void Driver_deepseek::StartAutoRefresh()
{
    if (!m_autoRefreshEnabled || m_apiKey.isEmpty()) {
        StopAutoRefresh();
        return;
    }
    m_timer->start(m_queryInterval * 1000);
}

/*****************************************************************
* 函数名称： StopAutoRefresh
* 功能描述： 停止自动刷新定时器
******************************************************************/
void Driver_deepseek::StopAutoRefresh()
{
    m_timer->stop();
}
