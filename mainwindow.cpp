#include "mainwindow.h"
#include <QMessageBox>
#include <QDateTime>
#include <QTimer>
#include <QRandomGenerator>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , serialPort(new QSerialPort(this))
{
    setupUI();
    // 刷新串口列表
    refreshSerialPorts();
    connect(serialPort, &QSerialPort::readyRead, this, &MainWindow::onReadyRead);
    m_lastTime = QDateTime::currentDateTime();
}

MainWindow::~MainWindow()
{
    if (serialPort && serialPort->isOpen())
    {
        serialPort->close();
    }
}

void MainWindow::setupUI()
{
    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);

    // 串口选择区域
    QHBoxLayout *portLayout = new QHBoxLayout();
    portLayout->addWidget(new QLabel("串口"));
    portComboBox = new QComboBox();
    portLayout->addWidget(portComboBox,2);
    // 波特率
    portLayout->addWidget(new QLabel("波特率"));
    baudRateComboBox = new QComboBox();
    baudRateComboBox->addItems({"9600", "19200", "38400", "57600", "115200"});
    baudRateComboBox->setCurrentText("115200");
    portLayout->addWidget(baudRateComboBox,1);
    portLayout->addStretch(3);
    openButton = new QPushButton("打开串口");
    closeButton = new QPushButton("关闭串口");
    // 初始不可用
    closeButton->setEnabled(false);
    portLayout->addWidget(openButton,1);
    portLayout->addWidget(closeButton,1);
    // 刷新按钮
    QPushButton *refreshButton = new QPushButton("刷新串口");
    portLayout->addWidget(refreshButton,1);

    // 数据发送
    QHBoxLayout *sendLayout = new QHBoxLayout();
    sendLayout->addWidget(new QLabel("发送区"));
    sendLineEdit = new QLineEdit();
    sendButton = new QPushButton("发送");
    sendLayout->addWidget(sendLineEdit,2);
    sendLayout->addWidget(sendButton,1);
    sendLayout->addStretch(2);
    sendLayout->addWidget(new QLabel("设备号"));
    bleMacEdit = new QLineEdit();
    //bleMacEdit->setText("FD000000004A");
    bleMacEdit->setText("FD000000006D");
    connectBleButton = new QPushButton("连接");
    sendLayout->addWidget(bleMacEdit,2);
    sendLayout->addWidget(connectBleButton,1);

    // 数据接收
    QVBoxLayout *receiveLayout  = new QVBoxLayout();
    receiveLayout->addWidget(new QLabel("串口数据接收"));
    receiveTextEdit = new QTextEdit();
    receiveLayout ->addWidget(receiveTextEdit);
    receiveTextEdit->setReadOnly(true);

    // CSV记录控制
    QHBoxLayout *waveSetLayout = new QHBoxLayout();
    waveSetLayout->addStretch(5);
    recordButton = new QPushButton("开始记录CSV");
    recordButton->setCheckable(true);
    recordButton->setStyleSheet(
        "QPushButton { background-color: #FFA500; color: white; }"
        "QPushButton:checked { background-color: #32CD32; color: white; }"
        );
    waveSetLayout->addWidget(recordButton,1);

    recordStatusLabel = new QLabel("记录状态: 未开始");
    recordStatusLabel->setStyleSheet("QLabel { background-color: #666666; color: white; padding: 5px; }");
    waveSetLayout->addWidget(recordStatusLabel, 1);
    runStopButton = new QPushButton("运行/停止");
    waveSetLayout->addWidget(runStopButton, 1);  // 比例 1
    // 启用按钮可切换模式
    runStopButton->setCheckable(true);
    runStopButton->setStyleSheet(
        "QPushButton { background-color: red; color: white; }"
        "QPushButton:hover { background-color: #ff3333; }"
        "QPushButton:pressed { background-color: green; }"
        "QPushButton:checked{"" background-color: green;color: yellow""}"
        );

    // 在波形设置布局(waveSetLayout)后添加跌落状态显示
    QHBoxLayout *dropStatusLayout = new QHBoxLayout();
    // 跌落状态标签
    dropStatusLabel = new QLabel("跌落状态: 正常");
    dropStatusLabel->setStyleSheet("QLabel { background-color: #32CD32; color: white; padding: 8px; border-radius: 4px; font-weight: bold; }");
    dropStatusLayout->addWidget(dropStatusLabel, 1);
    // 跌落阶段进度条
    dropPhaseProgress = new QProgressBar();
    dropPhaseProgress->setRange(0, 5);
    dropPhaseProgress->setValue(0);
    dropPhaseProgress->setFormat("阶段: %v/5 - 正常");
    dropPhaseProgress->setStyleSheet(
        "QProgressBar {"
        "    border: 2px solid grey;"
        "    border-radius: 5px;"
        "    text-align: center;"
        "    background-color: #2E2E2E;"
        "    color: white;"
        "}"
        "QProgressBar::chunk {"
        "    background-color: #32CD32;"
        "    width: 20px;"
        "}"
        );
    dropStatusLayout->addWidget(dropPhaseProgress, 2);

    // 跌落事件日志区域
    QHBoxLayout *dropLogLayout = new QHBoxLayout();
    dropLogLayout->addWidget(new QLabel("跌落事件日志"));
    dropEventLog = new QTextEdit();
    dropEventLog->setMaximumHeight(120);
    dropEventLog->setReadOnly(true);
    dropEventLog->setStyleSheet(
        "QTextEdit {"
        "    background-color: #1E1E1E;"
        "    color: #00FF00;"
        "    font-family: 'Courier New';"
        "    font-size: 10pt;"
        "    border: 1px solid #555;"
        "}"
        );
    //mainLayout->addWidget(dropEventLog);

    // 波形显示区域
    QHBoxLayout *waveLayout = new QHBoxLayout();
    customPlot = new QCustomPlot();
    // 设置整个 QCustomPlot 的背景为黑色
    //customPlot->setBackground(QBrush(QColor("#1e1e1e")));
    customPlot->setBackground(QBrush(QColor(0x1e1e1e)));
    // 添加3条曲线
    customPlot->addGraph();// x
    customPlot->addGraph();// y
    customPlot->addGraph();// z
    customPlot->addGraph();//
    customPlot->graph(0)->setPen(QPen(Qt::yellow, 2));
    customPlot->graph(1)->setPen(QPen(Qt::green, 2));
    customPlot->graph(2)->setPen(QPen(Qt::blue, 2));
    customPlot->graph(3)->setPen(QPen(Qt::red, 2));
    // 轴基线颜色
    customPlot->xAxis->setBasePen(QPen(Qt::lightGray, 1));
    customPlot->yAxis->setBasePen(QPen(Qt::lightGray, 1));
    // 刻度标签颜色
    customPlot->xAxis->setTickLabelColor(Qt::lightGray);
    customPlot->yAxis->setTickLabelColor(Qt::lightGray);
    // 设置坐标轴标签（可选）
    customPlot->xAxis->setLabel("样本数量");
    customPlot->xAxis->setLabelFont(QFont("Arial", 16));
    customPlot->xAxis->setLabelColor(Qt::white);
    //
    customPlot->yAxis->setLabel("加速度/g");
    customPlot->yAxis->setLabelFont(QFont("Arial", 16));
    customPlot->yAxis->setLabelColor(Qt::white);
    // 设置坐标轴范围（初始范围，后面可以动态调整）
    customPlot->xAxis->setRange(0, 100);               // 显示 100 个
    customPlot->xAxis->setTickPen(QPen(Qt::lightGray));   // 主刻度
    customPlot->xAxis->setSubTickPen(QPen(Qt::lightGray));// 次刻度
    customPlot->yAxis->setRange(-32768, 32767);        // y 轴范围
    // 使用 QCPAxisTickerText 自定义Y轴刻度位置和标签
    QSharedPointer<QCPAxisTickerText> yTicker(new QCPAxisTickerText);
    yTicker->addTicks({
        {-32768, "-16g"},
        //{-30720,"-30720,-15g"},
        {-28672,"-14g"},
        //{-26624,"-26624,-13g"},
        {-24576,"-12g"},
        //{-22528,"-22528,-11g"},
        {-20480,"-10g"},
        //{-18432,"-18432,-9g"},
        {-16384,"-8g"},
        //{-14336,"(-14336,-7g)"},
        {-12288,"-6g"},
        //{-10240,"-10240,-5g"},
        {-8192,"-4g"},
        //{-6114,"-6114,-3g"},
        {-4096,"-2g"},
        //{-2048,"-2048,-1g"},
        {0, "0g"},
        //{2048,"(2048,1g)"},
        {4096,"2g"},
        //{6114,"(6114,3g)"},
        {8192,"4g"},
        //{10240,"10240,5g"},
        {12288,"6g"},
        //{14336,"14336,7g"},
        {16384,"8g"},
        //{18432,"18432,9g"},
        {20480,"10g"},
        //{22528,"22528,11g"},
        {24576,"12g"},
        //{26624,"26624,13g"},
        {28672,"14g"},
        //{30720,"30720,15g"},
        {32767, "16g"}
    });
    customPlot->yAxis->setTicker(yTicker);
    // 设置刻度样式
    customPlot->yAxis->setTickPen(QPen(Qt::lightGray));   // 主刻度
    customPlot->yAxis->setSubTickPen(QPen(Qt::lightGray));// 次刻度
    customPlot->yAxis->setTickLabelFont(QFont("Arial", 8, QFont::Bold));
    // 启用网格（可选）
    customPlot->xAxis->grid()->setPen(QPen(Qt::lightGray, 0.5, Qt::DotLine));
    customPlot->yAxis->grid()->setPen(QPen(Qt::lightGray, 0.5, Qt::DotLine));
    customPlot->xAxis->grid()->setVisible(true);
    customPlot->yAxis->grid()->setVisible(true);
    // 初始化数据容器，最多显示100个点滚动窗口
    xData.resize(dataCount);
    y1Data.resize(dataCount);
    y2Data.resize(dataCount);
    y3Data.resize(dataCount);
    yData.resize(dataCount);
    for (int i = 0; i < dataCount; ++i)
    {
        xData[i] = i;
    }
    for (int i = 0; i < dataCount; ++i)
    {
        y1Data[i] = 0;
        y2Data[i] = 0;
        y3Data[i] = 0;
        yData[i] = 0;
    }
    // 给曲线设置初始数据
    customPlot->graph(0)->setData(xData, y1Data);
    customPlot->graph(1)->setData(xData, y2Data);
    customPlot->graph(2)->setData(xData, y3Data);
    customPlot->graph(3)->setData(xData, yData);
    // 帧间隔
    dynamicTextRefreshRate[0] = new QCPItemText (customPlot);
    dynamicTextRefreshRate[0]->position->setType(QCPItemPosition::ptAxisRectRatio);  // 位置基于轴矩形比例
    dynamicTextRefreshRate[0]->position->setCoords(0.9, 0.1); // (x=50%, y=10%)
    dynamicTextRefreshRate[0]->setText("帧间隔: --");
    dynamicTextRefreshRate[0]->setFont(QFont("Arial", 16));
    dynamicTextRefreshRate[0]->setColor(Qt::white);
    // x轴加速度
    dynamicTextAccX = new QCPItemText (customPlot);
    dynamicTextAccX->position->setType(QCPItemPosition::ptAxisRectRatio);  // 位置基于轴矩形比例
    dynamicTextAccX->position->setCoords(0.9, 0.6); // (x=50%, y=10%)
    dynamicTextAccX->setText("X轴加速度:---");
    dynamicTextAccX->setFont(QFont("Arial", 16));
    dynamicTextAccX->setColor(Qt::yellow);
    // y轴加速度
    dynamicTextAccY = new QCPItemText (customPlot);
    dynamicTextAccY->position->setType(QCPItemPosition::ptAxisRectRatio);  // 位置基于轴矩形比例
    dynamicTextAccY->position->setCoords(0.9, 0.7); // (x=50%, y=10%)
    dynamicTextAccY->setText("Y轴加速度:---");
    dynamicTextAccY->setFont(QFont("Arial", 16));
    dynamicTextAccY->setColor(Qt::green);
    // z轴加速度
    dynamicTextAccZ = new QCPItemText (customPlot);
    dynamicTextAccZ->position->setType(QCPItemPosition::ptAxisRectRatio);  // 位置基于轴矩形比例
    dynamicTextAccZ->position->setCoords(0.9, 0.8); // (x=50%, y=10%)
    dynamicTextAccZ->setText("Z轴加速度:---");
    dynamicTextAccZ->setFont(QFont("Arial", 16));
    dynamicTextAccZ->setColor(Qt::blue);
    // 合加速度
    dynamicTextAccR = new QCPItemText (customPlot);
    dynamicTextAccR->position->setType(QCPItemPosition::ptAxisRectRatio);  // 位置基于轴矩形比例
    dynamicTextAccR->position->setCoords(0.9, 0.9); // (x=50%, y=10%)
    dynamicTextAccR->setText("合加速度:---");
    dynamicTextAccR->setFont(QFont("Arial", 16));
    dynamicTextAccR->setColor(Qt::red);
    // 重绘图表
    customPlot->replot();
    // 初始显示
    waveLayout->addWidget(customPlot);

    // 加入主布局
    mainLayout->addLayout(portLayout);
    mainLayout->addLayout(sendLayout);
    mainLayout->addLayout(receiveLayout);
    mainLayout->addLayout(waveSetLayout);
    // 添加到主布局（放在波形设置布局之后）
    mainLayout->addLayout(dropStatusLayout);
    mainLayout->addLayout(dropLogLayout);
    mainLayout->addLayout(waveLayout);

    // 调整布局拉伸比例
    mainLayout->setStretch(0, 0);  // 串口
    mainLayout->setStretch(1, 0);  // 发送
    mainLayout->setStretch(2, 1);  // 接收区
    mainLayout->setStretch(3, 0);  // 波形设置
    mainLayout->setStretch(4, 0);  // 跌落状态
    mainLayout->setStretch(5, 1);  // 跌落日志
    mainLayout->setStretch(6, 4);  // 波形显示

    setCentralWidget(centralWidget);
    resize(1000, 800);

    // 打开串口
    connect(openButton, &QPushButton::clicked, this, &MainWindow::onOpenPort);
    // 关闭串口
    connect(closeButton, &QPushButton::clicked, this, &MainWindow::onClosePort);
    // 刷新串口
    connect(refreshButton, &QPushButton::clicked, this, &MainWindow::refreshSerialPorts);
    // 发送按钮
    connect(sendButton, &QPushButton::clicked, this, &MainWindow::onSendData);
    // 连接蓝牙
    connect(connectBleButton, &QPushButton::clicked, this, &MainWindow::onConnectBle);
    // 运行/停止波形
    connect(runStopButton, &QPushButton::clicked, this, &MainWindow::onRunStopWave);
    // 记录到CSV
    connect(recordButton, &QPushButton::clicked, this, &MainWindow::onRecordButtonClicked);
}

