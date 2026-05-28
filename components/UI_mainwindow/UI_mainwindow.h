#ifndef UI_MAINWINDOW_H
#define UI_MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QColor>
#include <QTimer>
#include <QVector>
#include "qcustomplot.h"

QT_BEGIN_NAMESPACE
namespace Ui { class UI_MainWindow; }
QT_END_NAMESPACE

/*****************************************************************
* 类名称： UI_MainWindow
* 功能描述： Deepseek 余额查询系统主窗口
*           显示 Deepseek 账户余额信息及历史曲线，提供刷新和配置功能
******************************************************************/
class UI_MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    /*****************************************************************
    * 函数名称： UI_MainWindow
    * 功能描述： 构造函数，初始化主窗口界面和信号连接
    * 参数说明： parent - 父窗口部件
    ******************************************************************/
    UI_MainWindow(QWidget *parent = nullptr);

    /*****************************************************************
    * 函数名称： ~UI_MainWindow
    * 功能描述： 析构函数
    ******************************************************************/
    ~UI_MainWindow();

private slots:
    /*****************************************************************
    * 函数名称： onBalanceUpdated
    * 功能描述： 余额更新后更新界面显示及曲线
    ******************************************************************/
    void onBalanceUpdated(bool isAvailable,const QString &totalBalance);

    /*****************************************************************
    * 函数名称： onRequestError
    * 功能描述： 请求出错时更新状态提示
    * 参数说明： errorMsg - 错误信息
    ******************************************************************/
    void onRequestError(const QString &errorMsg);

    /*****************************************************************
    * 函数名称： on_btnRefresh_clicked
    * 功能描述： 刷新按钮点击响应，重新获取余额信息
    ******************************************************************/
    void on_btnRefresh_clicked();

    /*****************************************************************
    * 函数名称： on_btnConfig_clicked
    * 功能描述： 配置按钮点击，打开配置对话框
    ******************************************************************/
    void on_btnConfig_clicked();

    /*****************************************************************
    * 函数名称： onFetchStarted
    * 功能描述： 驱动开始查询余额时触发，重置倒计时
    ******************************************************************/
    void onFetchStarted();

    /*****************************************************************
    * 函数名称： OnCountdownTick
    * 功能描述： 每秒更新倒计时标签
    ******************************************************************/
    void OnCountdownTick();

    /*****************************************************************
    * 函数名称： OnAutoRefreshToggled
    * 功能描述： 自动刷新开关切换响应，启停定时器
    * 参数说明： checked - true 开启自动刷新
    ******************************************************************/
    void OnAutoRefreshToggled(bool checked);

    /*****************************************************************
    * 函数名称： OnTopMostToggled
    * 功能描述： 置顶显示开关切换响应
    * 参数说明： checked - true 窗口置顶
    ******************************************************************/
    void OnTopMostToggled(bool checked);

private:
    /*****************************************************************
    * 函数名称： InitConnections
    * 功能描述： 初始化信号槽连接
    ******************************************************************/
    void InitConnections();

    /*****************************************************************
    * 函数名称： InitBalancePlot
    * 功能描述： 初始化余额历史曲线图
    ******************************************************************/
    void InitBalancePlot();

    /*****************************************************************
    * 函数名称： UpdateBalancePlot
    * 功能描述： 添加新的余额数据点到曲线并刷新显示
    * 参数说明： balanceValue - 总余额数值
    ******************************************************************/
    void UpdateBalancePlot(double balanceValue);

    /*****************************************************************
    * 函数名称： ApplyPlotConfig
    * 功能描述： 从驱动读取曲线参数（颜色、数据点数上限）并应用到图表
    ******************************************************************/
    void ApplyPlotConfig();

    Ui::UI_MainWindow *ui;

    QCustomPlot *m_balancePlot;         // 余额曲线图
    QCPAxis *m_yAxisRight;             // 右侧 Y 轴（消耗）
    QVector<double> m_timeData;         // 时间戳数据
    QVector<double> m_balanceData;      // 余额数值数据
    QVector<double> m_consumptionData;  // 消耗数值数据
    double m_prevBalance;               // 上次余额，用于计算消耗
    int m_maxDataPoints;                // 曲线最大数据点数
    QColor m_curveColor;                // 曲线颜色
    QTimer *m_countdownTimer;           // 倒计时定时器（1秒间隔）
    int m_refreshCountdown;             // 距离下次刷新的剩余秒数
    double m_todayConsumption;          // 今日累计消耗
    int m_todayDate;                    // 今日日期（用于跨日重置）
};

#endif // UI_MAINWINDOW_H
