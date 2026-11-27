#ifndef HOMEGUI_H
#define HOMEGUI_H

#include <QWidget>
#include "qcustomplot.h"
#include "QtBluetooth/blecontroller.h"
#include"mylogger.h"
#include "QtBluetooth/shared_data.h"
#include<QTimer>
#include "config.h"
#include <QQueue>


#include <QThread>
#include <QtConcurrent/QtConcurrent>

#include "WaitingDialog.h"

#include "signalfilter.h"

#include <SimpleBLE/SimpleBLE.h>

#include "fileprocessor.h"

#include "beepgenerator.h"

#include "APDetector.h"

namespace Ui {
class HomeGui;
}

class HomeGui : public QWidget
{
    Q_OBJECT

public:
    explicit HomeGui(QWidget *parent = nullptr);
    ~HomeGui();


protected:
    bool eventFilter(QObject *obj, QEvent *event) override;


private slots:
    void on_pbtn_start_clicked();

    void on_pbtn_stop_clicked();

    void stop_clicked();

    void on_pbtn_impedance_clicked();

    void on_cbox_channel_activated(int index);

    void on_pbtn_readthreshold_clicked();

    void on_pbtn_ConfThreshold_clicked();

    void on_pBtn_CalculateThreshold_clicked();


    void on_pBtn_stopImpedance_clicked();

    void on_pbtn_shutdown_clicked();

    void on_pbtn_FPGA_clicked();

    void on_comboBox_mode_activated(int index);

    void on_pbtn_timeadd_clicked();

    void on_pbtn_timeReduce_clicked();

    void on_ledit_imtime_textChanged(const QString &arg1);

    void on_pbtn_viener_clicked();

    void on_radioButton_clicked(bool checked);

    void on_rbtn_savefile_clicked(bool checked);

    void on_tBtn_FilterConfig_clicked();

    void on_cbox_singleChannel_checkStateChanged(const Qt::CheckState &arg1);


    void on_pBtn_SavethresholdData_clicked();
    void on_pbtn_soft_clicked();

    void on_tbtn_IncreaseTime_clicked();

    void on_tbtn_DecreaseTime_clicked();

    void on_tabWidget_currentChanged(int index);

    void on_pBtn_Decodingstart_clicked();


    void on_pbtn_Decodingstop_clicked();

    void on_pbtn_channelreduce_clicked();

    void on_pbtn_channeladd_clicked();



    void on_pbtn_loadDataFile_clicked();

    void on_pBtn_cancel_clicked();

    void on_checkBox_LPF_checkStateChanged(const Qt::CheckState &arg1);

    void on_checkBox_HPF_checkStateChanged(const Qt::CheckState &arg1);

    void on_checkBox_NF_checkStateChanged(const Qt::CheckState &arg1);

    void on_comboBox_LPF_soft_currentTextChanged(const QString &arg1);

    void on_comboBox_HPF_soft_currentTextChanged(const QString &arg1);

    void on_horizontalSlider_valueChanged(int value);

    void on_pushButton_clicked();

    void on_lineEdit_threshold_factor_textChanged(const QString &arg1);



    void on_pBtn_saveWienerParam_clicked();

    void on_pBtn_LoadThreshold_clicked();

    void on_cb_dacpower_activated(int index);

    void on_checkBox_impBandpass_toggled(bool checked);

    void on_ledit_impLowCut_textChanged(const QString &arg1);

    void on_ledit_impHighCut_textChanged(const QString &arg1);

private:
    bool isSavingData = false; // 新增：标记是否正在保存数据
    QFile dataFile;            // 新增：用于保存数据的文件对象

    QFile dataImpedanceFile;            // 新增：用于保存数据的文件对象

    bool isSpikeDetection = true; // 新增：标记是否正在保存数据

private:
    Ui::HomeGui *ui;


    // 十字线成员变量
    QCPItemStraightLine *crosshairH; // 水平十字线
    QCPItemStraightLine *crosshairV; // 垂直十字线
    QCPItemText *coordText;          // 坐标显示文本

