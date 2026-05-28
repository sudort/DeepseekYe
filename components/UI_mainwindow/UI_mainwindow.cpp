#include "UI_mainwindow.h"
#include "ui_UI_mainwindow.h"
#include "Driver_deepseek.h"
#include "UI_config.h"
#include <QDateTime>
#include <QDate>
#include <QFont>
#include <QCheckBox>

/*****************************************************************
* 函数名称： UI_MainWindow
* 功能描述： 构造函数，初始化界面、曲线图、倒计时、加载配置并连接信号
* 参数说明： parent - 父窗口部件
******************************************************************/
UI_MainWindow::UI_MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::UI_MainWindow)
    , m_countdownTimer(new QTimer(this))
    , m_refreshCountdown(0)
    , m_prevBalance(0.0)
    , m_todayConsumption(0.0)
    , m_todayDate(0)
{
    ui->setupUi(this);
    setWindowTitle("Deepseek 余额查询");
    setFixedSize(width(), height());

    InitBalancePlot();
    InitConnections();

    // 连接倒计时定时器
    connect(m_countdownTimer, &QTimer::timeout,
            this, &UI_MainWindow::OnCountdownTick);
    m_countdownTimer->start(1000);

    // 初始化倒计时显示
    ui->labelCountdown->setText("下次刷新：--");

    // 初始化自动刷新开关状态
    ui->checkAutoRefresh->setChecked(Driver_deepseek::getInstance()->IsAutoRefreshEnabled());

    // 初始化置顶显示开关状态
    ui->checkTopMost->setChecked(Driver_deepseek::getInstance()->GetWindowTopMost());
    OnTopMostToggled(ui->checkTopMost->isChecked());

    // 启动时自动查询余额
    Driver_deepseek::getInstance()->FetchBalance();
}

/*****************************************************************
* 函数名称： ~UI_MainWindow
* 功能描述： 析构函数
******************************************************************/
UI_MainWindow::~UI_MainWindow()
{
    delete ui;
}

/*****************************************************************
* 函数名称： InitConnections
* 功能描述： 连接 Driver_deepseek 的信号到对应的处理槽函数
******************************************************************/
void UI_MainWindow::InitConnections()
{
    Driver_deepseek *driver = Driver_deepseek::getInstance();

    connect(driver, &Driver_deepseek::balanceUpdated,
            this, &UI_MainWindow::onBalanceUpdated);

    connect(driver, &Driver_deepseek::requestError,
            this, &UI_MainWindow::onRequestError);

    connect(driver, &Driver_deepseek::fetchStarted,
            this, &UI_MainWindow::onFetchStarted);

    connect(ui->checkAutoRefresh, &QCheckBox::toggled,
            this, &UI_MainWindow::OnAutoRefreshToggled);

    connect(ui->checkTopMost, &QCheckBox::toggled,
            this, &UI_MainWindow::OnTopMostToggled);
}