// 刷新串口信息
void MainWindow::refreshSerialPorts()
{
    portComboBox->clear();
    const auto ports = QSerialPortInfo::availablePorts();

    for (const QSerialPortInfo &info : ports)
    {
        portComboBox->addItem(info.portName() + " (" + info.description() + ")");
    }
}


/*!
 * \brief   打开串口
 * \param   none
 * \return  none
 * \sa
 */
void MainWindow::onOpenPort()
{
    if (serialPort->isOpen())
    {
        return;
    }

    QString portName = portComboBox->currentText().split(" ").first();
    serialPort->setPortName(portName);

    int baud = baudRateComboBox->currentText().toInt();
    serialPort->setBaudRate(baud);
    // 默认8位数据位、无校验位、一位停止位、无流控
    serialPort->setDataBits(QSerialPort::Data8);
    serialPort->setParity(QSerialPort::NoParity);
    serialPort->setStopBits(QSerialPort::OneStop);
    serialPort->setFlowControl(QSerialPort::NoFlowControl);

    if (serialPort->open(QIODevice::ReadWrite))
    {
        openButton->setEnabled(false);
        closeButton->setEnabled(true);
        portComboBox->setEnabled(false);
        baudRateComboBox->setEnabled(false);
        receiveTextEdit->append(tr("[INFO] 串口已打开: %1, 波特率: %2").arg(portName).arg(baud));
    }
    else
    {
        QMessageBox::critical(this, tr("错误"), tr("无法打开串口: %1").arg(serialPort->errorString()));
    }
}