    QCPItemStraightLine *spikecrosshairH; // 水平十字线
    QCPItemStraightLine *spikecrosshairV; // 垂直十字线
    QCPItemText *spikecoordText;          // 坐标显示文本

    QCPItemStraightLine *ISIcrosshairH; // 水平十字线
    QCPItemStraightLine *ISIcrosshairV; // 垂直十字线
    QCPItemText *ISIcoordText;          // 坐标显示文本

    QCPItemStraightLine *RastercrosshairH; // 水平十字线
    QCPItemStraightLine *RastercrosshairV; // 垂直十字线
    QCPItemText *RastercoordText;          // 坐标显示文本

    QCPItemStraightLine *impedancecrosshairH; // 水平十字线
    QCPItemStraightLine *impedancecrosshairV; // 垂直十字线
    QCPItemText *impedancecoordText;          // 坐标显示文本

    // 十字线成员变量
    QCPItemStraightLine *crosshairHfile; // 水平十字线
    QCPItemStraightLine *crosshairVfile; // 垂直十字线
    QCPItemText *coordTextfile;          // 坐标显示文本

    // 初始化函数
    void setupCustomPlot();          // 初始化图表
    void setupCustomPlot_spike();    // 初始化spike图表
    void setupCustomPlot_ISI();    // 初始化Inter-Spike-interval图表
    void setupCustomPlot_Raster();    // 初始化Raster图表
    void setupCustomPlot_impedance();    // 初始化impedance图表
    void setupCustomPlot_Decoding();          // 初始化图表
    void setupInteractions();        // 初始化交互功能


    void setupCustomPlot_loaddata();          // 初始化_loaddata图表
    void setupCustomPlot_spike_loaddata();    // 初始化spike_loaddata图表
    void setupCustomPlot_ISI_loaddata();    // 初始化Inter-Spike-interval_loaddata图表
    void setupCustomPlot_Raster_loaddata();    // 初始化Raster_loaddata图表

    void addMark(double time, QColor color);//添加mark线
    void addMarkB(double time, QColor color);//添加mark线


    void setFilter(QString ch,QString reg);

    // 右键菜单函数
    void showContextMenu(const QPoint &pos);

    void showContextMenu_spike(const QPoint &pos);

    void showContextMenu_impedance(const QPoint &pos);

    void extractThresholdData(const QVector<double>& data, double samplingRate, double threshold);

    QMap<int, int> extractISIData(const QQueue<double>& queue_ISI, double samplingRate);

    void cleanupThread();

    void closeAutospikeDetection();

    void setChannelIndex(int index);
signals:
    void thresholdChanged(double newThreshold);

    void writeMemory(const QByteArray &value);

//     void setThresholdValue(double value);

public slots:

    void delayedReplot();

    void syncXAxisRanges(QCPRange newRange);


    void addSpikeLines(QVector<double>& xData,QVector<double>& yData,QVector<uint8_t> spikevalues,double yLow,double yHigh);

    void updatePlot();  // 定时器触发的槽函数

    void updatespikePlot();  // 定时器触发的槽函数
    void updateISIPlot();  // 定时器触发的槽函数

    void updateRaster();
    void updateRasterPlot();  // 定时器触发的槽函数


    void updatePlot_file();  // 定时器触发的槽函数

    void updatespikePlot_file();  // 定时器触发的槽函数

    void updateISIPlot_file();  // 定时器触发的槽函数

    void updateRaster_file();
    void updateRasterPlot_file();  // 定时器触发的槽函数

    void updateDecodingPlot();  // 定时器触发的槽函数

    void updatespike();  // 定时器触发的槽函数


    void updateimpedance();  // 定时器触发的槽函数

    void upStatus();  // 更新系统状态


    void sendNextChunk();

    void sendOTANextChunk();
    void finishUpload(bool success);

    void finishotaUpload(bool success);

    void sendVienerFilter(QString data);

    void upThreshold( QByteArray byteArray);  // 更新阈值

    void SaveWienerParam( QByteArray byteArray);  //

