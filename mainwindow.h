#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QComboBox>
#include <QPushButton>
#include <QTextEdit>
#include <QLineEdit>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
#include <QLabel>
#include <QDateTime>
#include <QCustomPlot.h>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onOpenPort();
    void onClosePort();                // 关闭端口
    void onSendData();                 // 发送数据
    void onReadyRead();                // 解析串口读取数据
    void onConnectBle();               // 连接蓝牙
    void onRunStopWave();              // 运行停止波形
    void onRecordButtonClicked();      // 记录文件按钮

private:
    void setupUI();                    // 设置UI
    void refreshSerialPorts();         // 刷新端口
    void closeCsvFile();               // 关闭csv文件
    void appendToCsv(float accX, float accY, float accZ, qint64 intervalMs);
    void dynamicRefreshValue(float accX, float accY, float accZ, qint64 intervalMs);

    QSerialPort *serialPort;
    // UI 组件
    QComboBox *portComboBox;           // 端口号下拉选择列表
    QComboBox *baudRateComboBox;       // 波特率下拉选择列表
    QPushButton *openButton;           // 打开串口按钮
    QPushButton *closeButton;          // 关闭串口按钮
    QPushButton *refreshButton;        // 刷新串口按钮
    QPushButton *sendButton;           // 发送消息按钮
    QPushButton *connectBleButton;     // 连接蓝牙按钮
    QPushButton *recordButton;         // 记录到文件按钮
    QPushButton *runStopButton;        // 运行停止按钮
    QLabel *recordStatusLabel;         // 记录状态标签
    QTextEdit *receiveTextEdit;        // 接收数据编辑框
    QLineEdit *sendLineEdit;           // 发送
    QLineEdit *bleMacEdit;             // 蓝牙MAC地址
    QCustomPlot *customPlot;
    QDateTime m_lastTime;              // 上次时间点

    QCPItemText *dynamicTextRefreshRate[3];// 刷新间隔
    QCPItemText *dynamicTextAccX;      // X轴加速度动态显示
    QCPItemText *dynamicTextAccY;      // Y轴加速度动态显示
    QCPItemText *dynamicTextAccZ;      // Z轴加速度动态显示
    QCPItemText *dynamicTextAccR;      // 合加速度动态显示

    // 跌落事件UI显示相关
    QLabel *dropStatusLabel;           // 跌落状态标签
    QProgressBar *dropPhaseProgress;   // 跌落阶段进度条
    QTextEdit *dropEventLog;           // 跌落事件日志
    QVector<QCPItemStraightLine*> dropEventMarkers; // 跌落事件标记线
    QCPItemText *currentDropMarker;    // 当前跌落标记

    const int dataCount = 100;
    int isRecording;
    int recordCounter;

    QVector<double> xData;
    QVector<double> y1Data;
    QVector<double> y2Data;
    QVector<double> y3Data;
    QVector<double> yData;

    QFile *csvFile = NULL;
    QTextStream *csvStream = NULL;

    enum DropState
    {
        STATE_IDLE,
        STATE_FREE_FALL,
        STATE_AIRBORNE,
        STATE_IMPACT,
        STATE_STATIC,
        STATE_DROP_DETECTED
    };
    DropState dropState = STATE_IDLE;

    // 跌落检测参数
    float freeFallThreshold = 0.4f;            // 失重检测阈值 (g)
    float impactThreshold = 2.8f;              // 冲击检测阈值 (g)
    static const int freeFallMinDuration = 200;// 最小失重持续时间 (ms)
    static const int staticMinDuration = 400;  // 最小静止持续时间 (ms)
    static const int airborneTimeout = 5000;   // 空中超市时间(ms)
    static const int bufferSize = 10;          // 数据缓冲区大小

    // 时间记录
    QDateTime freeFallStartTime;               // 自由落体时间
    QDateTime impactTime;                      // 撞击时间点
    QDateTime staticStartTime;                 // 静态时间点
    QDateTime airborneStartTime;
    qint64 fallDuration = 0;
    qint64 airborneDuration = 0;

    // 数据缓冲区（用于稳定性检测）
    QVector<float> accMagBuffer;
    QVector<float> accXBuffer;
    QVector<float> accYBuffer;
    QVector<float> accZBuffer;
    static const int BUFFER_SIZE = 10;
    // 冲击强度记录
    float maxImpactStrength = 0.0f;

    float prevAccMag = 1.0f;
    QDateTime prevTime;

    // 跌落事件记录
    struct DropEvent {
        QDateTime time;
        float impactStrength;
        float accX, accY, accZ;
        qint64 duration; // 从失重到静止的总时长
        qint64 airborneTime;
        float maxSlope;
    };
    QVector<DropEvent> dropEvents;

    void updateDropUI(DropState state);
    void addDropEventMarker(double xPosition, const QString &text, QColor color);
    void clearDropEventMarkers();
    void logDropEvent(const DropEvent &event);
    QString getColorForState(DropState state);
    bool isDataStable();
    void resetDropDetection();
    void processSensorData(float accX, float accY, float accZ, QDateTime currentTime);
    void updateBuffers(float accMag, float accX, float accY, float accZ);
    float calculateSlope(float currentAccMag, QDateTime currentTime);
    void handleIdleState(float accMag, float slope, QDateTime currentTime);
    void handleFreeFallState(float accMag, QDateTime currentTime);
    void handleAirborneState(float accMag, QDateTime currentTime);
    void handleImpactState(float accMag, QDateTime currentTime);
    void handleStaticState(float accMag, QDateTime currentTime);
    void completeDropDetection(QDateTime currentTime);
    bool isStableState(float accMag);
    void resetDetection();
    DropState getCurrentState();
    float getMaxImpactStrength();
};

#endif