/*!
 * \brief   关闭串口后的系列操作
 * \param   none
 * \return  none
 * \sa
 */
void MainWindow::onClosePort()
{
    if (!serialPort->isOpen())
    {
        return;
    }

    // 关闭记录
    if (isRecording)
    {
        onRecordButtonClicked();
    }

    serialPort->close();
    openButton->setEnabled(true);
    closeButton->setEnabled(false);
    portComboBox->setEnabled(true);
    baudRateComboBox->setEnabled(true);
    receiveTextEdit->append(tr("[INFO] 串口已关闭"));
}

/*!
 * \brief   运行停止波形按钮
 * \param   none
 * \return  none
 * \sa
 */
void MainWindow::onRunStopWave()
{
    // 添加空指针检查
    if (!serialPort || !runStopButton || !receiveTextEdit)
    {
        qDebug() << "Error: Critical components not initialized";
        return;
    }

    if (!serialPort->isOpen())
    {
        return;
    }
    bool isChecked = runStopButton->isChecked();
    qDebug() << "Button checked state:" << isChecked;  // true=选中，false=未选中
    if (isChecked)
    {
        receiveTextEdit->append(tr("[INFO] 开始显示波形"));
    }
    else
    {
        receiveTextEdit->append(tr("[INFO] 停止显示波形"));
    }

}