    void onwriteMemory(const QByteArray &value);


    void onRastermouseWheel(QWheelEvent *event);

    void onRasterfilemouseWheel(QWheelEvent *event);

    void onMousePress(QMouseEvent *event);
    void onMouseMove(QMouseEvent *event);
    void onMouseRelease(QMouseEvent *event);
    void onmouseWheel(QWheelEvent *event);
    void onselectionChanged();


    void onMousePressfile(QMouseEvent *event);
    void onMouseMovefile(QMouseEvent *event);

    void onthresholdChanged(double newThreshold);

    void readCharacteristic( SimpleBLE::Service m_service,SimpleBLE::Characteristic m_Ch);
    void writeCharacteristic(SimpleBLE::Service m_service, SimpleBLE::Characteristic m_Ch,SimpleBLE::ByteArray data);

    void openNotify( SimpleBLE::Service m_service,SimpleBLE::Characteristic m_Ch);

    void onScanTimeout();

    void onConnectError();

    quint8 channelToBitmask(int ch);

    quint8 channelToBitmask2(int ch);

    void onsetSingleChannelFlag(int channel,bool flag);

    void refreshServices();

    bool sendDataToFPGA(QByteArray byte);
    bool sendsoftToMCU(QByteArray byte);
    bool sendUpdataFPGA();
    bool sendStopFPGA();

    bool ResetFPGA();

    bool readFPGAData();

    bool RHDFPGAPowerDown();

    bool startFPGA();  // 定时器触发的槽函数


    QVector<double> generateSequentialData(int maxValue = 24,double sample=15000);


//     void onLabelDoubleClick(QMouseEvent *event);

    void on_pbtn_statusUpdata_clicked();

    void on_pbtn_scanStart_clicked();

    void on_pbtn_sacnStop_clicked();

    void on_pbtn_connect_clicked();

    void on_pbtn_disconnect_clicked();
    void onMaxGraphCountChanged(int value);


    void handleProcessingFinished();

protected:
    void closeEvent(QCloseEvent *event) override;

     void keyPressEvent(QKeyEvent *event) override;

private:

    QTimer *plotUpdateTimer;  // 定时器对象

    QTimer *plotspikeUpdateTimer;  // 定时器对象

    QTimer *plotISIUpdateTimer;  // 定时器对象

    QTimer *plotRasterUpdateTimer;  // 定时器对象

    QTimer *plotimpedanceTimer;  // 定时器对象

    QTimer *plotDecodingUpdateTimer;  // 定时器对象


    QTimer *plotUpdateTimer_file;  // 定时器对象

    QTimer *spikeUpdateTimer;  // 定时器对象

    QCustomPlot *customPlot;  // 绘图控件

    QCustomPlot *customPlot_spike;  // customPlot_spike绘图控件

    QCustomPlot *customPlot_ISI;
    QCustomPlot *customPlot_Raster;

    QCustomPlot *customPlot_loaddata;  // 绘图控件

    QCustomPlot *customPlot_spike_loaddata;  // customPlot_spike绘图控件

    QCustomPlot *customPlot_ISI_loaddata;
    QCustomPlot *customPlot_Raster_loaddata;

    QCustomPlot *customPlot_impedance;

    QCustomPlot *customPlot_Decoding;



    QCPItemStraightLine *m_thresholdLine;
    QCPItemText *m_thresholdLabel;

    QCPItemStraightLine *m_thresholdLinefile;
    QCPItemText *m_thresholdLabelfile;

    QCPItemLine *Rawline =nullptr;
    QCPItemText *Rawlabel =nullptr;
    QCPItemLine *line_raster=nullptr;


    QCPItemLine *RawlineB=nullptr;
    QCPItemText *RawlabelB=nullptr;
    QCPItemLine *line_rasterB=nullptr;

    bool m_draggingThreshold =  false;

    bool m_draggingThresholdfile =  false;

    bool m_draggingMarkA = false;
    bool m_draggingMarkB =  false;

    double m_dragStartY;

    double m_MarkA = 0;
    double m_MarkB = 0;