/*****************************************************************
* 函数名称： InitBalancePlot
* 功能描述： 初始化余额历史曲线图，设置轴标签、范围、样式等
******************************************************************/
void UI_MainWindow::InitBalancePlot()
{
    m_balancePlot = new QCustomPlot(this);
    ui->verticalLayout->insertWidget(1, m_balancePlot);

    m_balancePlot->setMinimumHeight(250);

    // --- X 轴（时间） ---
    m_balancePlot->xAxis->setLabel("时间");
    m_balancePlot->xAxis->setTickLabelFont(QFont("Microsoft YaHei", 9));

    QSharedPointer<QCPAxisTickerDateTime> dateTicker(new QCPAxisTickerDateTime);
    dateTicker->setDateTimeFormat("HH:mm:ss");
    m_balancePlot->xAxis->setTicker(dateTicker);

    // --- 左 Y 轴（余额） ---
    m_balancePlot->yAxis->setLabel("总余额");
    m_balancePlot->yAxis->setTickLabelFont(QFont("Microsoft YaHei", 9));
    m_balancePlot->yAxis->setLabelFont(QFont("Microsoft YaHei", 10));

    // --- 右 Y 轴（消耗） ---
    m_yAxisRight = m_balancePlot->axisRect()->addAxis(QCPAxis::atRight);
    m_yAxisRight->setLabel("消耗");
    m_yAxisRight->setLabelFont(QFont("Microsoft YaHei", 10));
    m_yAxisRight->setTickLabelFont(QFont("Microsoft YaHei", 9));
    m_yAxisRight->setLabelColor(QColor(231, 76, 60));       // 红色标签
    m_yAxisRight->setTickLabelColor(QColor(231, 76, 60));    // 红色刻度
    m_yAxisRight->setBasePen(QPen(QColor(231, 76, 60)));
    m_yAxisRight->setTickPen(QPen(QColor(231, 76, 60)));
    m_yAxisRight->setSubTickPen(QPen(QColor(231, 76, 60)));

    // 创建曲线 0：总余额（使用左 Y 轴）
    m_balancePlot->addGraph(m_balancePlot->xAxis, m_balancePlot->yAxis);
    m_balancePlot->graph(0)->setName("总余额");
    m_balancePlot->graph(0)->setLineStyle(QCPGraph::lsLine);

    // 创建曲线 1：消耗（使用右 Y 轴）
    m_balancePlot->addGraph(m_balancePlot->xAxis, m_yAxisRight);
    m_balancePlot->graph(1)->setName("消耗");
    m_balancePlot->graph(1)->setLineStyle(QCPGraph::lsLine);
    m_balancePlot->graph(1)->setPen(QPen(QColor(231, 76, 60), 2));        // 红色线
    m_balancePlot->graph(1)->setScatterStyle(
        QCPScatterStyle(QCPScatterStyle::ssTriangle, 6));

    // 从配置读取曲线参数
    ApplyPlotConfig();

    // 初始范围
    m_balancePlot->xAxis->setRange(0, 10);
    m_balancePlot->yAxis->setRange(0, 100);
    m_yAxisRight->setRange(-1, 1);

    // 轴样式
    m_balancePlot->xAxis->setBasePen(QPen(Qt::darkGray));
    m_balancePlot->yAxis->setBasePen(QPen(Qt::darkGray));
    m_balancePlot->xAxis->setTickPen(QPen(Qt::darkGray));
    m_balancePlot->yAxis->setTickPen(QPen(Qt::darkGray));
    m_balancePlot->xAxis->setSubTickPen(QPen(Qt::darkGray));
    m_balancePlot->yAxis->setSubTickPen(QPen(Qt::darkGray));
    m_balancePlot->xAxis->grid()->setPen(QPen(QColor(200, 200, 200), 0, Qt::DotLine));
    m_balancePlot->yAxis->grid()->setPen(QPen(QColor(200, 200, 200), 0, Qt::DotLine));

    // 允许拖动和缩放
    m_balancePlot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
}