/*!
 * \brief   串口发送数据
 * \param   none
 * \return  none
 * \sa
 */
void MainWindow::onSendData()
{
    if (!serialPort->isOpen())
    {
        QMessageBox::warning(this, tr("警告"), tr("请先打开串口"));
        return;
    }

    QString data = sendLineEdit->text();
    if (data.isEmpty())
    {
        QMessageBox::warning(this, tr("警告"), tr("发送内容不能为空"));
        return;
    }

    qint64 written = serialPort->write(data.toUtf8()); // 发送UTF-8编码的数据
    if (written == -1)
    {
        receiveTextEdit->append(tr("[ERROR] 发送失败: %1").arg(serialPort->errorString()));
    }
    else
    {
        receiveTextEdit->append(tr("[SEND] %1").arg(data));
        sendLineEdit->clear();
    }
}

/*!
 * \brief   连接从机蓝牙，通过MAC地址
 * \param   none
 * \return  none
 * \sa
 */
void MainWindow::onConnectBle()
{
    if (!serialPort->isOpen())
    {
        QMessageBox::warning(this, tr("警告"), tr("请先打开串口"));
        return;
    }

    QString data = bleMacEdit->text();
    if (data.isEmpty())
    {
        QMessageBox::warning(this, tr("警告"), tr("请输入正确的蓝牙MAC地址"));
        return;
    }

    // 1. 发送进入AT模式的指令（假设 "+++a" 是进入AT模式）
    serialPort->write("+++a");
    qDebug() << "[DEBUG]AT Mode: +++a";

    // 2. 延迟1秒后发送 AT+SCAN
    QTimer::singleShot(500, this, [this, data]()
    {
        serialPort->write("AT+SCAN\r\n");
        qDebug() << "[DEBUG]Scan command sent: AT+SCAN";
        // 3. 延迟600ms后发送目标数据（如MAC地址）
        QTimer::singleShot(1000, this, [this, data]()
        {
            qint64 written = serialPort->write("AT+CONN="+data.toUtf8()+",1\r\n");
            if (written == -1)
            {
                receiveTextEdit->append(tr("[ERROR] 发送失败: %1").arg(serialPort->errorString()));
            }
            else
            {
                receiveTextEdit->append(tr("[SEND] %1").arg(data));
                qDebug() << "[DEBUG] 发送连接指令: AT+CONN";
            }
        });
    });
}

/*!
 * \brief   记录按钮触发
 * \param   none
 * \return  none
 * \sa
 */
void MainWindow::onRecordButtonClicked()
{
    if (recordButton->isChecked())
    {
        // 开始记录
        QString fileName = QFileDialog::getSaveFileName(this, tr("保存CSV文件"), "", tr("CSV文件 (*.csv)"));
        if (fileName.isEmpty())
        {
            recordButton->setChecked(false);
            return;
        }

        csvFile = new QFile(fileName);
        if (!csvFile->open(QIODevice::WriteOnly | QIODevice::Text))
        {
            QMessageBox::critical(this, tr("错误"), tr("无法创建文件"));
            delete csvFile;
            csvFile = nullptr;
            recordButton->setChecked(false);
            return;
        }

        csvStream = new QTextStream(csvFile);
        *csvStream << "Timestamp,AccX(g),AccY(g),AccZ(g),Interval(ms)\n";
        csvStream->flush();

        isRecording = true;
        recordCounter = 0;
        recordButton->setText("停止记录CSV");
        recordStatusLabel->setText("记录状态: 记录中...");
        recordStatusLabel->setStyleSheet("QLabel { background-color: #32CD32; color: white; padding: 5px; }");
        receiveTextEdit->append(tr("[INFO] 开始记录数据到: %1").arg(fileName));
    }
    else
    {
        // 停止记录
        closeCsvFile();
        recordButton->setText("开始记录CSV");
        recordStatusLabel->setText("记录状态: 已停止");
        recordStatusLabel->setStyleSheet("QLabel { background-color: #666666; color: white; padding: 5px; }");
        receiveTextEdit->append(tr("[INFO] 停止记录，共记录 %1 条数据").arg(recordCounter));
    }
}

/*!
 * \brief   关闭CSV文件
 * \param   none
 * \return  none
 * \sa
 */
void MainWindow::closeCsvFile()
{
    if (csvFile && csvFile->isOpen())
    {
        csvFile->close();
    }
    delete csvStream;
    csvStream = nullptr;
    delete csvFile;
    csvFile = nullptr;
    isRecording = false;
}

/*!
 * \brief   将时间点、三轴加速度、时间跨度记录到CSV文件
 * \param   accX:x轴加速度
 * \param   accY:y轴加速度
 * \param   accZ:z轴加速度
 * \param   intervalMs:时间间隔
 * \return  none
 * \sa
 */
void MainWindow::appendToCsv(float accX, float accY, float accZ, qint64 intervalMs)
{
    if (isRecording && csvStream)
    {
        // 当前系统时间
        QDateTime now = QDateTime::currentDateTime();
        *csvStream << now.toString("yyyy-MM-dd HH:mm:ss.zzz") << ","
                   << QString::number(accX, 'f', 3) << ","
                   << QString::number(accY, 'f', 3) << ","
                   << QString::number(accZ, 'f', 3) << ","
                   << intervalMs << "\n";
        csvStream->flush();
        recordCounter++;

        // 每100条数据更新一次状态
        if (recordCounter % 100 == 0)
        {
            recordStatusLabel->setText(QString("记录状态: 已记录 %1 条").arg(recordCounter));
        }
    }
}