    double threshold;//阈值
    double thresholdfile;//阈值

    double samplingRate = 15000;//采样率

    SignalFilter filter;
    bool lowPassFilterFlag = false;

    double lowPassFilter = 5000;

    bool highPassFilterFlag = false;

    double highPassFilter = 500;

    bool notchFilterFlag = false;
    double notchFilterCenterFreq = 50;
    double notchFilterBW = 5;

    QQueue<QVector<double>> queue_spike;//spike数据队列

    QQueue<double> queue_ISI;//ISI数据队列

    shared_data Memerydata;
    Config *ConfigWidget;


    QCPBars *fossil;

    QCPBars *fossil_file;



    QTimer* scanTimer;
    QTimer* connectTimer;
    SimpleBLE::Adapter adapter;
    std::vector<SimpleBLE::Peripheral> peripherals;
    std::optional<SimpleBLE::Peripheral> connectedPeripheral;
    std::vector<SimpleBLE::Service> services;
    SimpleBLE::Service service;
    std::vector<SimpleBLE::Characteristic> characteristics;
    SimpleBLE::Characteristic characteristic;


    int channelMax = 128;

    int impedancepacket = 25;
    int currentChannel = 0;

    int filecurrentChannel = 0;

    int CurrentMode = 1;

    bool statusflag = true;

    bool Wienerflag = true;

    bool nextflag = false;
    bool thflag = false;

    QTimer *nextTimer;


    QByteArray byteArrayBuffer;

    int index = 0;
    QVector<QVector<double>> m_buffer;
    double impedancevalue = 0;

    QVector<double> values;

    QVector<wiener> wienervalues;

    QVector<QVector<uint8_t>> m_spikebuffer;

    QProgressBar *progressBar; // 添加这行声明
    QProgressBar *progressBar_ota; // 添加这行声明

     QFile *m_fpgaFile;       // 用于发送的文件指针
     QFile *m_otaFile;       // 用于发送的文件指针

    qint64 m_totalSent;      // 已发送字节数
    qint64 m_fileSize;       // 文件总大小

    qint64 m_otatotalSent;      // 已发送字节数
    qint64 m_otafileSize;       // 文件总大小
    QTimer *m_sendFpgaFileTimer;     // 发送定时器

    QTimer *m_sendotaFileTimer;     // 发送定时器

    QFuture<void> connectionFuture;

    QFuture<void> impedanceFuture;

    QFuture<void> CalculateThresholdFuture;

    QFuture<void> spike_ISI_Future;

    QHash<int, QVector<double>> xAxisCache;  // X轴数据缓存

    QSpinBox *maxGraphSpinBox;    // 显示/配置最大波形数

    QSpinBox *maxGraphSpinBoxfile;    // 显示/配置最大波形数

    const double m_step = 1000.0 / samplingRate;

    int maxGraphCount = 100;

    int maxGraphCountfile = 100;

    // 类成员变量声明（头文件中）
    QVector<QVector<uint8_t>> m_spikeAllChannel; // 通道尖峰数据
    QMutex m_spikeMutex;

    int currentTableIndex = 0;


    FileProcessor *m_fileProcessor;
    QThread *m_workerThread;
    QSharedPointer<QCPGraphDataContainer> m_dataContainer;


    QThread *DataThread;

    QThread *m_beeperThread;
    BeepGenerator *beeper;

    APDetector  *spikeDetector;

    double threshold_factor = 6.4;

    QString SavethresholdfileName = "";//阈值保存的文件名
    QString SaveimpedancefileName = "";//阻抗保存文件

    QStringList result = QStringList().fill("0", 128);//阈值

    int dacpower = 3;//阻抗激励
    int impedanceMaxTime = 200;

    // 阻抗带通滤波参数
    bool impedanceBandpassFlag = true;   // 带通滤波开关，默认开启
    double impedanceLowCut = 850.0;      // 带通低截止频率 (Hz)
    double impedanceHighCut = 1050.0;    // 带通高截止频率 (Hz)

};

#endif // HOMEGUI_H