/*****************************************************************
* 函数名称： ApplyPlotConfig
* 功能描述： 从 Driver_deepseek 读取曲线参数并应用到图表
******************************************************************/
void UI_MainWindow::ApplyPlotConfig()
{
    Driver_deepseek *driver = Driver_deepseek::getInstance();

    m_maxDataPoints = driver->GetMaxDataPoints();
    if (m_maxDataPoints < 50) m_maxDataPoints = 50;

    int rgb = driver->GetCurveColor();
    m_curveColor = QColor((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF);

    if (m_balancePlot && m_balancePlot->graphCount() > 0) {
        m_balancePlot->graph(0)->setPen(QPen(m_curveColor, 2));
        m_balancePlot->graph(0)->setScatterStyle(
            QCPScatterStyle(QCPScatterStyle::ssCircle, 5));
    }

    // 消耗曲线颜色
    int consumptionRgb = driver->GetConsumptionColor();
    if (m_balancePlot && m_balancePlot->graphCount() > 1) {
        m_balancePlot->graph(1)->setPen(QPen(
            QColor((consumptionRgb >> 16) & 0xFF,
                   (consumptionRgb >> 8) & 0xFF,
                   consumptionRgb & 0xFF), 2));
        m_balancePlot->graph(1)->setScatterStyle(
            QCPScatterStyle(QCPScatterStyle::ssTriangle, 6));
    }
}

/*****************************************************************
* 函数名称： onBalanceUpdated
* 功能描述： 收到余额更新信号后，更新界面各标签显示并添加曲线数据点
******************************************************************/
void UI_MainWindow::onBalanceUpdated(bool isAvailable,const QString &totalBalance)
{
    ui->labelStatusValue->setText(isAvailable ? "可用" : "不可用");
    ui->labelStatusValue->setStyleSheet(isAvailable ? "color: green;" : "color: red;");

    ui->labelTotalValue->setText(totalBalance);

    ApplyPlotConfig();

    double value = totalBalance.toDouble();
    UpdateBalancePlot(value);
}

/*****************************************************************
* 函数名称： UpdateBalancePlot
* 功能描述： 添加新的余额和消耗数据点到曲线并自动调整范围
* 参数说明： balanceValue - 总余额数值
******************************************************************/
void UI_MainWindow::UpdateBalancePlot(double balanceValue)
{
    double now = QDateTime::currentDateTime().toSecsSinceEpoch();

    // 计算两次刷新间的消耗值（首次为 0）
    double consumption = 0.0;
    if (m_timeData.size() > 0) {
        consumption = m_prevBalance - balanceValue;
    }

    m_timeData.append(now);
    m_balanceData.append(balanceValue);
    m_consumptionData.append(consumption);
    m_prevBalance = balanceValue;

    // 今日消耗（跨日重置，可在配置界面手动修正）
    QDate currentDate = QDate::currentDate();
    int dayOfYear = currentDate.dayOfYear();
    if (m_todayDate != dayOfYear) {
        m_todayDate = dayOfYear;
        m_todayConsumption = 0.0;
    }
    m_todayConsumption += consumption;
    ui->labelTodayConsumptionValue->setText(QString::number(m_todayConsumption, 'f', 2));

    ui->statusbar->showMessage(
        QString("总余额: %1  今日消耗: %2").arg(balanceValue, 0, 'f', 2).arg(m_todayConsumption, 0, 'f', 2), 3000);

    // 修剪到最大数据点数
    while (m_timeData.size() > m_maxDataPoints) {
        m_timeData.removeFirst();
        m_balanceData.removeFirst();
        m_consumptionData.removeFirst();
    }

    // 更新两条曲线
    m_balancePlot->graph(0)->setData(m_timeData, m_balanceData);
    m_balancePlot->graph(1)->setData(m_timeData, m_consumptionData);

    // X 轴范围（显示最近时段，至少 60 秒）
    double timeSpan = qMax(60.0, (m_timeData.last() - m_timeData.first()) * 1.1);
    m_balancePlot->xAxis->setRange(m_timeData.last() - timeSpan, m_timeData.last());

    // 左 Y 轴范围（余额，优先使用配置值，否则自动）
    if (!m_balanceData.isEmpty()) {
        Driver_deepseek *driver = Driver_deepseek::getInstance();
        float cfgMin = driver->GetBalanceAxisMin();
        float cfgMax = driver->GetBalanceAxisMax();
        if (cfgMin < cfgMax) {
            m_balancePlot->yAxis->setRange(cfgMin, cfgMax);
        } else {
            double minVal = *std::min_element(m_balanceData.begin(), m_balanceData.end());
            double maxVal = *std::max_element(m_balanceData.begin(), m_balanceData.end());
            double margin = (maxVal - minVal) * 0.1;
            if (margin < 0.5) margin = 0.5;
            m_balancePlot->yAxis->setRange(qMax(0.0, minVal - margin), maxVal + margin);
        }
    }

    // 右 Y 轴范围（消耗，优先使用配置值，否则自动）
    if (!m_consumptionData.empty()) {
        Driver_deepseek *driver = Driver_deepseek::getInstance();
        float cfgMin = driver->GetConsumptionAxisMin();
        float cfgMax = driver->GetConsumptionAxisMax();
        if (cfgMin < cfgMax) {
            m_yAxisRight->setRange(cfgMin, cfgMax);
        } else {
            double minVal = *std::min_element(m_consumptionData.begin(), m_consumptionData.end());
            double maxVal = *std::max_element(m_consumptionData.begin(), m_consumptionData.end());
            double margin = (maxVal - minVal) * 0.3;
            if (margin < 0.1) margin = 0.5;
            m_yAxisRight->setRange(0, maxVal + margin);
        }
    }

    m_balancePlot->replot();
}

/*****************************************************************
* 函数名称： onRequestError
* 功能描述： 请求出错时在状态栏显示错误信息
******************************************************************/
void UI_MainWindow::onRequestError(const QString &errorMsg)
{
    ui->statusbar->showMessage("错误: " + errorMsg, 5000);

    ui->labelStatusValue->setText("--");
    ui->labelStatusValue->setStyleSheet("");
    ui->labelTotalValue->setText("--");
    ui->labelTodayConsumptionValue->setText("--");
}

/*****************************************************************
* 函数名称： on_btnRefresh_clicked
* 功能描述： 刷新按钮点击，重新获取 Deepseek 账户余额
******************************************************************/
void UI_MainWindow::on_btnRefresh_clicked()
{
    ui->statusbar->showMessage("正在获取余额信息...");
    Driver_deepseek::getInstance()->FetchBalance();
}

/*****************************************************************
* 函数名称： on_btnConfig_clicked
* 功能描述： 配置按钮点击，打开 Deepseek 配置对话框
*           关闭后立即应用配置参数到图表
******************************************************************/
void UI_MainWindow::on_btnConfig_clicked()
{
    UI_config configDialog(this);
    configDialog.SetCurrentConsumption(m_todayConsumption);
    if (configDialog.exec() == QDialog::Accepted) {
        // 如果用户修改了今日消耗值，更新显示
        m_todayConsumption = configDialog.GetEditedConsumption();
        ui->labelTodayConsumptionValue->setText(
            QString::number(m_todayConsumption, 'f', 2));
    }

    // 配置关闭后立即应用参数（颜色、数据点数上限等）
    ApplyPlotConfig();

    // 立即应用 Y 轴范围配置
    Driver_deepseek *driver = Driver_deepseek::getInstance();
    float balMin = driver->GetBalanceAxisMin();
    float balMax = driver->GetBalanceAxisMax();
    if (balMin < balMax)
        m_balancePlot->yAxis->setRange(balMin, balMax);

    float consMin = driver->GetConsumptionAxisMin();
    float consMax = driver->GetConsumptionAxisMax();
    if (consMin < consMax)
        m_yAxisRight->setRange(consMin, consMax);

    if (m_balancePlot) {
        m_balancePlot->replot();
    }
}

/*****************************************************************
* 函数名称： onFetchStarted
* 功能描述： 驱动开始查询余额时触发，重置倒计时
******************************************************************/
void UI_MainWindow::onFetchStarted()
{
    Driver_deepseek *driver = Driver_deepseek::getInstance();
    m_refreshCountdown = driver->GetQueryInterval();

    if (!m_countdownTimer->isActive()) {
        m_countdownTimer->start(1000);
    }
}

/*****************************************************************
* 函数名称： OnCountdownTick
* 功能描述： 每秒更新倒计时标签
******************************************************************/
void UI_MainWindow::OnCountdownTick()
{
    Driver_deepseek *driver = Driver_deepseek::getInstance();

    if (driver->GetApiKey().isEmpty()) {
        ui->labelCountdown->setText("下次刷新：--");
        return;
    }

    if (m_refreshCountdown > 0) {
        ui->labelCountdown->setText(
            QString("下次刷新：%1s").arg(m_refreshCountdown));
        m_refreshCountdown--;
    } else {
        ui->labelCountdown->setText("下次刷新：0s");
    }
}

/*****************************************************************
* 函数名称： OnAutoRefreshToggled
* 功能描述： 自动刷新开关切换时启停驱动定时器
* 参数说明： checked - true 开启自动刷新
******************************************************************/
void UI_MainWindow::OnAutoRefreshToggled(bool checked)
{
    Driver_deepseek::getInstance()->SetAutoRefreshEnabled(checked);

    if (checked) {
        // 开启时立即刷新一次
        Driver_deepseek::getInstance()->FetchBalance();
    } else {
        ui->labelCountdown->setText("下次刷新：--");
    }
}

/*****************************************************************
* 函数名称： OnTopMostToggled
* 功能描述： 置顶显示开关切换时设置窗口置顶属性
* 参数说明： checked - true 窗口置顶
******************************************************************/
void UI_MainWindow::OnTopMostToggled(bool checked)
{
    Driver_deepseek::getInstance()->SetWindowTopMost(checked);

    if (checked) {
        setWindowFlags(windowFlags() | Qt::WindowStaysOnTopHint);
    } else {
        setWindowFlags(windowFlags() & ~Qt::WindowStaysOnTopHint);
    }
    show();
}