/*!
 * \brief   解析串口读取的数据
 * \param   none
 * \return  none
 * \sa
 */
void MainWindow::onReadyRead()
{
    static double x = 0;
    static QByteArray dataBuffer;
    static float accX, accY, accZ, accR;

    if (!serialPort || !serialPort->isOpen())
    {
        return;
    }
    // 添加数据校验
    if (serialPort->bytesAvailable() <= 0)
    {
        return;
    }
    QByteArray rawData = serialPort->readAll();
    QDateTime currentDateTime = QDateTime::currentDateTime();
    QString timeStamp = currentDateTime.toString("HH:mm:ss.zzz");
    qint64 intervalMs = m_lastTime.msecsTo(currentDateTime);
    m_lastTime = currentDateTime;

    // 添加到接收显示
    receiveTextEdit->append(timeStamp);
    receiveTextEdit->append(tr("[RECV] %1").arg(QString::fromUtf8(rawData)));

    dataBuffer += rawData;
    // 拆分成多行
    QList<QByteArray> lines = dataBuffer.split('\n');
    // 最后一行可能不完整，放回缓冲区等待更多数据
    dataBuffer = lines.takeLast();
    // 按键被选中显示波形
    if (!runStopButton->isChecked())
    {
        return;
    }
    // 确保容器在循环中不被修改，避免隐式分离
    for (const QByteArray &line : std::as_const(lines))
    {
        // 移除首尾空白字符
        QString str(line.trimmed());

        if (str.startsWith("x = "))
        {
            str = str.mid(4);
            bool ok;
            double value = str.toDouble(&ok);
            accX = value/2048;
            if (ok)
            {
                y1Data.append(value);
                if (y1Data.size() >= dataCount)
                {
                    y1Data.removeFirst();
                }
                customPlot->graph(0)->setData(xData, y1Data);
            }
        }
        else if (str.startsWith("y = "))
        {
            str = str.mid(4);
            bool ok;
            double value = str.toDouble(&ok);
            accY = value/2048;
            if (ok)
            {
                y2Data.append(value);
                if (y2Data.size() >= dataCount)
                {
                    y2Data.removeFirst();
                }
                customPlot->graph(1)->setData(xData, y2Data);
            }
        }
        else if (str.startsWith("z = "))
        {
            str = str.mid(4);
            bool ok;
            double value = str.toDouble(&ok);
            accZ = value/2048;
            if (ok)
            {
                accR = std::sqrt(accX*accX + accY*accY + accZ*accZ)*2048;
                y3Data.append(value);
                yData.append(accR);
                if (y3Data.size() >= dataCount)
                {
                    y3Data.removeFirst();
                }
                if (yData.size() >= dataCount)
                {
                    yData.removeFirst();
                }
                customPlot->graph(2)->setData(xData, y3Data);
                customPlot->graph(3)->setData(xData, yData);
                // 更新X轴范围（只在z数据到达时更新，避免频繁重绘）
                x++;
                if (xData.size() >= dataCount)
                {
                    xData.removeFirst();
                }
                xData.append(x);
                customPlot->xAxis->setRange(x-dataCount, x);
                // 动态刷新三轴加速度
                dynamicRefreshValue(accX, accY, accZ, intervalMs);
                // 保存到CSV文件
                appendToCsv(accX, accY, accZ, intervalMs);
                processSensorData(accX, accY, accZ, currentDateTime);
            }
        }
    }
    customPlot->replot();
}

// 跌落检测辅助函数
/*bool MainWindow::isDataStable()
{
    if (accMagBuffer.size() < BUFFER_SIZE)
    {
        return false;
    }

    // 计算缓冲区数据的方差
    float mean = 0.0f;
    for (float val : accMagBuffer)
    {
        mean += val;
    }
    mean /= accMagBuffer.size();

    float variance = 0.0f;
    for (float val : accMagBuffer)
    {
        variance += (val - mean) * (val - mean);
    }
    variance /= accMagBuffer.size();

    // 方差小于阈值认为数据稳定
    return variance < 0.1f;
}*/

void MainWindow::resetDropDetection()
{
    dropState = STATE_IDLE;
    maxImpactStrength = 0.0f;
    accMagBuffer.clear();
    freeFallStartTime = QDateTime();
    impactTime = QDateTime();
    staticStartTime = QDateTime();
    updateDropUI(dropState);
    receiveTextEdit->append(tr("[DROP] 跌落检测器已重置"));
}

// 更新跌落UI显示
void MainWindow::updateDropUI(DropState state)
{
    QString statusText, progressText;
    QString styleSheet;
    int progressValue = 0;

    switch (state)
    {
        case STATE_IDLE:
            statusText = "正常";
            progressText = "正常";
            styleSheet = "QLabel { background-color: #32CD32; color: white; padding: 8px; border-radius: 4px; font-weight: bold; }";
            progressValue = 0;
            break;

        case STATE_FREE_FALL:
            statusText = "⚠️ 自由落体中";
            progressText = "自由落体";
            styleSheet = "QLabel { background-color: #FFA500; color: white; padding: 8px; border-radius: 4px; font-weight: bold; }";
            progressValue = 1;
            break;

        case STATE_AIRBORNE:  // 新增状态
            statusText = "🛩️空中";
            styleSheet = "QLabel { background-color: #FFFF00; color: white; padding: 8px; border-radius: 4px; font-weight: bold; }";
            progressValue = 2;
            break;

        case STATE_IMPACT:
            statusText = "🚨 碰撞发生！";
            progressText = "碰撞冲击";
            styleSheet = "QLabel { background-color: #FF4444; color: white; padding: 8px; border-radius: 4px; font-weight: bold; }";
            progressValue = 3;
            break;

        case STATE_STATIC:
            statusText = "📊 分析中...";
            progressText = "静止分析";
            styleSheet = "QLabel { background-color: #4169E1; color: white; padding: 8px; border-radius: 4px; font-weight: bold; }";
            progressValue = 4;
            break;

        case STATE_DROP_DETECTED:
            statusText = "✅ 跌落确认";
            progressText = "跌落确认";
            styleSheet = "QLabel { background-color: #FF4444; color: white; padding: 8px; border-radius: 4px; font-weight: bold; }";
            progressValue = 5;
            break;
    }

    // 更新状态标签
    dropStatusLabel->setText("跌落状态: " + statusText);
    dropStatusLabel->setStyleSheet(styleSheet);

    // 更新进度条
    dropPhaseProgress->setRange(0,5);
    dropPhaseProgress->setValue(progressValue);
    dropPhaseProgress->setFormat(QString("阶段: %1/5 - %2").arg(progressValue).arg(progressText));

    // 根据状态设置进度条颜色
    QString progressStyle = QString(
                                "QProgressBar {"
                                "    border: 2px solid grey;"
                                "    border-radius: 5px;"
                                "    text-align: center;"
                                "    background-color: #2E2E2E;"
                                "    color: white;"
                                "}"
                                "QProgressBar::chunk {"
                                "    background-color: %1;"
                                "    width: 20px;"
                                "}"
                                ).arg(getColorForState(state));

    dropPhaseProgress->setStyleSheet(progressStyle);
}

// 获取状态对应的颜色
QString MainWindow::getColorForState(DropState state)
{
    switch (state)
    {
        case STATE_IDLE:
            return "#32CD32"; // 绿色

        case STATE_FREE_FALL:
            return "#FFA500"; // 橙色

        case STATE_AIRBORNE:  // 新增状态
            return "#FFFF00"; // 黄色

        case STATE_IMPACT:
            return "#FF4444"; // 红色

        case STATE_STATIC:
            return "#4169E1"; // 蓝色

        case STATE_DROP_DETECTED:
            return "#FF4444"; // 红色

        default:
            return "#32CD32";
    }
}

// 在波形图上添加跌落事件标记
void MainWindow::addDropEventMarker(double xPosition, const QString &text, QColor color)
{
    // 清除之前的标记
    clearDropEventMarkers();

    // 添加垂直线标记
    QCPItemStraightLine *line = new QCPItemStraightLine(customPlot);
    line->setPen(QPen(color, 2, Qt::DashLine));
    line->point1->setCoords(xPosition, customPlot->yAxis->range().lower);
    line->point2->setCoords(xPosition, customPlot->yAxis->range().upper);
    dropEventMarkers.append(line);

    // 添加文本标记
    currentDropMarker = new QCPItemText(customPlot);
    currentDropMarker->setText(text);
    currentDropMarker->setColor(color);
    currentDropMarker->setFont(QFont("Arial", 10, QFont::Bold));
    currentDropMarker->position->setType(QCPItemPosition::ptPlotCoords);
    currentDropMarker->position->setCoords(xPosition, customPlot->yAxis->range().upper * 0.9);
    currentDropMarker->setTextAlignment(Qt::AlignCenter);
    dropEventMarkers.append(line);
    //dropEventMarkers.append(currentDropMarker);

    customPlot->replot();
}

// 清除跌落事件标记
void MainWindow::clearDropEventMarkers()
{
    //const QByteArray &line : std::as_const(lines)
    for (QCPItemStraightLine* line : std::as_const(dropEventMarkers))
    {
        if (line)
        {
            customPlot->removeItem(line);
        }
    }
    dropEventMarkers.clear();
    currentDropMarker = nullptr;
}



void MainWindow::dynamicRefreshValue(float accX, float accY, float accZ, qint64 intervalMs)
{
    // 更新帧间隔显示
    QString strInterval = QString::number(intervalMs);
    QString strAccX, strAccY, strAccZ, strAccR;

    float accR = std::sqrt(accX*accX + accY*accY + accZ*accZ);

    // 对齐方式：标签（"AccX:"）左对齐，数值右对齐（宽度 5，包括符号和小数点）
    int fieldWidth = 5;  // 控制数值部分的宽度（如 " 1.2g", "-0.5g"）
    strAccX = QString("X轴加速度: %1g").arg(accX, fieldWidth, 'f', 1, QChar(' '));
    strAccY = QString("Y轴加速度: %1g").arg(accY, fieldWidth, 'f', 1, QChar(' '));
    strAccZ = QString("Z轴加速度: %1g").arg(accZ, fieldWidth, 'f', 1, QChar(' '));
    strAccR = QString("合加速度: %1g").arg(accR, fieldWidth, 'f', 1, QChar(' '));

    // 帧间隔，用不同颜色字体区分不同时间区间
    dynamicTextRefreshRate[0]->setColor((intervalMs>=25 && intervalMs<=35) ? Qt::darkGreen : Qt::red);
    dynamicTextRefreshRate[0]->setFont(QFont("Arial", 16));
    dynamicTextRefreshRate[0]->setText("帧间隔: "+strInterval+"ms");
    if (intervalMs>=25 && intervalMs<=35)
    {
        dynamicTextRefreshRate[0]->setColor(Qt::green);
    }
    else if (intervalMs<25)
    {
        dynamicTextRefreshRate[0]->setColor(Qt::yellow);
    }
    else if (intervalMs>35)
    {
        dynamicTextRefreshRate[0]->setColor(Qt::red);
    }
    // 三轴加速度值
    dynamicTextAccX->setText(strAccX);
    dynamicTextAccX->setFont(QFont("Arial", 16));
    dynamicTextAccX->setColor(Qt::yellow);
    //
    dynamicTextAccY->setText(strAccY);
    dynamicTextAccY->setFont(QFont("Arial", 16));
    dynamicTextAccY->setColor(Qt::green);
    //
    dynamicTextAccZ->setText(strAccZ);
    dynamicTextAccZ->setFont(QFont("Arial", 16));
    dynamicTextAccZ->setColor(Qt::blue);

    dynamicTextAccR->setText(strAccR);
    dynamicTextAccR->setFont(QFont("Arial", 16));
    dynamicTextAccR->setColor(Qt::red);
}


void MainWindow::processSensorData(float accX, float accY, float accZ, QDateTime currentTime)
{
    // 计算合加速度
    float accMag = std::sqrt(accX*accX + accY*accY + accZ*accZ);
    // 更新数据缓冲区
    updateBuffers(accMag, accX, accY, accZ);

    // 计算斜率（加速度变化率）
    float slope = calculateSlope(accMag, currentTime);

    switch (dropState)
    {
        case STATE_IDLE:
            handleIdleState(accMag, slope, currentTime);
            break;

        case STATE_FREE_FALL:
            handleFreeFallState(accMag, currentTime);
            break;

        case STATE_AIRBORNE:
            handleAirborneState(accMag, currentTime);
            break;

        case STATE_IMPACT:
            handleImpactState(accMag, currentTime);
            break;

        case STATE_STATIC:
            handleStaticState(accMag, currentTime);
            break;

        case STATE_DROP_DETECTED:
            // 等待重置，不处理新数据
            break;
    }

    prevAccMag = accMag;
    prevTime = currentTime;
}

void MainWindow:: updateBuffers(float accMag, float accX, float accY, float accZ)
{
    accMagBuffer.append(accMag);
    accXBuffer.append(accX);
    accYBuffer.append(accY);
    accZBuffer.append(accZ);

    if (accMagBuffer.size() > BUFFER_SIZE)
    {
        accMagBuffer.removeFirst();
        accXBuffer.removeFirst();
        accYBuffer.removeFirst();
        accZBuffer.removeFirst();
    }
}

/*!
 * \brief   计算加速度变化率
 * \param   none
 * \return  none
 * \sa
 */
float MainWindow::calculateSlope(float currentAccMag, QDateTime currentTime)
{
    if (!prevTime.isValid())
    {
        return 0.0f;
    }

    qint64 timeDiff = prevTime.msecsTo(currentTime);
    if (timeDiff == 0)
    {
        return 0.0f;
    }

    // 斜率 = Δ加速度 / Δ时间 (g/ms 转换为 g/s)
    return ((currentAccMag - prevAccMag) / timeDiff) * 1000.0f;
}

/*!
 * \brief   查看是否是空闲态，如果不是切换到自由落体状态
 * \param   accMag:合加速度
 * \param   slop:加速度变化率
 * \param   currentTime:当前时间
 * \return  none
 * \sa
 */
void MainWindow::handleIdleState(float accMag, float slope, QDateTime currentTime)
{
    // 检测进入自由落体条件：低重力且负斜率（加速度快速下降）
    if (accMag < freeFallThreshold && slope < -10.0f)
    {
        freeFallStartTime = currentTime;
        dropState = STATE_FREE_FALL;
        qDebug() << "[DROP1]检测到自由落体,加速度变化率slop:" << slope<<"g/s" << "合加速度accMag:"<< accMag<<"g";
        qDebug() << "[DROP1]开始时间:" << freeFallStartTime.toString("hh:mm:ss.zzz");
    }
    updateDropUI(dropState);
}

/*!
 * \brief   空中一判断，以及状态切换
 * \param   accMag:合加速度
 * \param   currentTime:当前时间
 * \return  none
 * \sa
 */
void MainWindow::handleFreeFallState(float accMag, QDateTime currentTime)
{
    fallDuration = freeFallStartTime.msecsTo(currentTime);

    if (accMag < freeFallThreshold)
    {
        // 持续自由落体，检查是否进入空中状态>200ms
        if (fallDuration >= freeFallMinDuration)
        {
            dropState = STATE_AIRBORNE;
            airborneStartTime = currentTime;
        }
    }
    else if (accMag > impactThreshold) // 4g
    {
        // 检测到撞击
        impactTime = currentTime;
        maxImpactStrength = accMag;
        dropState = STATE_IMPACT;
        updateDropUI(dropState);
        receiveTextEdit->append(tr("[DROP2] 检测到冲击! 强度: %1g").arg(accMag, 0, 'f', 1));
        qDebug() << "[DROP2]空中时间:" << fallDuration<<"ms";
        qDebug() << "[DROP2] 检测到冲击! 强度:" << accMag << "g";
    }
    else if (isStableState(accMag) && fallDuration < freeFallMinDuration)
    {
        // 短时失重后恢复稳定，认为是误判
        dropState = STATE_IDLE;
        resetDropDetection();
        updateDropUI(dropState);
        receiveTextEdit->append(tr("[DROP2] 自由落体状态中断"));
        qDebug() << "[DROP2] 自由落体状态中断";
    }

    // 超时保护：自由落体不应持续太久
    if (fallDuration > 2000)
    { // 2秒超时
        dropState = STATE_IDLE;
        resetDropDetection();
        qDebug() << "[DROP2] 自由落体超时，重置状态";
    }
}

/*!
 * \brief   空中二判断，以及状态切换
 * \param   accMag:合加速度
 * \param   currentTime:当前时间
 * \return  none
 * \sa
 */
void MainWindow::handleAirborneState(float accMag, QDateTime currentTime)
{
    airborneDuration = airborneStartTime.msecsTo(currentTime);

    // 空中状态结束，检测到撞击
    if (accMag > impactThreshold)
    {
        impactTime = currentTime;
        maxImpactStrength = std::max(maxImpactStrength, accMag);
        dropState = STATE_IMPACT;
        qDebug() << "[DROP3] 空中状态结束，检测到冲击，强度:" << accMag << "g";
    }
    /*
    else if (isStableState(accMag))
    {
        // 经历250毫秒后平稳落地（非撞击）
        dropState = STATE_STATIC;
        staticStartTime = currentTime;
        qDebug() << "[DROP] 平稳落地，进入静止分析";
    }*/

    // 空中状态超时保护
    if (airborneDuration+fallDuration > airborneTimeout)
    {
        dropState = STATE_IDLE;
        resetDropDetection();
        qDebug() << "[DROP3] 空中状态超时，重置";
    }
}

/*!
 * \brief   冲击状态处理以及状态切换
 * \param   accMag:合加速度
 * \param   currentTime:当前时间
 * \return  none
 * \sa
 */
void MainWindow::handleImpactState(float accMag, QDateTime currentTime)
{
    // 记录最大冲击强度
    if (accMag > maxImpactStrength)
    {
        maxImpactStrength = accMag;
    }

    // 冲击后检查是否进入静止状态
    if (isDataStable() && isStableState(accMag))
    {
        if (!staticStartTime.isValid())
        {
            staticStartTime = currentTime;
        }
        else
        {
            qint64 staticDuration = staticStartTime.msecsTo(currentTime);
            if (staticDuration >= staticMinDuration)
            {
                // 完成完整的跌落事件检测
                completeDropDetection(currentTime);
                qDebug() << "[DROP4] 检测到跌落";
            }
        }
    }
    else
    {
        // 数据不稳定，重置静止计时
        staticStartTime = QDateTime();
    }
}

void MainWindow::handleStaticState(float accMag, QDateTime currentTime)
{
    if (isDataStable() && isStableState(accMag))
    {
        qint64 staticDuration = staticStartTime.msecsTo(currentTime);
        if (staticDuration >= staticMinDuration)
        {
            completeDropDetection(currentTime);
        }
    }
    else
    {
        // 恢复不稳定状态，可能是二次碰撞
        dropState = STATE_IMPACT;
        staticStartTime = QDateTime();
    }
}

void MainWindow::completeDropDetection(QDateTime currentTime)
{
    dropState = STATE_DROP_DETECTED;
    updateDropUI(dropState);

    DropEvent event;
    event.time = impactTime.isValid() ? impactTime : currentTime;
    event.impactStrength = maxImpactStrength;
    event.accX = accXBuffer.last();
    event.accY = accYBuffer.last();
    event.accZ = accZBuffer.last();
    event.duration = freeFallStartTime.msecsTo(currentTime);
    //event.airborneTime = airborneStartTime.isValid() ?freeFallStartTime.msecsTo(airborneStartTime) : 0;
    event.airborneTime = fallDuration + airborneDuration;


    // 记录事件
    logDropEvent(event);
    // 在波形图上标记
    addDropEventMarker(15, QString("跌落\n%1g").arg(maxImpactStrength, 0, 'f', 1), Qt::red);

    // 显示警告信息
    /*QString message = QString("⚠️ 检测到跌落事件！\n"
                              "最大冲击强度: %1 g\n"
                              "时间: %2")
                          .arg(maxImpactStrength, 0, 'f', 1)
                          .arg(impactTime.toString("hh:mm:ss.zzz"));*/



    QString message = QString("跌落事件 - 时间: %1, 冲击: %2g, 持续时间: %3ms, 空中时间: %4ms")
                      .arg(event.time.toString("hh:mm:ss.zzz"))
                      .arg(event.impactStrength, 0, 'f', 1)
                      .arg(event.duration)
                      .arg(event.airborneTime);

    receiveTextEdit->append(tr("[DROP] %1").arg(message));

    // 弹出警告对话框
    QMessageBox::warning(this, "跌落检测", message);

    // 短暂延迟后重置状态机
    QTimer::singleShot(2000, this, &MainWindow::resetDropDetection);
    qDebug() << "[DROP] 跌落事件确认! 冲击强度:" << maxImpactStrength << "g, 总时长:" << event.duration << "ms";
    // 2秒后自动重置
    //QTimer::singleShot(2000, this, &DropDetector::resetDetection);
}

bool MainWindow::isStableState(float accMag)
{
    return accMag > 0.8f && accMag < 1.2f;
}

/*!
 * \brief   方差检测数据稳定性
 * \param   none
 * \return  none
 * \sa
 */
bool MainWindow::isDataStable()
{
    if (accMagBuffer.size() < BUFFER_SIZE)
    {
        return false;
    }

    float mean = 0.0f;
    for (float val : std::as_const(accMagBuffer))
    {
        mean += val;
    }
    mean /= accMagBuffer.size();

    float variance = 0.0f;
    for (float val : std::as_const(accMagBuffer))
    {
        variance += (val - mean) * (val - mean);
    }
    variance /= accMagBuffer.size();
    qDebug() << "[DROP] 均方差"<<variance<<"g";


    return variance < 0.05f; // 更严格的稳定性判断
}

void MainWindow::logDropEvent(const DropEvent& event)
{
    QString log = QString("跌落事件 - 时间: %1, 冲击: %2g, 持续时间: %3ms, 空中时间: %4ms")
                      .arg(event.time.toString("hh:mm:ss.zzz"))
                      .arg(event.impactStrength, 0, 'f', 1)
                      .arg(event.duration)
                      .arg(event.airborneTime);
    qDebug() << log;
}


void MainWindow::resetDetection()
{
    dropState = STATE_IDLE;
    maxImpactStrength = 0.0f;
    accMagBuffer.clear();
    accXBuffer.clear();
    accYBuffer.clear();
    accZBuffer.clear();
    freeFallStartTime = QDateTime();
    impactTime = QDateTime();
    staticStartTime = QDateTime();
    airborneStartTime = QDateTime();
    prevTime = QDateTime();
    qDebug() << "[DROP] 跌落检测器已重置";
}

float MainWindow::getMaxImpactStrength()
{
    return maxImpactStrength;
}
