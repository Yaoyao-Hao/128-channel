#include "homegui.h"
#include "ui_homegui.h"

// QByteArray header1 = QByteArray::fromHex("91c6");

HomeGui::HomeGui(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::HomeGui)
{
    ui->setupUi(this);

//    this->setLayout(ui->gridLayout);
//    ui->widget->setLayout(ui->gridLayout);
      // ui->widget_home->setLayout(ui->gridLayout);

    // 设置焦点策略（重要！）
    setFocusPolicy(Qt::StrongFocus);

    for(int i = 0;i<channelMax;i++)
    {
        QString channel = QString("ch:%1").arg(i);
        ui->cbox_channel->addItem(channel);
    }

    progressBar = ui->progressBar; // 初始化进度条
    // 可以设置进度条的位置和大小
    progressBar->setVisible(false);

    progressBar_ota = ui->progressBar_ota;
    // 可以设置进度条的位置和大小
    progressBar_ota->setVisible(false);


    m_beeperThread = new QThread();
    beeper  =  new BeepGenerator(this);

    DataThread = new QThread();

    // Memerydata.moveToThread(DataThread);

    // // 将beeper移动到工作线程
    // beeper->moveToThread(m_beeperThread);

    // // 启动线程
    // m_beeperThread->start();


      // 初始化蓝牙适配器
      auto adapters = SimpleBLE::Adapter::get_adapters();
      if (adapters.size() > 0) {
          adapter = adapters[0];
         qDebug("蓝牙适配器初始化成功:");
         qDebug()<<QString::fromStdString(adapter.identifier());
      } else {
          qDebug("错误: 未找到蓝牙适配器");
          QMessageBox::critical(this, "错误", "未找到蓝牙适配器");
      }

      // 初始化扫描定时器
      scanTimer = new QTimer(this);
      connect(scanTimer, &QTimer::timeout, this, &HomeGui::onScanTimeout);

      connectTimer = new QTimer(this);
      connect(connectTimer, &QTimer::timeout, this, &HomeGui::onConnectError);




    //初始化图表
    setupCustomPlot();
    //
    setupCustomPlot_spike();
    setupCustomPlot_ISI();
    setupCustomPlot_Raster();
    setupCustomPlot_impedance();

    setupCustomPlot_Decoding();
    //初始化交互功能
    setupInteractions();

    setupCustomPlot_loaddata();
    setupCustomPlot_spike_loaddata();
    setupCustomPlot_ISI_loaddata();
    setupCustomPlot_Raster_loaddata();


    connect(customPlot_loaddata->xAxis, SIGNAL(rangeChanged(QCPRange)), this, SLOT(syncXAxisRanges(QCPRange)));
    connect(customPlot_Raster_loaddata->xAxis, SIGNAL(rangeChanged(QCPRange)), this, SLOT(syncXAxisRanges(QCPRange)));

    // 定时刷新数据
   plotUpdateTimer = new QTimer(this);
   connect(plotUpdateTimer, &QTimer::timeout, this, &HomeGui::updatePlot);


   plotUpdateTimer_file = new QTimer(this);
   connect(plotUpdateTimer_file, &QTimer::timeout, this, &HomeGui::updatePlot_file);
    // 连接信号和槽

   plotspikeUpdateTimer = new QTimer(this);
   connect(plotspikeUpdateTimer, &QTimer::timeout, this, &HomeGui::updatespikePlot);

   plotISIUpdateTimer = new QTimer(this);
   connect(plotISIUpdateTimer, &QTimer::timeout, this, &HomeGui::updateISIPlot);

   plotRasterUpdateTimer = new QTimer(this);
   connect(plotRasterUpdateTimer, &QTimer::timeout, this, &HomeGui::updateRasterPlot);

   plotDecodingUpdateTimer = new QTimer(this);
   connect(plotDecodingUpdateTimer, &QTimer::timeout, this, &HomeGui::updateDecodingPlot);



   spikeUpdateTimer = new QTimer(this);
   connect(spikeUpdateTimer, &QTimer::timeout, this, &HomeGui::updatespike);

   // 定时刷新数据
   plotimpedanceTimer = new QTimer(this);
   connect(plotimpedanceTimer, &QTimer::timeout, this, &HomeGui::updateimpedance);

    connect(this, &HomeGui::thresholdChanged, this, &HomeGui::onthresholdChanged);

    connect(this, &HomeGui::writeMemory, this, &HomeGui::onwriteMemory);


    // 创建定时器
    m_sendFpgaFileTimer = new QTimer(this);
    m_sendFpgaFileTimer->setSingleShot(true); // 单次触发
    connect(m_sendFpgaFileTimer, &QTimer::timeout, this, &HomeGui::sendNextChunk);

    // 创建定时器
    m_sendotaFileTimer = new QTimer(this);
    m_sendotaFileTimer->setSingleShot(true); // 单次触发
    connect(m_sendotaFileTimer, &QTimer::timeout, this, &HomeGui::sendOTANextChunk);


    ConfigWidget = new Config();


    // 创建滤波器实例

    spikeDetector = new APDetector();

}

HomeGui::~HomeGui()
{
    delete ui;
}
bool HomeGui::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == ui->widget && event->type() == QEvent::Wheel)
    {
        QWheelEvent *wheelEvent = static_cast<QWheelEvent*>(event);
        if (QApplication::keyboardModifiers() & Qt::ControlModifier)
        {
            double factor = wheelEvent->angleDelta().y() > 0 ? 0.85 : 1.15; // 缩放因子

            ui->widget->xAxis->scaleRange(factor, ui->widget->xAxis->range().center());
            ui->widget->yAxis->scaleRange(factor, ui->widget->yAxis->range().center());
            ui->widget->replot();
            return true;
        }
    }
    return HomeGui::eventFilter(obj, event);
}

void HomeGui::setupCustomPlot()
{
    customPlot = ui->widget;


// #ifdef QCUSTOMPLOT_USE_OPENGL
//     customPlot->setOpenGl(true);

//     // 设置适当的重绘策略
//     customPlot->setBufferDevicePixelRatio(1);
//     customPlot->setPlottingHint(QCP::phImmediateRefresh, false);
// #endif
//     if (!QOpenGLContext::currentContext()) {
//         qDebug() << "OpenGL not supported on this system";
//         customPlot->setOpenGl(false); // 回退到软件渲染
//     }

    qDebug() << "OpenGL acceleration enabled:" << customPlot->openGl();

    qDebug()<<"init customplot";

    // ============ 1. 图表基本设置 ============
    // 设置背景色
    customPlot->setBackground(QBrush(QColor(245, 245, 245)));

    // 添加标题
    customPlot->plotLayout()->insertRow(0);
    QCPTextElement *title = new QCPTextElement(customPlot, "Raw signal", QFont("Arial", 12, QFont::Bold));
    customPlot->plotLayout()->addElement(0, 0, title);

    // ============ 2. 创建多条曲线 ============
    customPlot->addGraph(); // 通道1
    customPlot->addGraph(); // 通道2
    customPlot->addGraph(); // 通道3

    // ============ 3. 设置曲线样式 ============
    // 通道1：红色实线，带圆形数据点
    customPlot->graph(0)->setPen(QPen(Qt::red, 1));
    customPlot->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, 5));
    // customPlot->setBackground(Qt::black);ssNone
    // customPlot->axisRect()->setBackground(Qt::black);
    customPlot->graph(0)->setName("Raw signal");

    // 通道2：绿色虚线，带方形数据点
    QPen greenPen(QColor(50, 180, 50), 1);
//    greenPen.setStyle(Qt::DashLine);

    customPlot->graph(1)->setPen(greenPen);
    customPlot->graph(1)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, 5));
    customPlot->graph(1)->setName("Threshold");

    // 通道3：蓝色点线，带菱形数据点
    QPen bluePen(QColor(50, 50, 255), 1);
    // bluePen.setStyle(Qt::DotLine);
    customPlot->graph(2)->setPen(bluePen);
    customPlot->graph(2)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, 1));
    customPlot->graph(2)->setName("spike");
    customPlot->graph(2)->setLineStyle(QCPGraph::lsLine);


    // ============ 5. 坐标轴设置 ============
    // X轴
    customPlot->xAxis->setLabel("Time (ms)");
    customPlot->xAxis->setRange(0, 2000); // 2000ms数据
    customPlot->xAxis->grid()->setSubGridVisible(true);

    // Y轴
    customPlot->yAxis->setLabel("Amplitude(uV)");
    customPlot->yAxis->setRange(-400, 400);
    customPlot->yAxis->grid()->setSubGridVisible(true);

    // 网格样式
    customPlot->xAxis->grid()->setPen(QPen(QColor(200, 200, 200), 1, Qt::DotLine));
    customPlot->yAxis->grid()->setPen(QPen(QColor(200, 200, 200), 1, Qt::DotLine));
    customPlot->xAxis->grid()->setSubGridPen(QPen(QColor(220, 220, 220), 1, Qt::DotLine));
    customPlot->yAxis->grid()->setSubGridPen(QPen(QColor(220, 220, 220), 1, Qt::DotLine));

    // ============ 6. 图例设置 ============
    customPlot->legend->setVisible(true);
    customPlot->legend->setFont(QFont("Arial", 9));
    customPlot->legend->setBrush(QBrush(QColor(255, 255, 255, 200))); // 半透明背景
    customPlot->legend->setBorderPen(QPen(QColor(180, 180, 180), 1));

    // 图例位置
    customPlot->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignTop|Qt::AlignRight);

    // qDebug()<<"7. 十字线初始化";
    // ============ 7. 十字线初始化 ============
    // 水平线
    crosshairH = new QCPItemStraightLine(customPlot);
    crosshairH->setPen(QPen(QColor(150, 150, 150), 1, Qt::DashLine));
    crosshairH->setVisible(false);

    // 垂直线
    crosshairV = new QCPItemStraightLine(customPlot);
    crosshairV->setPen(QPen(QColor(150, 150, 150), 1, Qt::DashLine));
    crosshairV->setVisible(false);

    // 坐标标签
    coordText = new QCPItemText(customPlot);
    coordText->setPositionAlignment(Qt::AlignLeft|Qt::AlignTop);
    coordText->position->setType(QCPItemPosition::ptAxisRectRatio);
    coordText->position->setCoords(0.02, 0.02); // 左上角
    coordText->setText("X: -, Y: -");
    coordText->setTextAlignment(Qt::AlignLeft);
    coordText->setFont(QFont(font().family(), 9));
    coordText->setPadding(QMargins(5, 5, 5, 5));
    coordText->setBrush(QBrush(QColor(255, 255, 255, 200)));
    coordText->setPen(QPen(QColor(100, 100, 100)));

    // 创建阈值线
    m_thresholdLine = new QCPItemStraightLine(customPlot);
    m_thresholdLine->point1->setCoords(customPlot->xAxis->range().lower, 0);
    m_thresholdLine->point2->setCoords(customPlot->xAxis->range().upper, 0);
    m_thresholdLine->setPen(QPen(QColor(50, 180, 50), 2, Qt::DashLine));

    // 创建阈值标签
    m_thresholdLabel = new QCPItemText(customPlot);
    m_thresholdLabel->setText(QString::number(0.0, 'f', 2));
    m_thresholdLabel->setPositionAlignment(Qt::AlignRight | Qt::AlignTop);  // 对齐方式
    m_thresholdLabel->position->setParentAnchor(m_thresholdLine->point1);   // 锚定到直线右端
    m_thresholdLabel->position->setCoords(50, -5);  // 向右5像素，向上5像素的偏移
    m_thresholdLabel->setPadding(QMargins(2, 2, 2, 2));  // 增加内边距
    m_thresholdLabel->setBrush(QBrush(Qt::white));  // 设置白色背景
    m_thresholdLabel->setPen(QPen(Qt::black));     // 黑色边框

    threshold =m_thresholdLabel->text().toDouble();

    // QFont font1;
    // font1.setStyleStrategy(QFont::NoAntialias);
    // customPlot->xAxis->setTickLabelFont(font1);
    // customPlot->yAxis->setTickLabelFont(font1);

    // 初始化拖动状态
    m_draggingThreshold = false;

    // 设置交互
    // customPlot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom|QCP::iSelectPlottables);
    customPlot->axisRect()->setRangeDrag(Qt::Vertical);
    customPlot->axisRect()->setRangeZoom(Qt::Vertical);
    connect(customPlot, &QCustomPlot::mousePress, this, &HomeGui::onMousePress);
    connect(customPlot, &QCustomPlot::mouseMove, this, &HomeGui::onMouseMove);
    connect(customPlot, &QCustomPlot::mouseRelease, this, &HomeGui::onMouseRelease);
    connect(customPlot, &QCustomPlot::mouseWheel, this, &HomeGui::onmouseWheel);
    connect(customPlot, &QCustomPlot::selectionChangedByUser, this, &HomeGui::onselectionChanged);


    customPlot->setNotAntialiasedElements(QCP::aeAll);

    // customPlot->setAntialiasedElements(QCP::aeAll);           // 开启所有元素抗锯齿

    // ============ 8. 重绘图表 ============
    customPlot->replot();
}

void HomeGui::setupCustomPlot_spike()
{
    customPlot_spike = ui->widget_Spike;

    qDebug()<<"init spike customplot";

    // ============ 1. 图表基本设置 ============
    // 设置背景色
    customPlot_spike->setBackground(QBrush(QColor(245, 245, 245)));

    // 添加标题
    customPlot_spike->plotLayout()->insertRow(0);
    QCPTextElement *title = new QCPTextElement(customPlot_spike, "spike", QFont("Arial", 12, QFont::Bold));
    customPlot_spike->plotLayout()->addElement(0, 0, title);


    // ============ 5. 坐标轴设置 ============
    // X轴
    customPlot_spike->xAxis->setLabel("Time(ms)");
    customPlot_spike->xAxis->setRange(0, 1.6); // 1.6毫秒数据
    customPlot_spike->xAxis->grid()->setSubGridVisible(true);

    // Y轴
    customPlot_spike->yAxis->setLabel("Amplitude(uV)");
    customPlot_spike->yAxis->setRange(-400, 400);
    customPlot_spike->yAxis->grid()->setSubGridVisible(true);

    // 网格样式
    customPlot_spike->xAxis->grid()->setPen(QPen(QColor(200, 200, 200), 1, Qt::DotLine));
    customPlot_spike->yAxis->grid()->setPen(QPen(QColor(200, 200, 200), 1, Qt::DotLine));
    customPlot_spike->xAxis->grid()->setSubGridPen(QPen(QColor(220, 220, 220), 1, Qt::DotLine));
    customPlot_spike->yAxis->grid()->setSubGridPen(QPen(QColor(220, 220, 220), 1, Qt::DotLine));

    // ============ 6. 图例设置 ============
    customPlot_spike->legend->setVisible(true);
    customPlot_spike->legend->setFont(QFont("Arial", 9));
    customPlot_spike->legend->setBrush(QBrush(QColor(255, 255, 255, 200))); // 半透明背景
    customPlot_spike->legend->setBorderPen(QPen(QColor(180, 180, 180), 1));


    // 创建并配置SpinBox（放在右上角）
    maxGraphSpinBox = new QSpinBox(customPlot_spike);
    maxGraphSpinBox->setRange(1, 500); // 允许1-100个波形
    maxGraphSpinBox->setValue(100);
    maxGraphSpinBox->setFixedSize(100, 30);
    maxGraphSpinBox->setToolTip("Maximum number of waveforms");
    maxGraphSpinBox->move(customPlot_spike->width()+100, 2); // 右上角位置

    // 连接信号槽
    connect(maxGraphSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &HomeGui::onMaxGraphCountChanged);

    qDebug()<<"7. 十字线初始化";
    // ============ 7. 十字线初始化 ============
    // 水平线
    spikecrosshairH = new QCPItemStraightLine(customPlot_spike);
    spikecrosshairH->setPen(QPen(QColor(150, 150, 150), 1, Qt::DashLine));
    spikecrosshairH->setVisible(false);

    // 垂直线
    spikecrosshairV = new QCPItemStraightLine(customPlot_spike);
    spikecrosshairV->setPen(QPen(QColor(150, 150, 150), 1, Qt::DashLine));
    spikecrosshairV->setVisible(false);


    customPlot_spike->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);
    customPlot_spike->axisRect()->setRangeDrag(Qt::Vertical);
    customPlot_spike->axisRect()->setRangeZoom(Qt::Vertical);

    customPlot_spike->legend->setVisible(false);

    // ============ 8. 重绘图表 ============
    customPlot_spike->replot();

}

void HomeGui::setupCustomPlot_ISI()
{

    customPlot_ISI = ui->widget_ISI;

    qDebug()<<"init ISI customplot";

    // 添加标题
    customPlot_ISI->plotLayout()->insertRow(0);
    QCPTextElement *title = new QCPTextElement(customPlot_ISI, "ISI", QFont("Arial", 12, QFont::Bold));
    customPlot_ISI->plotLayout()->addElement(0, 0, title);

    QCPAxis *keyAxis = customPlot_ISI->xAxis;
    QCPAxis *valueAxis = customPlot_ISI->yAxis;
    fossil = new QCPBars(keyAxis, valueAxis);  // 使用xAxis作为柱状图的key轴，yAxis作为value轴

    fossil->setAntialiased(false); // 为了更好的边框效果，关闭抗齿锯
    fossil->setName("Inter-Spike-interval"); // 设置柱状图的名字，可在图例中显示
    fossil->setPen(QPen(QColor(0, 168, 140).lighter(130))); // 设置柱状图的边框颜色
    fossil->setBrush(QColor(0, 168, 140));  // 设置柱状图的画刷颜色

    // 为柱状图设置一个文字类型的key轴，ticks决定了轴的范围，而labels决定了轴的刻度文字的显示
    // QVector<double> ticks;
    // QVector<QString> labels;

    // QVector<double> fossilData;
    // for (int i=1;i<=100;i++) {
    //     ticks.append(i);
    //     // labels.append(QString("%1ms").arg(i));
    //     if(i%10==0)
    //     {
    //         labels.append(QString("%1ms").arg(i));
    //     }
    //     else
    //     {

    //         labels.append(QString(""));
    //     }

    // }

    // for (int i=1;i<=100;i++) {
    //     fossilData.append(i);
    // }

    // QSharedPointer<QCPAxisTickerText> textTicker(new QCPAxisTickerText);
    // textTicker->addTicks(ticks, labels);


    // keyAxis->setTicker(textTicker);        // 设置为文字轴



    // keyAxis->setTickLabelRotation(60);     // 轴刻度文字旋转60度
    // keyAxis->setSubTicks(false);           // 不显示子刻度
    // keyAxis->setTickLength(0, 4);          // 轴内外刻度的长度分别是0,4,也就是轴内的刻度线不显示
    // keyAxis->setRange(0, ticks.size()+1);               // 设置范围
    // keyAxis->setUpperEnding(QCPLineEnding::esSpikeArrow);

    // valueAxis->setRange(0, fossilData.size());
    // valueAxis->setPadding(35);             // 轴的内边距，可以到QCustomPlot之开始（一）看图解
    // valueAxis->setLabel("count");
    // valueAxis->setUpperEnding(QCPLineEnding::esSpikeArrow);
    // // fossil->setData(ticks, fossilData);

    customPlot_ISI->xAxis->setLabel("Time (ms)");
    customPlot_ISI->xAxis->setRange(0, 100); // 100ms数据
    customPlot_ISI->xAxis->grid()->setSubGridVisible(true);

    // Y轴
    customPlot_ISI->yAxis->setLabel("count");
    customPlot_ISI->yAxis->setRange(0, 100);
    customPlot_ISI->yAxis->grid()->setSubGridVisible(true);


    // 设置交互
    customPlot_ISI->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);

    connect(customPlot_ISI->xAxis, QOverload<const QCPRange&>::of(&QCPAxis::rangeChanged),
            this, [this](const QCPRange &range) {
        QCPRange clamped = range;
        if (clamped.lower < 0) { clamped.lower = 0; clamped.upper = clamped.lower + range.size(); }
        if (clamped.upper > 100) { clamped.upper = 100; clamped.lower = clamped.upper - range.size(); }
        if (clamped.lower < 0) clamped.lower = 0;
        if (clamped != range) {
            customPlot_ISI->xAxis->blockSignals(true);
            customPlot_ISI->xAxis->setRange(clamped);
            customPlot_ISI->xAxis->blockSignals(false);
        }
    });

    // ============ 8. 重绘图表 ============
    customPlot_ISI->replot();







}

void HomeGui::setupCustomPlot_Raster()
{
    customPlot_Raster = ui->widget_raster;

    qDebug()<<"init Raster customplot";

    // ============ 1. 图表基本设置 ============
    // 设置背景色
    customPlot_Raster->setBackground(QBrush(QColor(245, 245, 245)));

    // 添加标题
    customPlot_Raster->plotLayout()->insertRow(0);
    QCPTextElement *title = new QCPTextElement(customPlot_Raster, "raster", QFont("Arial", 12, QFont::Bold));
    customPlot_Raster->plotLayout()->addElement(0, 0, title);



    const int numChannels = channelMax;
    const double timeRange = 2000;


    // 为每个通道创建一个图形
    for (int channel = 0; channel < numChannels; ++channel)
    {
        // 创建新图形
        QCPGraph* graph = customPlot_Raster->addGraph();

        QPen bluePen(QColor(50, 50, 255), 1);
        graph->setPen(bluePen);
        graph->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, 5));
        graph->setLineStyle(QCPGraph::lsLine);
    }

    // 设置坐标轴范围
    customPlot_Raster->xAxis->setRange(0, timeRange);

    customPlot_Raster->yAxis->setRange(-1, numChannels +0.5);  // 让通道居中显示

    // 设置y轴刻度为整数（通道号）
    // 使用新的 ticker 系统：
    QSharedPointer<QCPAxisTickerText> textTicker(new QCPAxisTickerText);
    for (int i = 0; i < numChannels; ++i) {
        // 添加刻度位置和标签
        if(i%16==0)
        {
          textTicker->addTick(i, QString("channel %1").arg(i));
        }
        else if(i == 127)
        {
            textTicker->addTick(i, QString("channel 127"));
        }
        else
        {
            textTicker->addTick(i, QString(""));
        }

    }
    customPlot_Raster->yAxis->setTicker(textTicker);
    // customPlot_Raster->yAxis->ticker()->setTickCount(numChannels);

    // 网格样式
    customPlot_Raster->xAxis->grid()->setPen(QPen(QColor(200, 200, 200), 1, Qt::DotLine));
    customPlot_Raster->yAxis->grid()->setPen(QPen(QColor(200, 200, 200), 1, Qt::DotLine));
    customPlot_Raster->xAxis->grid()->setSubGridPen(QPen(QColor(220, 220, 220), 1, Qt::DotLine));
    customPlot_Raster->yAxis->grid()->setSubGridPen(QPen(QColor(220, 220, 220), 1, Qt::DotLine));

    // ============ 6. 图例设置 ============
    customPlot_Raster->legend->setVisible(true);
    customPlot_Raster->legend->setFont(QFont("Arial", 9));
    customPlot_Raster->legend->setBrush(QBrush(QColor(255, 255, 255, 200))); // 半透明背景
    customPlot_Raster->legend->setBorderPen(QPen(QColor(180, 180, 180), 1));

    // 图例位置
    customPlot_Raster->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignTop|Qt::AlignRight);

    qDebug()<<"7. 十字线初始化";
    // ============ 7. 十字线初始化 ============
    // 水平线
    RastercrosshairH = new QCPItemStraightLine(customPlot_Raster);
    RastercrosshairH->setPen(QPen(QColor(150, 150, 150), 1, Qt::DashLine));
    RastercrosshairH->setVisible(false);

    // 垂直线
    RastercrosshairV = new QCPItemStraightLine(customPlot_Raster);
    RastercrosshairV->setPen(QPen(QColor(150, 150, 150), 1, Qt::DashLine));
    RastercrosshairV->setVisible(false);

    customPlot_Raster->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);

    customPlot_Raster->legend->setVisible(false);

    customPlot_Raster->axisRect()->setRangeDrag(Qt::Vertical);
    customPlot_Raster->axisRect()->setRangeZoom(Qt::Vertical);

    connect(customPlot_Raster, &QCustomPlot::mouseWheel, this, &HomeGui::onRastermouseWheel);

    // 一次性设置渲染参数（移出循环）
    customPlot_Raster->setNotAntialiasedElements(QCP::aeAll);
    QFont Rasterfont;
    Rasterfont.setStyleStrategy(QFont::NoAntialias);
    customPlot_Raster->xAxis->setTickLabelFont(Rasterfont);
    customPlot_Raster->yAxis->setTickLabelFont(Rasterfont);

    // ============ 8. 重绘图表 ============
    customPlot_Raster->replot();


}

void HomeGui::setupCustomPlot_impedance()
{
    customPlot_impedance = ui->widget_imped;

    qDebug()<<"init Raster customplot";

    // ============ 1. 图表基本设置 ============
    // 设置背景色
    customPlot_impedance->setBackground(QBrush(QColor(245, 245, 245)));

    // 添加标题
    customPlot_impedance->plotLayout()->insertRow(0);
    QCPTextElement *title = new QCPTextElement(customPlot_impedance, "Impedance", QFont("Arial", 12, QFont::Bold));
    customPlot_impedance->plotLayout()->addElement(0, 0, title);

    // ============ 2. 创建多条曲线 ============
    customPlot_impedance->addGraph(); // 通道1

    // ============ 3. 设置曲线样式 ============
    // 通道1：红色实线，带圆形数据点
    QPen greenPen(QColor(50, 180, 50), 1.5);
    customPlot_impedance->graph(0)->setName("Impedance");


    // ============ 5. 坐标轴设置 ============
    // X轴
    customPlot_impedance->xAxis->setLabel("Time(ms)");
    customPlot_impedance->xAxis->setRange(0, 200); // 10秒数据
    customPlot_impedance->xAxis->grid()->setSubGridVisible(true);

    // Y轴
    customPlot_impedance->yAxis->setLabel("Amplitude(uV)");
    customPlot_impedance->yAxis->setRange(-6000, 6000);
    customPlot_impedance->yAxis->grid()->setSubGridVisible(true);

    // 网格样式
    customPlot_impedance->xAxis->grid()->setPen(QPen(QColor(200, 200, 200), 1, Qt::DotLine));
    customPlot_impedance->yAxis->grid()->setPen(QPen(QColor(200, 200, 200), 1, Qt::DotLine));
    customPlot_impedance->xAxis->grid()->setSubGridPen(QPen(QColor(220, 220, 220), 1, Qt::DotLine));
    customPlot_impedance->yAxis->grid()->setSubGridPen(QPen(QColor(220, 220, 220), 1, Qt::DotLine));

    // ============ 6. 图例设置 ============
    customPlot_impedance->legend->setVisible(true);
    customPlot_impedance->legend->setFont(QFont("Arial", 9));
    customPlot_impedance->legend->setBrush(QBrush(QColor(255, 255, 255, 200))); // 半透明背景
    customPlot_impedance->legend->setBorderPen(QPen(QColor(180, 180, 180), 1));

    // 图例位置
    customPlot_impedance->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignTop|Qt::AlignRight);

    qDebug()<<"7. 十字线初始化";
    // ============ 7. 十字线初始化 ============
    // 水平线
    impedancecrosshairH = new QCPItemStraightLine(customPlot_impedance);
    impedancecrosshairH->setPen(QPen(QColor(150, 150, 150), 1, Qt::DashLine));
    impedancecrosshairH->setVisible(false);

    // 垂直线
    impedancecrosshairV = new QCPItemStraightLine(customPlot_impedance);
    impedancecrosshairV->setPen(QPen(QColor(150, 150, 150), 1, Qt::DashLine));
    impedancecrosshairV->setVisible(false);

    // 坐标标签
    impedancecoordText = new QCPItemText(customPlot_impedance);
    impedancecoordText->setPositionAlignment(Qt::AlignLeft|Qt::AlignTop);
    impedancecoordText->position->setType(QCPItemPosition::ptAxisRectRatio);
    impedancecoordText->position->setCoords(0.02, 0.02); // 左上角
    impedancecoordText->setText("ImpedanceValue:");
    impedancecoordText->setTextAlignment(Qt::AlignLeft);
    impedancecoordText->setFont(QFont(font().family(), 9));
    impedancecoordText->setPadding(QMargins(5, 5, 5, 5));
    impedancecoordText->setBrush(QBrush(QColor(255, 255, 255, 200)));
    impedancecoordText->setPen(QPen(QColor(100, 100, 100)));
//    coordText->setVisible(false);

    customPlot_impedance->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);
    customPlot_impedance->setNotAntialiasedElements(QCP::aeAll);
    QFont font1;
    font1.setStyleStrategy(QFont::NoAntialias);
    customPlot_impedance->xAxis->setTickLabelFont(font1);
    customPlot_impedance->yAxis->setTickLabelFont(font1);

    connect(customPlot_impedance->xAxis, QOverload<const QCPRange&>::of(&QCPAxis::rangeChanged),
            this, [this](const QCPRange &range) {
        QCPRange clamped = range;
        if (clamped.lower < 0) { clamped.lower = 0; clamped.upper = clamped.lower + range.size(); }
        if (clamped.upper > impedanceMaxTime) { clamped.upper = impedanceMaxTime; clamped.lower = clamped.upper - range.size(); }
        if (clamped.lower < 0) clamped.lower = 0;
        if (clamped != range) {
            customPlot_impedance->xAxis->blockSignals(true);
            customPlot_impedance->xAxis->setRange(clamped);
            customPlot_impedance->xAxis->blockSignals(false);
        }
    });

    // ============ 8. 重绘图表 ============
    customPlot_impedance->replot();

}

void HomeGui::setupCustomPlot_Decoding()
{

    customPlot_Decoding = ui->widget_Decoding;

    qDebug()<<"init Raster customplot";

    // ============ 1. 图表基本设置 ============
    // 设置背景色
    customPlot_Decoding->setBackground(QBrush(QColor(245, 245, 245)));

    // 添加标题
    customPlot_Decoding->plotLayout()->insertRow(0);
    QCPTextElement *title = new QCPTextElement(customPlot_Decoding, "Decoding Result", QFont("Arial", 12, QFont::Bold));
    customPlot_Decoding->plotLayout()->addElement(0, 0, title);

    // ============ 2. 创建多条曲线 ============
    customPlot_Decoding->addGraph(); // 通道1

    customPlot_Decoding->addGraph(); // 通道1

    // ============ 3. 设置曲线样式 ============


    // 通道1：红色实线，带圆形数据点

    customPlot_Decoding->graph(0)->setPen(QPen(QColor(0, 0, 0), 1.5));
    customPlot_Decoding->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, 5));
    customPlot_Decoding->graph(0)->setName("X");

    // 通道2：绿色虚线，带方形数据点
    QPen greenPen(QColor(50, 180, 50), 1.5);
    customPlot_Decoding->graph(1)->setPen(greenPen);
    customPlot_Decoding->graph(1)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, 5));
    customPlot_Decoding->graph(1)->setName("Y");


    // ============ 5. 坐标轴设置 ============
    // X轴
    customPlot_Decoding->xAxis->setLabel("Time(ms)");
    customPlot_Decoding->xAxis->setRange(0, 20000); // 10秒数据
    customPlot_Decoding->xAxis->grid()->setSubGridVisible(true);

    // Y轴
    customPlot_Decoding->yAxis->setLabel("Amplitude");
    customPlot_Decoding->yAxis->setRange(-6000, 6000);
    customPlot_Decoding->yAxis->grid()->setSubGridVisible(true);

    // 网格样式
    customPlot_Decoding->xAxis->grid()->setPen(QPen(QColor(200, 200, 200), 1, Qt::DotLine));
    customPlot_Decoding->yAxis->grid()->setPen(QPen(QColor(200, 200, 200), 1, Qt::DotLine));
    customPlot_Decoding->xAxis->grid()->setSubGridPen(QPen(QColor(220, 220, 220), 1, Qt::DotLine));
    customPlot_Decoding->yAxis->grid()->setSubGridPen(QPen(QColor(220, 220, 220), 1, Qt::DotLine));

    // ============ 6. 图例设置 ============
    customPlot_Decoding->legend->setVisible(true);
    customPlot_Decoding->legend->setFont(QFont("Arial", 9));
    customPlot_Decoding->legend->setBrush(QBrush(QColor(255, 255, 255, 200))); // 半透明背景
    customPlot_Decoding->legend->setBorderPen(QPen(QColor(180, 180, 180), 1));

    // 图例位置
    customPlot_Decoding->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignTop|Qt::AlignRight);

    customPlot_Decoding->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);

    customPlot_Decoding->setNotAntialiasedElements(QCP::aeAll);
    QFont font;
    font.setStyleStrategy(QFont::NoAntialias);
    customPlot_Decoding->xAxis->setTickLabelFont(font);
    customPlot_Decoding->yAxis->setTickLabelFont(font);

    // ============ 8. 重绘图表 ============
    customPlot_Decoding->replot();

}

void HomeGui::setupInteractions()
{

    // 鼠标移动事件 - 显示十字线和坐标
    connect(customPlot, &QCustomPlot::mouseMove, this, [=](QMouseEvent *event)
    {
        double x = customPlot->xAxis->pixelToCoord(event->pos().x());
        double y = customPlot->yAxis->pixelToCoord(event->pos().y());

        // 更新坐标显示
        coordText->setText(QString("X: %1 ms\nY: %2 uV").arg(x, 0, 'f', 2).arg(y, 0, 'f', 2));

        // 显示十字线
        // crosshairV->point1->setCoords(x, customPlot->yAxis->range().lower);
        // crosshairV->point2->setCoords(x, customPlot->yAxis->range().upper);
        // crosshairH->point1->setCoords(customPlot->xAxis->range().lower, y);
        // crosshairH->point2->setCoords(customPlot->xAxis->range().upper, y);

        // crosshairV->setVisible(true);
        // crosshairH->setVisible(true);
        coordText->setVisible(true);

        customPlot->replot();
    });

//     鼠标离开图表区域时隐藏十字线
    connect(customPlot, &QCustomPlot::mouseRelease, this, [=]()
    {
        crosshairV->setVisible(false);
        crosshairH->setVisible(false);
        customPlot->replot();
    });

    // 旧版兼容的缩放控制
    customPlot->setInteraction(QCP::iRangeZoom, true);  // 启用缩放

    // 双击重置视图
    connect(customPlot, &QCustomPlot::mouseDoubleClick, this, [=]()
    {
        customPlot->rescaleAxes();
        customPlot->replot();
    });

//     右键菜单
    customPlot->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(customPlot, &QCustomPlot::customContextMenuRequested, this, &HomeGui::showContextMenu);

    customPlot_spike->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(customPlot_spike, &QCustomPlot::customContextMenuRequested, this, &HomeGui::showContextMenu_spike);


    customPlot_impedance->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(customPlot_impedance, &QCustomPlot::customContextMenuRequested, this, &HomeGui::showContextMenu_impedance);
}

void HomeGui::setupCustomPlot_loaddata()
{
    customPlot_loaddata = ui->widget_loaddata;


// #ifdef QCUSTOMPLOT_USE_OPENGL
//     customPlot_loaddata->setOpenGl(true);

//     // 设置适当的重绘策略
//     customPlot_loaddata->setBufferDevicePixelRatio(1);
//     customPlot_loaddata->setPlottingHint(QCP::phImmediateRefresh, false);
// #endif
//     if (!QOpenGLContext::currentContext()) {
//         qDebug() << "OpenGL not supported on this system";
//         customPlot_loaddata->setOpenGl(false); // 回退到软件渲染
//     }

    qDebug() << "OpenGL acceleration enabled:" << customPlot_loaddata->openGl();

    qDebug()<<"init customplot";

    // ============ 1. 图表基本设置 ============
    // 设置背景色
    customPlot_loaddata->setBackground(QBrush(QColor(245, 245, 245)));

    // 添加标题
    customPlot_loaddata->plotLayout()->insertRow(0);
    QCPTextElement *title = new QCPTextElement(customPlot_loaddata, "Raw signal", QFont("Arial", 12, QFont::Bold));
    customPlot_loaddata->plotLayout()->addElement(0, 0, title);

    // ============ 2. 创建多条曲线 ============
    customPlot_loaddata->addGraph(); // 通道1
    customPlot_loaddata->addGraph(); // 通道2
    customPlot_loaddata->addGraph(); // 通道3

    // ============ 3. 设置曲线样式 ============
    // 通道1：红色实线，带圆形数据点
    customPlot_loaddata->graph(0)->setPen(QPen(Qt::red, 1));
    customPlot_loaddata->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, 5));
    // customPlot_loaddata->graph(0)->setLineStyle(QCPGraph::lsLine);      // 直线（默认）
    customPlot_loaddata->graph(0)->setName("Raw signal");

    // 通道2：绿色虚线，带方形数据点
    QPen greenPen(QColor(50, 180, 50), 1);
    //    greenPen.setStyle(Qt::DashLine);

    customPlot_loaddata->graph(1)->setPen(greenPen);
    customPlot_loaddata->graph(1)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, 5));
    customPlot_loaddata->graph(1)->setName("Threshold");

    // 通道3：蓝色点线，带菱形数据点
    QPen bluePen(QColor(50, 50, 255), 1);
    // bluePen.setStyle(Qt::DotLine);
    customPlot_loaddata->graph(2)->setPen(bluePen);
    customPlot_loaddata->graph(2)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, 1));
    customPlot_loaddata->graph(2)->setName("spike");
    customPlot_loaddata->graph(2)->setLineStyle(QCPGraph::lsLine);



    // ============ 5. 坐标轴设置 ============
    // X轴
    customPlot_loaddata->xAxis->setLabel("Time (ms)");
    customPlot_loaddata->xAxis->setRange(0, 2000); // 2000ms数据
    customPlot_loaddata->xAxis->grid()->setSubGridVisible(true);

    // Y轴
    customPlot_loaddata->yAxis->setLabel("Amplitude(uV)");
    customPlot_loaddata->yAxis->setRange(-400, 400);
    customPlot_loaddata->yAxis->grid()->setSubGridVisible(true);

    // 网格样式
    customPlot_loaddata->xAxis->grid()->setPen(QPen(QColor(200, 200, 200), 1, Qt::DotLine));
    customPlot_loaddata->yAxis->grid()->setPen(QPen(QColor(200, 200, 200), 1, Qt::DotLine));
    customPlot_loaddata->xAxis->grid()->setSubGridPen(QPen(QColor(220, 220, 220), 1, Qt::DotLine));
    customPlot_loaddata->yAxis->grid()->setSubGridPen(QPen(QColor(220, 220, 220), 1, Qt::DotLine));

    // ============ 6. 图例设置 ============
    customPlot_loaddata->legend->setVisible(true);
    customPlot_loaddata->legend->setFont(QFont("Arial", 9));
    customPlot_loaddata->legend->setBrush(QBrush(QColor(255, 255, 255, 200))); // 半透明背景
    customPlot_loaddata->legend->setBorderPen(QPen(QColor(180, 180, 180), 1));

    // 图例位置
    customPlot_loaddata->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignTop|Qt::AlignRight);

    // qDebug()<<"7. 十字线初始化";
    // ============ 7. 十字线初始化 ============
    // 水平线
    crosshairHfile = new QCPItemStraightLine(customPlot_loaddata);
    crosshairHfile->setPen(QPen(QColor(150, 150, 150), 1, Qt::DashLine));
    crosshairHfile->setVisible(false);

    // 垂直线
    crosshairVfile = new QCPItemStraightLine(customPlot_loaddata);
    crosshairVfile->setPen(QPen(QColor(150, 150, 150), 1, Qt::DashLine));
    crosshairVfile->setVisible(false);

    // 坐标标签
    coordTextfile = new QCPItemText(customPlot_loaddata);
    coordTextfile->setPositionAlignment(Qt::AlignLeft|Qt::AlignTop);
    coordTextfile->position->setType(QCPItemPosition::ptAxisRectRatio);
    coordTextfile->position->setCoords(0.02, 0.02); // 左上角
    coordTextfile->setText("X: -, Y: -");
    coordTextfile->setTextAlignment(Qt::AlignLeft);
    coordTextfile->setFont(QFont(font().family(), 9));
    coordTextfile->setPadding(QMargins(5, 5, 5, 5));
    coordTextfile->setBrush(QBrush(QColor(255, 255, 255, 200)));
    coordTextfile->setPen(QPen(QColor(100, 100, 100)));

    // 创建阈值线
    m_thresholdLinefile = new QCPItemStraightLine(customPlot_loaddata);
    m_thresholdLinefile->point1->setCoords(customPlot_loaddata->xAxis->range().lower, 50);
    m_thresholdLinefile->point2->setCoords(customPlot_loaddata->xAxis->range().upper, 50);
    m_thresholdLinefile->setPen(QPen(QColor(50, 180, 50), 2, Qt::DashLine));

    // 创建阈值标签
    m_thresholdLabelfile = new QCPItemText(customPlot_loaddata);
    m_thresholdLabelfile->setText(QString::number(50.0, 'f', 2));
    m_thresholdLabelfile->setPositionAlignment(Qt::AlignRight | Qt::AlignTop);  // 对齐方式
    m_thresholdLabelfile->position->setParentAnchor(m_thresholdLinefile->point1);   // 锚定到直线右端
    m_thresholdLabelfile->position->setCoords(50, -5);  // 向右5像素，向上5像素的偏移
    m_thresholdLabelfile->setPadding(QMargins(2, 2, 2, 2));  // 增加内边距
    m_thresholdLabelfile->setBrush(QBrush(Qt::white));  // 设置白色背景
    m_thresholdLabelfile->setPen(QPen(Qt::black));     // 黑色边框

    thresholdfile =m_thresholdLabelfile->text().toDouble();

    QFont font1;
    font1.setStyleStrategy(QFont::NoAntialias);
    customPlot_loaddata->xAxis->setTickLabelFont(font1);
    customPlot_loaddata->yAxis->setTickLabelFont(font1);

    // 初始化拖动状态
    m_draggingThresholdfile = false;

    // 设置交互
    customPlot_loaddata->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom|QCP::iSelectPlottables);
    // customPlot_loaddata->axisRect()->setRangeDrag(Qt::Vertical);
    // customPlot_loaddata->axisRect()->setRangeZoom(Qt::Vertical);
    connect(customPlot_loaddata, &QCustomPlot::mousePress, this, &HomeGui::onMousePressfile);
    connect(customPlot_loaddata, &QCustomPlot::mouseMove, this, &HomeGui::onMouseMovefile);
    connect(customPlot_loaddata, &QCustomPlot::mouseRelease, this, &HomeGui::onMouseRelease);
    // connect(customPlot_loaddata, &QCustomPlot::mouseWheel, this, &HomeGui::onmouseWheel);
    // connect(customPlot_loaddata, &QCustomPlot::selectionChangedByUser, this, &HomeGui::onselectionChanged);


    customPlot_loaddata->setNotAntialiasedElements(QCP::aeAll);
    // customPlot_loaddata->setAntialiasedElements(QCP::aeAll);
    // customPlot_loaddata->setAntialiasedElements(QCP::aePlottables);
    // ============ 8. 重绘图表 ============
    customPlot_loaddata->replot();

}

void HomeGui::setupCustomPlot_spike_loaddata()
{
    customPlot_spike_loaddata = ui->widget_Spike_loaddata;

    qDebug()<<"init spike customplot";

    // ============ 1. 图表基本设置 ============
    // 设置背景色
    customPlot_spike_loaddata->setBackground(QBrush(QColor(245, 245, 245)));

    // 添加标题
    customPlot_spike_loaddata->plotLayout()->insertRow(0);
    QCPTextElement *title = new QCPTextElement(customPlot_spike_loaddata, "spike", QFont("Arial", 12, QFont::Bold));
    customPlot_spike_loaddata->plotLayout()->addElement(0, 0, title);


    // ============ 5. 坐标轴设置 ============
    // X轴
    customPlot_spike_loaddata->xAxis->setLabel("Time(ms)");
    customPlot_spike_loaddata->xAxis->setRange(0, 1.6); // 1.6毫秒数据
    customPlot_spike_loaddata->xAxis->grid()->setSubGridVisible(true);

    // Y轴
    customPlot_spike_loaddata->yAxis->setLabel("Amplitude(uV)");
    customPlot_spike_loaddata->yAxis->setRange(-400, 400);
    customPlot_spike_loaddata->yAxis->grid()->setSubGridVisible(true);

    // 网格样式
    customPlot_spike_loaddata->xAxis->grid()->setPen(QPen(QColor(200, 200, 200), 1, Qt::DotLine));
    customPlot_spike_loaddata->yAxis->grid()->setPen(QPen(QColor(200, 200, 200), 1, Qt::DotLine));
    customPlot_spike_loaddata->xAxis->grid()->setSubGridPen(QPen(QColor(220, 220, 220), 1, Qt::DotLine));
    customPlot_spike_loaddata->yAxis->grid()->setSubGridPen(QPen(QColor(220, 220, 220), 1, Qt::DotLine));

    // ============ 6. 图例设置 ============
    customPlot_spike_loaddata->legend->setVisible(true);
    customPlot_spike_loaddata->legend->setFont(QFont("Arial", 9));
    customPlot_spike_loaddata->legend->setBrush(QBrush(QColor(255, 255, 255, 200))); // 半透明背景
    customPlot_spike_loaddata->legend->setBorderPen(QPen(QColor(180, 180, 180), 1));


    // 创建并配置SpinBox（放在右上角）
    maxGraphSpinBoxfile = new QSpinBox(customPlot_spike_loaddata);
    maxGraphSpinBoxfile->setRange(1, 500); // 允许1-100个波形
    maxGraphSpinBoxfile->setValue(100);
    maxGraphSpinBoxfile->setFixedSize(100, 30);
    maxGraphSpinBoxfile->setToolTip("Maximum number of waveforms");
    maxGraphSpinBoxfile->move(customPlot_spike_loaddata->width()+300, 2); // 右上角位置

    // 连接信号槽
    connect(maxGraphSpinBoxfile, QOverload<int>::of(&QSpinBox::valueChanged),
            this, [this](int value) {
                    maxGraphCountfile = value;
                    updatespikePlot_file();

            });

    qDebug()<<"7. 十字线初始化";
    // ============ 7. 十字线初始化 ============
    // 水平线
    spikecrosshairH = new QCPItemStraightLine(customPlot_spike_loaddata);
    spikecrosshairH->setPen(QPen(QColor(150, 150, 150), 1, Qt::DashLine));
    spikecrosshairH->setVisible(false);

    // 垂直线
    spikecrosshairV = new QCPItemStraightLine(customPlot_spike_loaddata);
    spikecrosshairV->setPen(QPen(QColor(150, 150, 150), 1, Qt::DashLine));
    spikecrosshairV->setVisible(false);


    customPlot_spike_loaddata->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);
    customPlot_spike_loaddata->axisRect()->setRangeDrag(Qt::Vertical);
    customPlot_spike_loaddata->axisRect()->setRangeZoom(Qt::Vertical);

    customPlot_spike_loaddata->legend->setVisible(false);

    // ============ 8. 重绘图表 ============
    customPlot_spike_loaddata->replot();

}

void HomeGui::setupCustomPlot_ISI_loaddata()
{
    customPlot_ISI_loaddata = ui->widget_ISI_loaddata;

    qDebug()<<"init ISI customplot";
    // 添加标题
    customPlot_ISI_loaddata->plotLayout()->insertRow(0);
    QCPTextElement *title = new QCPTextElement(customPlot_ISI_loaddata, "ISI", QFont("Arial", 12, QFont::Bold));
    customPlot_ISI_loaddata->plotLayout()->addElement(0, 0, title);

    QCPAxis *keyAxis = customPlot_ISI_loaddata->xAxis;
    QCPAxis *valueAxis = customPlot_ISI_loaddata->yAxis;
    fossil_file = new QCPBars(keyAxis, valueAxis);  // 使用xAxis作为柱状图的key轴，yAxis作为value轴

    fossil_file->setAntialiased(false); // 为了更好的边框效果，关闭抗齿锯
    fossil_file->setName("Inter-Spike-interval"); // 设置柱状图的名字，可在图例中显示
    fossil_file->setPen(QPen(QColor(0, 168, 140).lighter(130))); // 设置柱状图的边框颜色
    fossil_file->setBrush(QColor(0, 168, 140));  // 设置柱状图的画刷颜色

    // 为柱状图设置一个文字类型的key轴，ticks决定了轴的范围，而labels决定了轴的刻度文字的显示
    QVector<double> ticks;
    QVector<QString> labels;

    QVector<double> fossilData;
    for (int i=1;i<=100;i++) {
        ticks.append(i);
        // labels.append(QString("%1ms").arg(i));
        if(i%10==0)
        {
            labels.append(QString("%1ms").arg(i));
        }
        else
        {

            labels.append(QString(""));
        }

    }

    for (int i=1;i<=100;i++) {
        fossilData.append(i);
    }

    QSharedPointer<QCPAxisTickerText> textTicker(new QCPAxisTickerText);
    textTicker->addTicks(ticks, labels);


    keyAxis->setTicker(textTicker);        // 设置为文字轴



    keyAxis->setTickLabelRotation(60);     // 轴刻度文字旋转60度
    keyAxis->setSubTicks(false);           // 不显示子刻度
    keyAxis->setTickLength(0, 4);          // 轴内外刻度的长度分别是0,4,也就是轴内的刻度线不显示
    keyAxis->setRange(0, ticks.size()+1);               // 设置范围
    keyAxis->setUpperEnding(QCPLineEnding::esSpikeArrow);

    valueAxis->setRange(0, fossilData.size());
    valueAxis->setPadding(35);             // 轴的内边距，可以到QCustomPlot之开始（一）看图解
    valueAxis->setLabel("count");
    valueAxis->setUpperEnding(QCPLineEnding::esSpikeArrow);
    // fossil->setData(ticks, fossilData);


    // 设置交互
    customPlot_ISI_loaddata->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);


    // ============ 8. 重绘图表 ============
    customPlot_ISI_loaddata->replot();

}

void HomeGui::setupCustomPlot_Raster_loaddata()
{
    customPlot_Raster_loaddata = ui->widget_raster_loaddata;

    qDebug()<<"init Raster customplot";

    // ============ 1. 图表基本设置 ============
    // 设置背景色
    customPlot_Raster_loaddata->setBackground(QBrush(QColor(245, 245, 245)));

    // 添加标题
    customPlot_Raster_loaddata->plotLayout()->insertRow(0);
    QCPTextElement *title = new QCPTextElement(customPlot_Raster_loaddata, "raster", QFont("Arial", 12, QFont::Bold));
    customPlot_Raster_loaddata->plotLayout()->addElement(0, 0, title);



    const int numChannels = channelMax;
    const double timeRange = 2000;


    // 为每个通道创建一个图形
    for (int channel = 0; channel < numChannels; ++channel)
    {
        // 创建新图形
        QCPGraph* graph = customPlot_Raster_loaddata->addGraph();

        QPen bluePen(QColor(50, 50, 255), 1);
        graph->setPen(bluePen);
        graph->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, 5));
        graph->setLineStyle(QCPGraph::lsLine);
    }

    // 设置坐标轴范围
    customPlot_Raster_loaddata->xAxis->setRange(0, timeRange);

    customPlot_Raster_loaddata->yAxis->setRange(-1, numChannels +0.5);  // 让通道居中显示

    // 设置y轴刻度为整数（通道号）
    // 使用新的 ticker 系统：
    QSharedPointer<QCPAxisTickerText> textTicker(new QCPAxisTickerText);
    for (int i = 0; i < numChannels; ++i) {
        // 添加刻度位置和标签
        if(i%16==0)
        {
            textTicker->addTick(i, QString("channel %1").arg(i));
        }
        else if(i == 127)
        {
            textTicker->addTick(i, QString("channel 127"));
        }
        else
        {
            textTicker->addTick(i, QString(""));
        }

    }
    customPlot_Raster_loaddata->yAxis->setTicker(textTicker);
    // customPlot_Raster->yAxis->ticker()->setTickCount(numChannels);

    // 网格样式
    customPlot_Raster_loaddata->xAxis->grid()->setPen(QPen(QColor(200, 200, 200), 1, Qt::DotLine));
    customPlot_Raster_loaddata->yAxis->grid()->setPen(QPen(QColor(200, 200, 200), 1, Qt::DotLine));
    customPlot_Raster_loaddata->xAxis->grid()->setSubGridPen(QPen(QColor(220, 220, 220), 1, Qt::DotLine));
    customPlot_Raster_loaddata->yAxis->grid()->setSubGridPen(QPen(QColor(220, 220, 220), 1, Qt::DotLine));

    // ============ 6. 图例设置 ============
    customPlot_Raster_loaddata->legend->setVisible(true);
    customPlot_Raster_loaddata->legend->setFont(QFont("Arial", 9));
    customPlot_Raster_loaddata->legend->setBrush(QBrush(QColor(255, 255, 255, 200))); // 半透明背景
    customPlot_Raster_loaddata->legend->setBorderPen(QPen(QColor(180, 180, 180), 1));

    // 图例位置
    customPlot_Raster_loaddata->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignTop|Qt::AlignRight);

    qDebug()<<"7. 十字线初始化";
    // ============ 7. 十字线初始化 ============
    // 水平线
    RastercrosshairH = new QCPItemStraightLine(customPlot_Raster_loaddata);
    RastercrosshairH->setPen(QPen(QColor(150, 150, 150), 1, Qt::DashLine));
    RastercrosshairH->setVisible(false);

    // 垂直线
    RastercrosshairV = new QCPItemStraightLine(customPlot_Raster_loaddata);
    RastercrosshairV->setPen(QPen(QColor(150, 150, 150), 1, Qt::DashLine));
    RastercrosshairV->setVisible(false);

    customPlot_Raster_loaddata->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);

    customPlot_Raster_loaddata->legend->setVisible(false);

    // customPlot_Raster_loaddata->axisRect()->setRangeDrag(Qt::Vertical);
    // customPlot_Raster_loaddata->axisRect()->setRangeZoom(Qt::Vertical);

    connect(customPlot_Raster_loaddata, &QCustomPlot::mouseWheel, this, &HomeGui::onRasterfilemouseWheel);

    // 一次性设置渲染参数（移出循环）
    customPlot_Raster_loaddata->setNotAntialiasedElements(QCP::aeAll);
    QFont Rasterfont;
    Rasterfont.setStyleStrategy(QFont::NoAntialias);
    customPlot_Raster_loaddata->xAxis->setTickLabelFont(Rasterfont);
    customPlot_Raster_loaddata->yAxis->setTickLabelFont(Rasterfont);

    // ============ 8. 重绘图表 ============
    customPlot_Raster_loaddata->replot();

}

void HomeGui::showContextMenu(const QPoint &pos)
{
    customPlot = ui->widget;

    QMenu *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);

    // 添加菜单项
    menu->addAction("Save image", this, [=]()
    {
        QString fileName = QFileDialog::getSaveFileName(this, "Save image", "", "PNG (*.png);;JPG (*.jpg);;PDF (*.pdf)");
        if (!fileName.isEmpty())
        {
            if (fileName.endsWith(".png"))
                customPlot->savePng(fileName);
            else if (fileName.endsWith(".jpg"))
                customPlot->saveJpg(fileName);
            else if (fileName.endsWith(".pdf"))
                customPlot->savePdf(fileName);
        }
    });

    menu->addSeparator();

    menu->addAction("重置视图", this, [=]()
    {
        customPlot->rescaleAxes();
        customPlot->replot();
    });

    menu->addAction("显示/隐藏图例", this, [=]()
    {
        customPlot->legend->setVisible(!customPlot->legend->visible());
        customPlot->replot();
    });

    menu->addAction("Delet Mark", this, [=]()
    {
        if(Rawline!=nullptr)
        {
            qDebug()<<"Delet Mark";
            Rawline->setVisible(false);
            Rawlabel->setVisible(false);
            line_raster->setVisible(false);
        }

        if(RawlineB!=nullptr)
        {
            qDebug()<<"Delet Mark1";
            RawlineB->setVisible(false);
            RawlabelB->setVisible(false);
            line_rasterB->setVisible(false);
        }

        customPlot->replot();
        customPlot_Raster->replot();

    });

    // menu->addAction("lowPassFilter", this, [=]()
    //                 {
    //                     lowPassFilterFlag = true;
    //                     highPassFilterFlag = false;
    //                     notchFilterFlag = false;

    //                 });
    // menu->addAction("highPassFilter", this, [=]()
    //                 {
    //                     lowPassFilterFlag = false;
    //                     highPassFilterFlag = true;
    //                     notchFilterFlag = false;
    //                 });

    // menu->addAction("notchFilter", this, [=]()
    //                 {
    //                     lowPassFilterFlag = false;
    //                     highPassFilterFlag = false;
    //                     notchFilterFlag = true;
    //                 });
    // menu->addAction("no Filter", this, [=]()
    //                 {
    //                     lowPassFilterFlag = false;
    //                     highPassFilterFlag = false;
    //                     notchFilterFlag = false;
    //                 });
    menu->popup(customPlot->mapToGlobal(pos));
}

void HomeGui::showContextMenu_spike(const QPoint &pos)
{

    QMenu *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);

    // 添加菜单项
    menu->addAction("Save image", this, [=]()
    {
        QString fileName = QFileDialog::getSaveFileName(this, "Save image", "", "PNG (*.png);;JPG (*.jpg);;PDF (*.pdf)");
        if (!fileName.isEmpty())
        {
            if (fileName.endsWith(".png"))
                customPlot_spike->savePng(fileName);
            else if (fileName.endsWith(".jpg"))
                customPlot_spike->saveJpg(fileName);
            else if (fileName.endsWith(".pdf"))
                customPlot_spike->savePdf(fileName);
        }
    });

    menu->addSeparator();

    menu->addAction("重置视图", this, [=]()
    {
        customPlot_spike->rescaleAxes();
        customPlot_spike->replot();
    });


    menu->addAction("清空数据", this, [=]()
    {
        customPlot_spike->clearGraphs();  // 这会移除所有 graphs 及其数据
        customPlot_spike->replot();  // 刷新显示
        queue_spike.clear();
    });


    menu->popup(customPlot_spike->mapToGlobal(pos));

}

void HomeGui::showContextMenu_impedance(const QPoint &pos)
{

    QMenu *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);

    // 添加菜单项
    menu->addAction("Save image", this, [=]()
                    {
                        QString fileName = QFileDialog::getSaveFileName(this, "Save image", "", "PNG (*.png);;JPG (*.jpg);;PDF (*.pdf)");
                        if (!fileName.isEmpty())
                        {
                            if (fileName.endsWith(".png"))
                                customPlot_impedance->savePng(fileName);
                            else if (fileName.endsWith(".jpg"))
                                customPlot_impedance->saveJpg(fileName);
                            else if (fileName.endsWith(".pdf"))
                                customPlot_impedance->savePdf(fileName);
                        }
                    });

    menu->addSeparator();

    menu->addAction("Save impedance Data", this, [=]()
                    {
                        // 生成带时间戳的文件名
                        QString fileName = QString("impedance_Data_%1_ch%2.bin")
                                               .arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss"))
                                               .arg(currentChannel);

                        QFile impedancefile(fileName);
                        if (!impedancefile.open(QIODevice::WriteOnly)) {
                            qWarning() << "无法打开文件:" << impedancefile.errorString();
                            return false;
                        }
                        QDataStream out(&impedancefile);
                        // 写入每行数据
                        for (const auto& row : m_buffer) {
                            out << row; // 直接写入整个QVector<double>
                        }
                        out << static_cast<quint32>(impedancevalue);
                        impedancefile.close();

                        QMessageBox mes(this);
                        mes.setText(QString("impedance impedance save successful"));
                        mes.exec();

                    });


    menu->popup(customPlot_impedance->mapToGlobal(pos));
}

void HomeGui::extractThresholdData(const QVector<double>& data, double samplingRate, double threshold) {

    if (data.isEmpty() || samplingRate <= 0) {
        qWarning("Invalid input: data size=%d, samplingRate=%.2f", data.size(), samplingRate);
        return;
    }

    const double samplingIntervalMs = 1000.0 / samplingRate; // 单位: ms
    const int pointsBefore = qBound(0, static_cast<int>(0.4 / samplingIntervalMs), data.size());
    const int pointsAfter = qBound(0, static_cast<int>(1.2 / samplingIntervalMs), data.size());

    for (int i = 0; i < data.size() - 1; ++i) {

        bool crossFlag = false;

        if(threshold>0)
        {
            crossFlag = (data[i] < threshold) && (data[i+1] >= threshold);
        }
        else
        {
            crossFlag = (data[i] > threshold) && (data[i+1] <= threshold);
        }
        if(!crossFlag) continue;

        // 提取阈值交叉点附近的数据段
        const int startIdx = qMax(0, i - pointsBefore);
        const int endIdx = qMin(data.size() - 1, i + pointsAfter);
        QVector<double> segment = data.sliced(startIdx, endIdx - startIdx + 1);

        // 管理队列大小
        if (queue_spike.size() >= maxGraphCount) queue_spike.dequeue();
        queue_spike.enqueue(segment);

        // if (queue_ISI.size() >= maxGraphCount) queue_ISI.dequeue();
        queue_ISI.enqueue(i);

        // beeper->playAsync();
    }

    if (queue_ISI.isEmpty()) {
        qDebug("No threshold crossings detected");
    }
}

QMap<int, int> HomeGui::extractISIData(const QQueue<double>& queue_ISI, double samplingRate)
{

    QMap<int, int> frequencyMap;
    if (queue_ISI.size() < 2) return frequencyMap;

    const double samplingIntervalMs = 1000.0 / samplingRate;
    QVector<double> indices = queue_ISI.toVector();
    std::sort(indices.begin(), indices.end());

    for (int i = 1; i < indices.size(); ++i) {
        const double diffMs = (indices[i] - indices[i-1]) * samplingIntervalMs;
        if (diffMs <= 0) continue;  // 确保时间差为正

        // 四舍五入到整数毫秒
        const int roundedMs = qRound(diffMs);
        frequencyMap[roundedMs]++;
    }

    return frequencyMap;


}

void HomeGui::cleanupThread()
{
    if (m_workerThread) {
        if (m_workerThread->isRunning()) {
            m_workerThread->quit();
            m_workerThread->wait();
        }
        m_workerThread = nullptr;
    }
    m_fileProcessor = nullptr;

}

void HomeGui::closeAutospikeDetection()
{
    if(isSpikeDetection == false)
    {
        isSpikeDetection = true;
        spikeUpdateTimer->stop();
    }


}

void HomeGui::setChannelIndex(int index)
{
    QFuture<void> future = QtConcurrent::run([this, index]() {
        bool status = statusflag;
        if(!statusflag || !Wienerflag){
            stop_clicked();
        }
        qDebug() << "channel_activated2::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");

        if(!startFPGA()) {
            return;
        }

        qDebug() << "channel_activated3::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1())) {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }

        for(int i = 0; i < characteristics.size(); i++) {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("1f393840-1711-5955-86e6-c1b77090e7fe").toLatin1())) {
                characteristic = characteristics[i];
                break;
            }
        }

        QString str2 = QString("%1").arg(index, 2, 16, QLatin1Char('0'));
        QString dataToWrite = "C7E547" + str2;
        SimpleBLE::ByteArray data = SimpleBLE::ByteArray::fromHex(dataToWrite.toStdString());

        writeCharacteristic(service, characteristic, data);

        qDebug() << "channel_activated4::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");

        currentChannel = index;

        if(ui->cbox_singleChannel->isChecked()) {
            qDebug() << "打开单通道采集";
            onsetSingleChannelFlag(currentChannel, true);
            ResetFPGA();
        }

        qDebug() << "channel_activated5::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");

        if(!status) {
            // 确保UI操作在主线程执行

            qDebug() << "channel_activated5::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
            // on_pbtn_start_clicked();
            QMetaObject::invokeMethod(this, "on_pbtn_start_clicked", Qt::QueuedConnection);
        }

        qDebug() << "channel_activated6::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    });

}

void HomeGui::delayedReplot()
{
    customPlot->replot(QCustomPlot::rpQueuedReplot);
}

void HomeGui::syncXAxisRanges(QCPRange newRange)
{
    // 阻塞所有信号以避免循环触发
    customPlot_loaddata->xAxis->blockSignals(true);
    customPlot_Raster_loaddata->xAxis->blockSignals(true);


    // 设置所有X轴的范围
    customPlot_loaddata->xAxis->setRange(newRange);
    customPlot_Raster_loaddata->xAxis->setRange(newRange);


    // 重绘所有图表
    customPlot_loaddata->replot();
    customPlot_Raster_loaddata->replot();


    // 解除信号阻塞
    customPlot_loaddata->xAxis->blockSignals(false);
    customPlot_Raster_loaddata->xAxis->blockSignals(false);


}

QVector<double> HomeGui::generateSequentialData(int maxValue ,double sample) {
    QVector<double> data;
    for (int i = 0; i <= maxValue; ++i) {
        double tmp = static_cast<double>(i) / sample * 1000;
        data.append(tmp);
    }
    return data;
}

/**
 * @brief 向数据数组中添加垂直线段（用于绘制spike事件的竖线）
 * @param xData 存储X坐标数据的QVector
 * @param yData 存储Y坐标数据的QVector
 * @param spikevalues 包含spike事件的数组，非零值表示需要绘制竖线
 * @param yLow 垂直线的底部Y坐标
 * @param yHigh 垂直线的顶部Y坐标
 */
void HomeGui::addSpikeLines(QVector<double>& xData,QVector<double>& yData,QVector<uint8_t> spikevalues,double yLow,double yHigh)
{
    int spikesize = spikevalues.size();
    for (int i = 0; i < spikesize; ++i) {
        if(spikevalues[i] > 0)
        {
            double time = static_cast<double>(i);

            // 添加分隔符 (NaN) 防止线段连接
            xData << std::numeric_limits<double>::quiet_NaN();
            yData << std::numeric_limits<double>::quiet_NaN();

            xData << time << time;  // 相同X坐标
            yData << yLow << yHigh; // 垂直线段

            // 添加分隔符 (NaN) 防止线段连接
            xData << std::numeric_limits<double>::quiet_NaN();
            yData << std::numeric_limits<double>::quiet_NaN();
        }
    }
    // const int spikesize = spikevalues.size();
    // const double nan = std::numeric_limits<double>::quiet_NaN();

    // // 第一步：统计有效 spike 数量，预分配内存
    // int spikeCount = 0;
    // for (int i = 0; i < spikesize; ++i) {
    //     if (spikevalues[i] != 0) ++spikeCount;
    // }

    // // 每个 spike 需要：前分隔 NaN + 两个点 + 后分隔 NaN = 4 个点
    // const int totalNewPoints = spikeCount * 4;
    // const int oldSize = xData.size();

    // // 预留足够空间，避免多次重分配
    // xData.reserve(oldSize + totalNewPoints);
    // yData.reserve(oldSize + totalNewPoints);

    // // 第二步：实际插入数据
    // for (int i = 0; i < spikesize; ++i) {
    //     if (spikevalues[i] != 0) {
    //         const double time = static_cast<double>(i);

    //         // 前分隔符
    //         xData << nan;
    //         yData << nan;

    //         // 垂直线段的两个点
    //         xData << time << time;
    //         yData << yLow << yHigh;

    //         // 后分隔符
    //         xData << nan;
    //         yData << nan;
    //     }
    // }
}

bool hasSpike(const QVector<double>& values) {
    if (values.size() < 3) return false; // 数据太少无法检测

    // 计算差分（绝对值）
    QVector<double> diffs;
    for (int i = 1; i < values.size(); ++i) {
        // qDebug()<<"values[i]"<<values[i];
        // qDebug()<<"values[i-1]"<<values[i-1];
        // qDebug()<<"diffs"<<std::abs(values[i] - values[i - 1]);
        diffs.append(std::abs(values[i] - values[i - 1]));
    }

    // 计算差分的中位数和绝对中位差（MAD）
    QVector<double> sortedDiffs = diffs;
    std::sort(sortedDiffs.begin(), sortedDiffs.end());
    double median = sortedDiffs[sortedDiffs.size() / 2];

    qDebug()<<"median"<<median;
    double end = sortedDiffs[sortedDiffs.size()-1];
    qDebug()<<"end"<<end;

    QVector<double> deviations;
    for (double diff : diffs) {
        deviations.append(std::abs(diff - median));
    }
    std::sort(deviations.begin(), deviations.end());
    double mad = deviations[deviations.size() / 2] * 1.4826; // 换算为标准差估计


    qDebug()<<"mad"<<mad;
    // 设定阈值（例如：3倍MAD）
    double threshold = 3 * mad;

    qDebug()<<"threshold"<<threshold;

    // 检测是否存在超过阈值的差分
    for (double diff : diffs) {
        if (diff > threshold) {
            return true;
        }
    }
    return false;
}

void HomeGui::updatePlot()
{

    values.clear();
    if(CurrentMode != 3)
    {
        // m_buffer =  Memerydata.m_buffer;
        // static double count = 0;
        // for (QVector<double> value: m_buffer) {
        //     values.append(std::move(value));
        //     count += value.size();
        // }

        // 使用引用和移动语义避免不必要的复制
        auto& m_buffer = Memerydata.m_buffer; // 使用引用避免拷贝
        double count = 0;


        // qDebug() << "updatePlot11111::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");


        // 预先分配内存避免多次扩容
        values.reserve(values.size() + m_buffer.size());

        // 使用范围基于的for循环和右值引用
        for (auto& value : m_buffer) { // 注意：这里需要确保m_buffer后续不再使用
            count += value.size();
            values.append(std::move(value)); // 移动而非拷贝
        }

        // qDebug() << "updatePlot22222::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");


        //低通滤波器 (5000Hz截止)
        if(lowPassFilterFlag)
        {
            filter.setSampleRate(samplingRate);
            values = filter.lowPassFilter(values, lowPassFilter);
        }
        else if(highPassFilterFlag)// 高通滤波器 (50Hz截止)
        {
            filter.setSampleRate(samplingRate);
            values = filter.highPassFilter(values, highPassFilter);
        }
        else if(notchFilterFlag)//陷波滤波器 (50Hz，带宽5Hz)
        {
            filter.setSampleRate(samplingRate);
            values = filter.notchFilter(values, notchFilterCenterFreq, notchFilterBW);
        }


        // QVector<QCPGraphData> plotData(count);
        // 生成时间轴数据 (单位: ms)
        QVector<double> timeAxis(count);
        double *data = timeAxis.data();
        for (int i = 0; i < count; i++) {
            data[i] = i * m_step;

        }

        // qDebug() << "updatePlot33333::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");



        customPlot->graph(0)->setData(timeAxis, values,true);



        qDebug() << "updatePlot44444::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");



        ui->label_packetLoss->setText(QString::number(Memerydata.packetloss, 'f')+"%");//更新丢包率

        ui->label_channelIndex->setText(QString("%1").arg(Memerydata.m_currentChannel));//更新当前通道

        auto localValues = this->values;       // 复制必要数据
        auto localSamplingRate = samplingRate; // 基础类型可直接复制
        auto localThreshold = threshold;
        auto localQueue_ISI = queue_ISI;       // 需要确保QVector的隐式共享特性

        extractThresholdData(localValues, localSamplingRate, localThreshold);

        // qDebug() << "updatePlot5555::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
        updatespikePlot();
        // qDebug() << "updatePlot66666::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
        updateISIPlot();

        qDebug() << "updatePlot77777::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");

        // if(queue_ISI.size()>0)
        // {
        //     beeper->playAsync();
        // }

    }

    if(CurrentMode != 2)
    {
        m_spikebuffer =  Memerydata.m_spikebuffer;
        auto localQueue_ISI = queue_ISI;
        int size = static_cast<int>(values.size());
        QVector<uint8_t> spikevalues(size, 0);

        for (int position : localQueue_ISI) {
            if (position < size) {
                int tmp = qRound(position * m_step);
                spikevalues[tmp] = 1;
            }
        }
        QVector<double> xData, yData;
        const double yLow = customPlot->yAxis->range().lower;   // 竖线底部Y值
        const double yHigh = double(yLow+abs(yLow/5));  // 竖线顶部Y值
        addSpikeLines(xData,yData,spikevalues,yLow,yHigh);

        customPlot->graph(2)->setData(xData, yData);

        updateRasterPlot();


    }


    customPlot->replot();

    queue_ISI.clear();
    // queue_spike.clear();
}
// 独立的绘图更新函数
void HomeGui::updateRaster()
{
    QMutexLocker locker(&m_spikeMutex);
    // 安全访问成员数据
    const auto& spikeAllChannel = m_spikeAllChannel;

    locker.unlock(); // 解锁后再进行UI操作

    // 8. 批量设置图形数据（安全版本）
    int numGraphs = customPlot_Raster->graphCount();

    int numChannels = spikeAllChannel.size();
    int n = qMin(numGraphs, numChannels); // 取最小数量避免越界

    // 更新现有图形数据
    for (int i = 0; i < n; ++i) {

        QVector<double> xData, yData;
        const double yLow = i;   // 竖线底部Y值
        const double yHigh = double(2*i+1)/2.0;  // 竖线顶部Y值
        addSpikeLines(xData,yData,spikeAllChannel[i],yLow,yHigh);
        if (!xData.isEmpty()) {
            customPlot_Raster->graph(i)->setData(xData, yData);
            customPlot_Raster->graph(i)->setVisible(true);
            QPen redPen(Qt::blue, 1);
            customPlot_Raster->graph(i)->setPen(redPen);
        } else {
            customPlot_Raster->graph(i)->setVisible(false);
        }
        if(i == currentChannel)
        {
            QPen redPen(Qt::red, 1);
            customPlot_Raster->graph(i)->setPen(redPen);
        }
    }
    // 处理多余图形（可选：清除多余图形的数据）
    for (int i = n; i < numGraphs; ++i) {
        customPlot_Raster->graph(i)->data()->clear();
    }

    // 9. 一次性重绘
    customPlot_Raster->replot(QCustomPlot::rpQueuedReplot);
}

void HomeGui::updateRasterPlot()
{
// 异步任务修改
    spike_ISI_Future = QtConcurrent::run([this]()
    {
    // 1. 线程安全地获取尖峰数据（移动语义避免拷贝）
        QVector<QVector<uint8_t>> localSpikeValues;
        {
            QMutexLocker locker(&m_spikeMutex);
            localSpikeValues = std::move(m_spikebuffer);  // 移动而非复制
            m_spikebuffer.clear();  // 清空原缓冲区
        }

        if (localSpikeValues.empty()) {
            return;
        }

        const int numSpikes = localSpikeValues.size();
        qDebug()<<"numSpikes"<<numSpikes;
        const int numChannels = channelMax; // 实际通道数
        const int totalTimePoints = numSpikes * 8;

        qDebug()<<"totalTimePoints"<<totalTimePoints;

        // 2. 预分配内存（直接使用成员变量避免二次拷贝）
        QVector<QVector<uint8_t>> spikeAllChannel(numChannels);
        QVector<double> spiketimeAxis(totalTimePoints);

        // 预分配通道内存（一次性分配连续内存）
        for (int ch = 0; ch < numChannels; ++ch) {
            spikeAllChannel[ch].resize(totalTimePoints);
        }
        for (int ch = 0; ch < numChannels; ++ch) {
            uint8_t* dest = spikeAllChannel[ch].data();

            for (int spikeIdx = 0; spikeIdx < numSpikes; ++spikeIdx) {
                const QVector<uint8_t>& spikeData = localSpikeValues[spikeIdx];
                const int srcOffset = ch * 8; // 每个通道有8个时间点

                // 复制8个时间点的数据
                std::copy(spikeData.constBegin() + srcOffset,
                          spikeData.constBegin() + srcOffset + 8,
                          dest + spikeIdx * 8);
            }
        }

    // 5. 线程安全更新（移动语义避免拷贝）
    {
        QMutexLocker locker(&m_spikeMutex);
        m_spikeAllChannel = std::move(spikeAllChannel);
    }

    // 6. 请求UI更新
    QMetaObject::invokeMethod(this, [this]() {
        updateRaster();
    }, Qt::QueuedConnection);
});

}

void HomeGui::updatePlot_file()
{
    values.clear();

    queue_ISI.clear();
    queue_spike.clear();

    // 使用引用和移动语义避免不必要的复制
    m_buffer = m_fileProcessor->readRawBufferfile(); // 使用引用避免拷贝
    double count = 0;

    // 预先分配内存避免多次扩容
    values.reserve(values.size() + m_buffer.size());

    // 使用范围基于的for循环和右值引用
    for (auto& value : m_buffer) { // 注意：这里需要确保m_buffer后续不再使用
        count += value.size();
        values.append(std::move(value)); // 移动而非拷贝
    }


    // bool spikeflag = hasSpike(values);
    // qDebug()<<"spikeflag"<<spikeflag;

    // return;


    //低通滤波器 (5000Hz截止)
    if(lowPassFilterFlag)
    {
        values = filter.lowPassFilter(values, lowPassFilter);
    }
    else if(highPassFilterFlag)// 高通滤波器 (50Hz截止)
    {
        values = filter.highPassFilter(values, highPassFilter);
    }
    else if(notchFilterFlag)//陷波滤波器 (50Hz，带宽5Hz)
    {
        values = filter.notchFilter(values, notchFilterCenterFreq, notchFilterBW);
    }

    // 生成时间轴数据 (单位: ms)
    QVector<double> timeAxis(count);
    double *data = timeAxis.data();
    for (int i = 0; i < count; ++i) {
        data[i] = i * m_step;
    }

    customPlot_loaddata->graph(0)->setData(timeAxis, values,true);



    updatespikePlot_file();
    updateISIPlot_file();

    auto localQueue_ISI = queue_ISI;
    int size = static_cast<int>(values.size());
    QVector<uint8_t> spikevalues(size, 0);

    for (int position : localQueue_ISI) {
        if (position < size) {
            int tmp = qRound(position * m_step);
            spikevalues[tmp] = 1;
        }
    }
    QVector<double> xData, yData;
    const double yLow = customPlot_loaddata->yAxis->range().lower;   // 竖线底部Y值
    const double yHigh = double(yLow+abs(yLow/5));  // 竖线顶部Y值
    addSpikeLines(xData,yData,spikevalues,yLow,yHigh);

    customPlot_loaddata->graph(2)->setData(xData, yData);

    customPlot_loaddata->replot();

    m_spikebuffer =  m_fileProcessor->readSpikeBufferfile(); // 使用引用避免拷贝

    qDebug()<<"m_spikebuffe.size()_file"<<m_spikebuffer.size();

    updateRasterPlot_file();


}

void HomeGui::updatespikePlot_file()
{

    queue_ISI.clear();
    queue_spike.clear();

    auto localValues = this->values;       // 复制必要数据
    auto localSamplingRate = samplingRate; // 基础类型可直接复制
    auto localThreshold = thresholdfile;
    auto localQueue_ISI = queue_ISI;       // 需要确保QVector的隐式共享特性

    extractThresholdData(localValues, localSamplingRate, localThreshold);

    static const QList<QColor> colorPalette = {
        QColor(255, 0, 0),    // 红色
        QColor(0, 150, 0),    // 绿色
        QColor(0, 0, 255),    // 蓝色
        QColor(255, 128, 0),  // 橙色
        QColor(128, 0, 128),  // 紫色
        QColor(0, 128, 128)   // 青色
    };

    // 设置最大曲线数量限制
    const int maxGraphs = maxGraphCountfile; // 可根据需要调整此值

    // 1. 限制绘制的曲线数量
    int graphsToDraw = qMin(queue_spike.size(), maxGraphs);
    int startIndex = 0;

    qDebug() << "queue_spike size:" << queue_spike.size() << "Drawing:" << graphsToDraw;

    // 2. 调整图形对象数量
    const int existingGraphs = customPlot_spike_loaddata->graphCount();

    // 添加缺失的图形
    for (int i = existingGraphs; i < graphsToDraw; ++i) {
        customPlot_spike_loaddata->addGraph();
    }

    // 移除多余的图形
    for (int i = existingGraphs - 1; i >= graphsToDraw; --i) {
        customPlot_spike_loaddata->removeGraph(i);
    }

    // 3. 仅绘制最新的几条曲线
    for (int graphIndex = 0; graphIndex < graphsToDraw; ++graphIndex)
    {
        QCPGraph* graph = customPlot_spike_loaddata->graph(graphIndex);

        // 获取对应的数据索引（从startIndex开始的最新数据）
        int dataIndex = startIndex + graphIndex;
        const QVector<double>& spikeData = queue_spike.at(dataIndex);

        // 4. 使用颜色循环避免单一颜色
        const QColor& color = colorPalette.at(graphIndex % colorPalette.size());
        graph->setPen(QPen(color));

        // 5. 避免重复生成相同X轴数据
        const int dataSize = spikeData.size();
        if (!xAxisCache.contains(dataSize)) {
            xAxisCache[dataSize] = generateSequentialData(dataSize, samplingRate);
        }

        graph->setData(xAxisCache[dataSize], spikeData);
    }

    // 6. 优化坐标轴范围调整
    // customPlot_spike->xAxis->rescale();
    // customPlot_spike->yAxis->rescale(true);  // 仅扩展范围

    // 7. 批量更新代替多次单独更新
    QCustomPlot::RefreshPriority refreshPriority =
        (graphsToDraw > 50) ? QCustomPlot::rpQueuedReplot : QCustomPlot::rpImmediateRefresh;

    customPlot_spike_loaddata->replot(refreshPriority);

}

void HomeGui::updateISIPlot_file()
{

    QMap<int, int> temI_SIS = extractISIData(queue_ISI,samplingRate);

    QVector<double> ticks;
    QVector<QString> labels;
    QVector<double> fossilData;
    for (auto it = temI_SIS.begin(); it != temI_SIS.end(); ++it) {
        ticks.append(it.key());
        fossilData.append(it.value()); // 只存储出现次数
    }
    fossil_file->setData(ticks, fossilData);
    customPlot_ISI_loaddata->yAxis->rescale();
    customPlot_ISI_loaddata->replot();
}

void HomeGui::updateRaster_file()
{
    QMutexLocker locker(&m_spikeMutex);
    // 安全访问成员数据
    const auto& spikeAllChannel = m_spikeAllChannel;

    locker.unlock(); // 解锁后再进行UI操作

    // 8. 批量设置图形数据（安全版本）
    int numGraphs = customPlot_Raster_loaddata->graphCount();

    int numChannels = spikeAllChannel.size();
    int n = qMin(numGraphs, numChannels); // 取最小数量避免越界

    // 更新现有图形数据
    for (int i = 0; i < n; ++i) {

        QVector<double> xData, yData;
        const double yLow = i;   // 竖线底部Y值
        const double yHigh = double(2*i+1)/2.0;  // 竖线顶部Y值
        addSpikeLines(xData,yData,spikeAllChannel[i],yLow,yHigh);
        QPen bluePen(Qt::blue, 1);
        customPlot_Raster_loaddata->graph(i)->setPen(bluePen);
        if (!xData.isEmpty()) {
            customPlot_Raster_loaddata->graph(i)->setData(xData, yData);
            customPlot_Raster_loaddata->graph(i)->setVisible(true);

        } else {
            customPlot_Raster_loaddata->graph(i)->setVisible(false);
        }
        if(i == filecurrentChannel)
        {
            // qDebug()<<"SpikeLinesfilecurrentChannel"<<i;
            QPen redPen(Qt::red, 1);
            customPlot_Raster_loaddata->graph(i)->setPen(redPen);
        }

    }

    // 处理多余图形（可选：清除多余图形的数据）
    for (int i = n; i < numGraphs; ++i) {
        customPlot_Raster_loaddata->graph(i)->data()->clear();
    }
    // 9. 一次性重绘
    customPlot_Raster_loaddata->replot(QCustomPlot::rpQueuedReplot);

}

void HomeGui::updateRasterPlot_file()
{
    // 异步任务修改
    spike_ISI_Future = QtConcurrent::run([this](){
        // 1. 线程安全地获取尖峰数据（移动语义避免拷贝）
        QVector<QVector<uint8_t>> localSpikeValues;
        {
            QMutexLocker locker(&m_spikeMutex);
            localSpikeValues = std::move(m_spikebuffer);  // 移动而非复制
            m_spikebuffer.clear();  // 清空原缓冲区
        }

        if (localSpikeValues.empty()) {
            return;
        }

        const int numSpikes = localSpikeValues.size();
        qDebug()<<"numSpikes_file"<<numSpikes;
        const int numChannels = channelMax; // 实际通道数
        const int totalTimePoints = numSpikes * 8;

        qDebug()<<"totalTimePoints_file"<<totalTimePoints;

        // 2. 预分配内存（直接使用成员变量避免二次拷贝）
        QVector<QVector<uint8_t>> spikeAllChannel(numChannels);
        QVector<double> spiketimeAxis(totalTimePoints);

        // 预分配通道内存（一次性分配连续内存）
        for (int ch = 0; ch < numChannels; ++ch) {
            spikeAllChannel[ch].resize(totalTimePoints);
        }

        for (int ch = 0; ch < numChannels; ++ch) {
            uint8_t* dest = spikeAllChannel[ch].data();
            for (int spikeIdx = 0; spikeIdx < numSpikes; ++spikeIdx) {
                const QVector<uint8_t>& spikeData = localSpikeValues[spikeIdx];
                const int srcOffset = ch * 8; // 每个通道有8个时间点

                // 复制8个时间点的数据
                std::copy(spikeData.constBegin() + srcOffset,
                          spikeData.constBegin() + srcOffset + 8,
                          dest + spikeIdx * 8);
            }
        }

        // 5. 线程安全更新（移动语义避免拷贝）
        {
            QMutexLocker locker(&m_spikeMutex);
            m_spikeAllChannel = std::move(spikeAllChannel);
        }
        // 6. 请求UI更新
        QMetaObject::invokeMethod(this, [this]() {
            updateRaster_file();
        }, Qt::QueuedConnection);
    });


}

void HomeGui::updatespikePlot()
{
    static const QList<QColor> colorPalette = {
        QColor(255, 0, 0),    // 红色
        QColor(0, 150, 0),    // 绿色
        QColor(0, 0, 255),    // 蓝色
        QColor(255, 128, 0),  // 橙色
        QColor(128, 0, 128),  // 紫色
        QColor(0, 128, 128)   // 青色
    };

    // 设置最大曲线数量限制
    const int maxGraphs = maxGraphCount; // 可根据需要调整此值

    // 1. 限制绘制的曲线数量
    //int graphsToDraw = qMin(queue_spike.size(), maxGraphs);
    int graphsToDraw = queue_spike.size();
    // int startIndex = 0;

    qDebug() << "queue_spike size:" << queue_spike.size() << "Drawing:" << graphsToDraw;

    // 2. 调整图形对象数量
    const int existingGraphs = customPlot_spike->graphCount();

    // 添加缺失的图形
    for (int i = existingGraphs; i < graphsToDraw; ++i) {
        customPlot_spike->addGraph();
    }

    // 移除多余的图形
    for (int i = existingGraphs - 1; i >= graphsToDraw; --i) {
        customPlot_spike->removeGraph(i);
    }

    // 3. 仅绘制最新的几条曲线
    for (int graphIndex = 0; graphIndex < graphsToDraw; ++graphIndex)
    {
        QCPGraph* graph = customPlot_spike->graph(graphIndex);

        // 获取对应的数据索引（从startIndex开始的最新数据）
        int dataIndex =  graphIndex;
        const QVector<double>& spikeData = queue_spike.at(dataIndex);

        // 4. 使用颜色循环避免单一颜色
        const QColor& color = colorPalette.at(graphIndex % colorPalette.size());
        graph->setPen(QPen(color));

        // 5. 避免重复生成相同X轴数据
        const int dataSize = spikeData.size();
        if (!xAxisCache.contains(dataSize)) {
            xAxisCache[dataSize] = generateSequentialData(dataSize, samplingRate);
        }

        graph->setData(xAxisCache[dataSize], spikeData);
    }

    // 6. 优化坐标轴范围调整
    // customPlot_spike->xAxis->rescale();
    // customPlot_spike->yAxis->rescale(true);  // 仅扩展范围

    // 7. 批量更新代替多次单独更新
    QCustomPlot::RefreshPriority refreshPriority =
        (graphsToDraw > 50) ? QCustomPlot::rpQueuedReplot : QCustomPlot::rpImmediateRefresh;

    customPlot_spike->replot(refreshPriority);
}


void HomeGui::updateISIPlot()
{
    // 1. 清除柱状图数据

    QMap<int, int> temI_SIS = extractISIData(queue_ISI,samplingRate);

    QVector<double> ticks;
    QVector<QString> labels;
    QVector<double> fossilData;
    for (auto it = temI_SIS.begin(); it != temI_SIS.end(); ++it) {
        ticks.append(it.key());
        fossilData.append(it.value()); // 只存储出现次数
    }
    fossil->setData(ticks, fossilData);
    customPlot_ISI->yAxis->rescale();
    customPlot_ISI->replot();

}

void HomeGui::updateDecodingPlot()
{
    wienervalues.clear();
    QVector<double> wienerbufferX = {0};
    QVector<double> wienerbufferY = {0};
    wienervalues =  Memerydata.m_wienerbuffer;
    static double count = 0;
    for (wiener value: wienervalues) {
        wienerbufferX.append(value.wienerX);
        wienerbufferY.append(value.wienerY);
        count ++;
    }

    // 生成时间轴数据 (单位: ms)
    QVector<double> timeAxis(count);
    for (int i = 0; i < count; ++i) {
        timeAxis[i] = static_cast<double>(i)*32;
    }

    customPlot_Decoding->graph(0)->setData(timeAxis, wienerbufferX);

    customPlot_Decoding->graph(1)->setData(timeAxis, wienerbufferY);

    // 自动缩放Y轴
    customPlot_Decoding->yAxis->rescale(true);  // 仅扩展范围
    customPlot_Decoding->replot();

}

void HomeGui::updatespike()
{
    APDetector::DetectionResult spikeResult =  spikeDetector->detect_ap_neo(values,samplingRate,threshold_factor);

    qDebug()<<"spikeResult"<<spikeResult.threshold<<" "<<spikeResult.peaks.size();

    QString Result = QString("当前通道存在spike数据 \n threshold为 %1").arg(spikeResult.threshold);

    if(spikeResult.peaks.size()>0)
    {

        stop_clicked();
        spikeUpdateTimer->stop();
        QMessageBox::information(this, tr("完成"), Result);
    }
    else
    {
        on_pbtn_channeladd_clicked();
    }
    if(currentChannel == 127)
    {
        stop_clicked();
        spikeUpdateTimer->stop();
        QMessageBox::information(this, tr("完成"), QString("未检测到spike数据"));
    }


}

void HomeGui::updateimpedance()
{

    SharedBLEData data = Memerydata.readBLEDataFromSharedMemory();
    ui->label_channelIndex->setText(QString("%1").arg(Memerydata.m_currentChannel));//更新当前通道
    if (!data.isUpdated)
    {
        qDebug()<<"data.isUpdated:"<<data.isUpdated;
        return;
    }

    try {
        m_buffer = Memerydata.m_impedancebuffer;
        if(m_buffer.size()<impedancepacket)
        {
            m_buffer.clear();

            return;
        }

    } catch (const std::exception& e) {
        qWarning() << "写入失败:" << e.what();
    }
    QVector<double> values;
    double count = 0;

    int packetCount = m_buffer.size();
    if(!ui->checkBox_SingleCh->checkState())
    {
        for (int i = 0; i < packetCount; ++i) {
            // 防止 m_buffer 不足 2 个包的边界情况
            if (i >= 0) {
                QVector<double> value = m_buffer[i];
                values.append(value);
                count += value.size();
            }
        }
    }
    else
    {
        for (QVector<double> value: m_buffer) {
            values.append(value);
            count += value.size();
        }

    }
    qDebug()<<"count--------------"<<count;
    // for (double val : values) {
    //     qDebug() << val;
    // }
    static double time = 0;
    const double totalTime = count / samplingRate; // 总时间

    // 生成时间轴数据 (单位: ms)
    QVector<double> timeAxis(count);
    for (int i = 0; i < count; ++i) {
        timeAxis[i] = static_cast<double>(i) / samplingRate * 1000;
    }

    // 带通滤波 (阻抗测试用)
    // 等价于 MATLAB: [b,a]=butter(4,[f1 f2]/(Fs/2),'bandpass'); data_filt=filtfilt(b,a,data);
    if (impedanceBandpassFlag) {
        filter.setSampleRate(samplingRate);
        values = filter.butterworthBandpass(values, impedanceLowCut, impedanceHighCut, 4);
    }

    //customPlot_impedance
    impedancevalue = Memerydata.Calculateimpedance(values);
    if(Memerydata.m_currentChannel == currentChannel)
    {
        // qDebug()<<"--------------Calculateimpedance--------------:"<<impedancevalue;
        impedancecoordText->setText("impedanceValue:"+QString::number(impedancevalue)+"Ω");
        if (dataImpedanceFile.isOpen()) {
            QString impedancestr = QString("%1,%2\n").arg(Memerydata.m_currentChannel).arg(impedancevalue);
            dataImpedanceFile.write(impedancestr.toUtf8()); // 直接写入原始二进制数据
            dataImpedanceFile.flush(); // 确保数据及时写入磁盘
        }
        customPlot_impedance->graph(0)->setData(timeAxis, values);
        customPlot_impedance->replot();

    }

    // 自动缩放Y轴
    // customPlot_impedance->rescaleAxes(); // 自动调整轴范围以适应所有数据

    if(ui->checkBox_SingleCh->checkState())
    {
        // on_pBtn_stopImpedance_clicked();
        return;
    }

    Memerydata.m_impedancebuffer.clear();
    // on_pbtn_impedance_clicked();
    on_pbtn_channeladd_clicked();
    if(Memerydata.m_currentChannel == channelMax-1)
    {

        on_pBtn_stopImpedance_clicked();
    }
}

void HomeGui::upStatus()
{

    // 1. 从共享内存读取数据
    BLEStatusData data = Memerydata.readBLEStatusDataSharedMemory();
    int precent = 0;
    if (data.BatteryLevel <= 3300) {
        precent =  0;
    }
    else if (data.BatteryLevel >= 4000)
    {
       precent =  100;
    }
    else{
        // 线性换算：(电压 - 3300) / (700) * 100
    precent = static_cast<int>((data.BatteryLevel - 3300) * 100.0 / 700.0 + 0.5); // 四舍五入
    }
    QString label_power = QString::number(data.BatteryLevel)+"mV" + "("+QString::number(precent)+"%)";
    ui->label_power->setText(label_power);
    if(data.ChargeIndicator==1)
    {
        ui->label_chargestatus->setText("charge");
    }
    else
    {
        ui->label_chargestatus->setText("uncharge");
    }
    ui->label_temp->setText(QString::number(data.temprature, 'f', 2)+"℃");
    ui->label_RH->setText(QString::number(data.humidity, 'f', 2)+"%RH");





}

void HomeGui::sendNextChunk()
{
    if (!m_fpgaFile || !m_fpgaFile->isOpen()) {
        QMessageBox::critical(this, tr("错误"), tr("文件未打开"));
        return;
    }
    // 检查是否已完成
    if (m_totalSent >= m_fileSize) {
        finishUpload(true);
        return;
    }

    // 读取数据块 (256字节)
    QByteArray chunk = m_fpgaFile->read(256);
    if (chunk.isEmpty()) {
        finishUpload(false);
        QMessageBox::critical(this, tr("错误"), tr("读取文件失败"));
        return;
    }

    // 发送数据到FPGA
    bool sendSuccess = sendDataToFPGA(chunk);
    if (!sendSuccess) {
        finishUpload(false);
        QMessageBox::critical(this, tr("错误"), tr("发送数据失败"));
        return;
    }

    // 更新进度
    m_totalSent += chunk.size();
    progressBar->setValue(m_totalSent);

    qDebug() << "发送进度:" << (m_totalSent * 100 / m_fileSize) << "%"
             << "已发送:" << m_totalSent << "字节";

    // 0ms后发送下一个块
    m_sendFpgaFileTimer->start(0);

}

void HomeGui::sendOTANextChunk()
{

    if (!m_otaFile || !m_otaFile->isOpen()) {
        QMessageBox::critical(this, tr("错误"), tr("文件未打开"));
        return;
    }
    // 检查是否已完成
    if (m_otatotalSent >= m_otafileSize) {
        finishotaUpload(true);
        return;
    }
    // 读取数据块 (256字节)
    QByteArray chunk = m_otaFile->read(256);
    if (chunk.isEmpty()) {
        finishotaUpload(false);
        QMessageBox::critical(this, tr("错误"), tr("读取文件失败"));
        return;
    }

    // 发送数据到FPGA
    bool sendSuccess = sendsoftToMCU(chunk);
    if (!sendSuccess) {
        finishotaUpload(false);
        QMessageBox::critical(this, tr("错误"), tr("发送数据失败"));
        return;
    }

    // 更新进度
    m_otatotalSent += chunk.size();
    progressBar_ota->setValue(m_otatotalSent);

    qDebug() << "发送进度:" << (m_otatotalSent * 100 / m_otafileSize) << "%"
             << "已发送:" << m_otatotalSent << "字节";

    // 0ms后发送下一个块
    m_sendotaFileTimer->start(20);
}

void HomeGui::finishUpload(bool success)
{
    // 关闭文件
    if (m_fpgaFile) {
        if (m_fpgaFile->isOpen()) {
            m_fpgaFile->close();
        }
        delete m_fpgaFile;
        m_fpgaFile = nullptr;
    }

    // 停止定时器
    if (m_sendFpgaFileTimer->isActive()) {
        m_sendFpgaFileTimer->stop();
    }

    // 更新UI
    if (success) {
        progressBar->setValue(m_fileSize); // 确保100%
        sendStopFPGA();
        QMessageBox::information(this, tr("完成"), tr("文件发送完成"));
    } else {
        QMessageBox::critical(this, tr("错误"), tr("上传中断"));
    }
    progressBar->setVisible(false);

}

void HomeGui::finishotaUpload(bool success)
{

    // 关闭文件
    if (m_otaFile) {
        if (m_otaFile->isOpen()) {
            m_otaFile->close();
        }
        delete m_otaFile;
        m_otaFile = nullptr;
    }

    // 停止定时器
    if (m_sendotaFileTimer->isActive()) {
        m_sendotaFileTimer->stop();
    }

    // 更新UI
    if (success) {
        progressBar_ota->setValue(m_otafileSize); // 确保100%
        // sendStopFPGA();
        QMessageBox::information(this, tr("完成"), tr("文件发送完成"));
    } else {
        QMessageBox::critical(this, tr("错误"), tr("上传中断"));
    }
    progressBar_ota->setVisible(false);
}

void HomeGui::sendVienerFilter(QString data)
{
    // 将单元格文本转换为整数
    QString sendDatapre = data;
    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected())
    {
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;
    }

    if(services.size() == 0 || characteristics.size() == 0){

        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;

    }

    bool start = startFPGA();

    if(!start)
    {
        return;
    }

    for (size_t i = 0; i < services.size(); i++) {
        if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
        {
            service = services[i];
            characteristics = service.characteristics();
            break;
        }
    }
    for(int i =0; i < characteristics.size(); i++)
    {
        if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("1f393840-1711-5955-86e6-c1b77090e7fe").toLatin1()))
        {
            characteristic = characteristics[i];
            break;
        }

    }
    // 将字符串转换为字节数组
    SimpleBLE::ByteArray Vienerdata = SimpleBLE::ByteArray::fromHex(sendDatapre.toStdString());
    writeCharacteristic(service,characteristic,Vienerdata);


}

void HomeGui::upThreshold( QByteArray byteArray)
{
    // QStringList result = {};

    result.clear();

    QString tmp = "";
    for (int i = 0; i < byteArray.size(); i += 2) {
        if (i + 1 < byteArray.size()) {
            // 小端序组合：第一个字节为低位，第二个字节为高位
            quint16 value = (static_cast<quint8>(byteArray[i+1]) << 8) |
                            static_cast<quint8>(byteArray[i]);
            double combined = (static_cast<double>(value) - 32767.0) * 0.195;

            tmp = QString::number(combined);

        } else {
            // 处理奇数长度的最后一个字节
            quint8 value = static_cast<quint8>(byteArray[i]);

            double combined = (static_cast<double>(value) - 32767.0) * 0.195;

            tmp = QString::number(combined);
        }
        result.append(tmp);

    }

    if(result.size()!=128)
    {
        qDebug()<<"底层读取的数据长度异常";
    }

    emit thresholdChanged(result[currentChannel].toDouble());


    byteArrayBuffer.clear();

    // ui->tableWidget->repaint();
}

void HomeGui::SaveWienerParam(QByteArray byteArray)
{
    QString fileName = "wiener_params.bin";
    QFile file(fileName);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qint64 written = file.write(byteArray);
        file.close();
        if (written == byteArray.size()) {
            qDebug() << "参数已成功保存到" << fileName;
            QMessageBox::information(this, tr("成功"), tr("参数已成功保存。"));
        } else {
            qDebug() << "写入文件时出错";
            QMessageBox::warning(this, tr("错误"),tr("写入文件时出错"));
        }
    } else {
        qDebug() << "无法创建文件" << fileName;
        QMessageBox::warning(this, tr("错误"),tr("无法创建文件"));
    }

}

void HomeGui::onwriteMemory(const QByteArray &value)
{
    Memerydata.writeBLEDataToSharedMemory(value);
}

void HomeGui::onMousePress(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
       {

        if (customPlot->xAxis->selectedParts().testFlag(QCPAxis::spAxis))
          customPlot->axisRect()->setRangeDrag(customPlot->xAxis->orientation());
        else if (customPlot->yAxis->selectedParts().testFlag(QCPAxis::spAxis))
          customPlot->axisRect()->setRangeDrag(customPlot->yAxis->orientation());
        else
        {
            customPlot->axisRect()->setRangeDrag(Qt::Horizontal|Qt::Vertical);

              qDebug()<<"start Press::";
             double y = customPlot->yAxis->pixelToCoord(event->pos().y());
             double thresholdY = m_thresholdLine->point1->coords().y();



             double Ax = customPlot->xAxis->pixelToCoord(event->pos().x());
             double rawBx =-9999999;

             double rawAx  = -9999999;
             if( Rawline !=nullptr)
             {
                 rawAx = Rawline->start->coords().x();
             }
             if( RawlineB !=nullptr)
             {
                 rawBx= RawlineB->start->coords().x();
             }


             qDebug()<<"y - thresholdY"<<qAbs(y - thresholdY);


             if (qAbs(y - thresholdY) < 60)
             {
                 m_draggingThreshold = true;
                 m_dragStartY = thresholdY;
                setCursor(Qt::SizeVerCursor); // 设置为上下箭头光标
                 return;
             }
             else if (qAbs(Ax - rawAx) < 50 && Rawline !=nullptr)
             {
                 m_draggingMarkA = true;
                 return;
             }
             else if (qAbs(Ax - rawBx) < 50 && RawlineB !=nullptr)
             {
                 m_draggingMarkB = true;
                 return;
             }
             else
             {
                 m_draggingThreshold = false;
                 m_draggingMarkA = false;
                 m_draggingMarkB = false;


                setCursor(Qt::ArrowCursor);   // 恢复默认箭头光标
             }

        }
       }
       else if (event->button() == Qt::RightButton)
       {
           // 右键菜单代码...

       }

}

void HomeGui::onselectionChanged()
{
    /*
     normally, axis base line, axis tick labels and axis labels are selectable separately, but we want
     the user only to be able to select the axis as a whole, so we tie the selected states of the tick labels
     and the axis base line together. However, the axis label shall be selectable individually.

     The selection state of the left and right axes shall be synchronized as well as the state of the
     bottom and top axes.

     Further, we want to synchronize the selection of the graphs with the selection state of the respective
     legend item belonging to that graph. So the user can select a graph by either clicking on the graph itself
     or on its legend item.
    */

    // make top and bottom axes be selected synchronously, and handle axis and tick labels as one selectable object:
    if (customPlot->xAxis->selectedParts().testFlag(QCPAxis::spAxis) || customPlot->xAxis->selectedParts().testFlag(QCPAxis::spTickLabels) ||
        customPlot->xAxis2->selectedParts().testFlag(QCPAxis::spAxis) || customPlot->xAxis2->selectedParts().testFlag(QCPAxis::spTickLabels))
    {
      customPlot->xAxis2->setSelectedParts(QCPAxis::spAxis|QCPAxis::spTickLabels);
      customPlot->xAxis->setSelectedParts(QCPAxis::spAxis|QCPAxis::spTickLabels);
    }
    // make left and right axes be selected synchronously, and handle axis and tick labels as one selectable object:
    if (customPlot->yAxis->selectedParts().testFlag(QCPAxis::spAxis) || customPlot->yAxis->selectedParts().testFlag(QCPAxis::spTickLabels) ||
        customPlot->yAxis2->selectedParts().testFlag(QCPAxis::spAxis) || customPlot->yAxis2->selectedParts().testFlag(QCPAxis::spTickLabels))
    {
      customPlot->yAxis2->setSelectedParts(QCPAxis::spAxis|QCPAxis::spTickLabels);
      customPlot->yAxis->setSelectedParts(QCPAxis::spAxis|QCPAxis::spTickLabels);
    }

}

void HomeGui::onMouseMove(QMouseEvent *event)
{
        // qDebug()<<"start move::";
        if (m_draggingThreshold)
        {
            double newY = customPlot->yAxis->pixelToCoord(event->pos().y());
            qDebug()<<"newY::"<<newY;
            emit thresholdChanged(newY);
        }
        else if (m_draggingMarkA)
        {
            double newX = customPlot->xAxis->pixelToCoord(event->pos().x());
            qDebug()<<"newx::"<<newX;
            double xMin = customPlot->xAxis->range().lower;
            double xMax = customPlot->xAxis->range().upper;
            newX = qBound(xMin, newX, xMax); // 确保不超出x轴范围

            m_MarkA = newX;

            Rawline->start->setCoords(newX, customPlot->yAxis->range().lower);
            Rawline->end->setCoords(newX, customPlot->yAxis->range().upper);

            line_raster->start->setCoords(newX, customPlot->yAxis->range().lower);
            line_raster->end->setCoords(newX, customPlot->yAxis->range().upper);
            customPlot->replot(QCustomPlot::rpQueuedReplot);
            customPlot_Raster->replot(QCustomPlot::rpQueuedReplot);
        }
        else if (m_draggingMarkB)
        {
            double newX = customPlot->xAxis->pixelToCoord(event->pos().x());
            qDebug()<<"newx::"<<newX;
            double xMin = customPlot->xAxis->range().lower;
            double xMax = customPlot->xAxis->range().upper;
            newX = qBound(xMin, newX, xMax); // 确保不超出x轴范围
            RawlineB->start->setCoords(newX, customPlot->yAxis->range().lower);
            RawlineB->end->setCoords(newX, customPlot->yAxis->range().upper);
            m_MarkB = newX;
            line_rasterB->start->setCoords(newX, customPlot->yAxis->range().lower);
            line_rasterB->end->setCoords(newX, customPlot->yAxis->range().upper);
            customPlot->replot(QCustomPlot::rpQueuedReplot);
            customPlot_Raster->replot(QCustomPlot::rpQueuedReplot);
        }
        else
        {
            // qDebug()<<"no select";
            // customPlot->replot(QCustomPlot::rpQueuedReplot);
        }


}

void HomeGui::onmouseWheel(QWheelEvent *event)
{

    // if an axis is selected, only allow the direction of that axis to be zoomed
    // if no axis is selected, both directions may be zoomed

    // if (customPlot->xAxis->selectedParts().testFlag(QCPAxis::spAxis))
    //   customPlot->axisRect()->setRangeZoom(customPlot->xAxis->orientation());
    // else if (customPlot->yAxis->selectedParts().testFlag(QCPAxis::spAxis))
    //   customPlot->axisRect()->setRangeZoom(customPlot->yAxis->orientation());
    // else
    //   customPlot->axisRect()->setRangeZoom(Qt::Horizontal|Qt::Vertical);

    // Ctrl+滚轮：调整y轴范围
    const double zoomFactor = 1.15; // 更平滑的缩放因子
    double currentRange = customPlot->yAxis->range().upper; // 取正值范围

    // 根据滚轮方向调整范围
    if (event->angleDelta().y() > 0) {
        // 向上滚动：缩小范围（放大波形）
        currentRange /= zoomFactor;
    } else {
        // 向下滚动：扩大范围（缩小波形）
        currentRange *= zoomFactor;
    }
    currentRange = qBound(10.0, currentRange, 7500.0); // 限制在10-1000uV
    customPlot->yAxis->setRange(-currentRange, currentRange);

    if(threshold<-currentRange || threshold>currentRange)
    {
        emit thresholdChanged(0);
    }
    event->accept();

}



void HomeGui::onRastermouseWheel(QWheelEvent *event)
{
    // 获取当前的y轴范围
    QCPRange currentRange = customPlot_Raster->yAxis->range();
    double currentUpper = currentRange.upper; // 当前上限
    const double maxYUpper = channelMax-1; // 你设定的y轴最大值上限
    // 如果缩放后y轴的上限超过了允许的最大值
    if (currentUpper > maxYUpper)
    {
        // 计算新的下限：上限固定为maxYUpper，下限根据原来的范围大小调整
        // 设置新的y轴范围，上限限制为maxYUpper
        customPlot_Raster->yAxis->setRange(QCPRange(0, maxYUpper-0.5));
        // 重新绘制图表
        customPlot_Raster->replot();
    }

}

void HomeGui::onRasterfilemouseWheel(QWheelEvent *event)
{
    // 获取当前的y轴范围
    QCPRange currentRange = customPlot_Raster_loaddata->yAxis->range();
    double currentUpper = currentRange.upper; // 当前上限
    const double maxYUpper = channelMax-1; // 你设定的y轴最大值上限
    // 如果缩放后y轴的上限超过了允许的最大值
    if (currentUpper > maxYUpper)
    {
        // 计算新的下限：上限固定为maxYUpper，下限根据原来的范围大小调整
        // 设置新的y轴范围，上限限制为maxYUpper
        customPlot_Raster_loaddata->yAxis->setRange(QCPRange(0, maxYUpper-0.5));
        // 重新绘制图表
        customPlot_Raster_loaddata->replot();
    }


}

void HomeGui::onMouseRelease(QMouseEvent *event)
{
    Q_UNUSED(event);
    m_draggingThresholdfile = false;
    m_draggingThreshold = false;
    m_draggingMarkA = false;
    m_draggingMarkB = false;


    // 显式启动范围拖动
    customPlot_loaddata->setInteraction(QCP::iRangeDrag, true);
    setCursor(Qt::ArrowCursor);   // 恢复默认箭头光标

}

void HomeGui::onMousePressfile(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {

        if (customPlot_loaddata->xAxis->selectedParts().testFlag(QCPAxis::spAxis))
            customPlot_loaddata->axisRect()->setRangeDrag(customPlot_loaddata->xAxis->orientation());
        else if (customPlot_loaddata->yAxis->selectedParts().testFlag(QCPAxis::spAxis))
            customPlot_loaddata->axisRect()->setRangeDrag(customPlot_loaddata->yAxis->orientation());
        else
        {
            customPlot_loaddata->axisRect()->setRangeDrag(Qt::Horizontal|Qt::Vertical);

            double currentRange = customPlot_loaddata->yAxis->range().upper; // 取正值范围

            qDebug()<<"start Press::"<<currentRange;
            double y = customPlot_loaddata->yAxis->pixelToCoord(event->pos().y());
            double thresholdY = m_thresholdLinefile->point1->coords().y();


            qDebug()<<"y - thresholdY"<<qAbs(y - thresholdY);


            if (qAbs(y - thresholdY) < qAbs(currentRange)/10)
            {
                m_draggingThresholdfile = true;
                m_dragStartY = thresholdY;
                setCursor(Qt::SizeVerCursor); // 设置为上下箭头光标
                // 显式禁用范围拖动
                customPlot_loaddata->setInteraction(QCP::iRangeDrag, false);


                return;
            }

            else
            {
                m_draggingThresholdfile = false;
                setCursor(Qt::ArrowCursor);   // 恢复默认箭头光标
                // 显式启动范围拖动
                customPlot_loaddata->setInteraction(QCP::iRangeDrag, true);
            }

        }
    }
    else if (event->button() == Qt::RightButton)
    {
        // 右键菜单代码...

    }

}

void HomeGui::onMouseMovefile(QMouseEvent *event)
{

    double x = customPlot_loaddata->xAxis->pixelToCoord(event->pos().x());
    double y = customPlot_loaddata->yAxis->pixelToCoord(event->pos().y());

    // 更新坐标显示
    coordTextfile->setText(QString("X: %1 ms\nY: %2 uV").arg(x, 0, 'f', 2).arg(y, 0, 'f', 2));

    // 显示十字线
    // crosshairV->point1->setCoords(x, customPlot->yAxis->range().lower);
    // crosshairV->point2->setCoords(x, customPlot->yAxis->range().upper);
    // crosshairH->point1->setCoords(customPlot->xAxis->range().lower, y);
    // crosshairH->point2->setCoords(customPlot->xAxis->range().upper, y);

    // crosshairV->setVisible(true);
    // crosshairH->setVisible(true);
    coordTextfile->setVisible(true);

    // qDebug()<<"start move::";
    if (m_draggingThresholdfile)
    {
        double newY = customPlot_loaddata->yAxis->pixelToCoord(event->pos().y());
        qDebug()<<"newY::"<<newY;
        double yMin = customPlot_loaddata->yAxis->range().lower;
        double yMax = customPlot_loaddata->yAxis->range().upper;
        newY = qBound(yMin, newY, yMax); // 确保不超出Y轴范围
        m_thresholdLinefile->point1->setCoords(customPlot_loaddata->xAxis->range().lower, newY);
        m_thresholdLinefile->point2->setCoords(customPlot_loaddata->xAxis->range().upper, newY);
        m_thresholdLabelfile->setText(QString::number(newY, 'f', 2));
        thresholdfile = newY;

        updatespikePlot_file();

        updateISIPlot_file();
    }
    else
    {
        // qDebug()<<"no select";
        // customPlot->replot(QCustomPlot::rpQueuedReplot);
    }

     customPlot_loaddata->replot(QCustomPlot::rpQueuedReplot);

}

void HomeGui::onthresholdChanged(double newThreshold)
{

   threshold = newThreshold;

   double yMin = customPlot->yAxis->range().lower;
   double yMax = customPlot->yAxis->range().upper;
   threshold = qBound(yMin, threshold, yMax); // 确保不超出Y轴范围
   m_thresholdLine->point1->setCoords(customPlot->xAxis->range().lower, threshold);
   m_thresholdLine->point2->setCoords(customPlot->xAxis->range().upper, threshold);
   m_thresholdLabel->setText(QString::number(threshold, 'f', 2));
   customPlot->replot(QCustomPlot::rpQueuedReplot);

   result[currentChannel] = QString::number(threshold);

   // 填充表格数据
   int index = 0;
   for (int row = 0; row < 8; row++) {
       for (int col = 0; col < 16; col++) {
           // 创建或获取表格项
           QTableWidgetItem *item = ui->tableWidget->item(row, col);
           if (!item) {
               item = new QTableWidgetItem();
               ui->tableWidget->setItem(row, col, item);
           }
           // 设置数值文本
           item->setText("");
           QString  value = result[index++];
           item->setText(value);

           // 设置文本居中
           item->setTextAlignment(Qt::AlignCenter);
       }
   }
   // 调整表格显示
   ui->tableWidget->resizeColumnsToContents();
   ui->tableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

}

void HomeGui::readCharacteristic(SimpleBLE::Service m_service, SimpleBLE::Characteristic m_Ch)
{
    try {
        std::vector<uint8_t> data = connectedPeripheral->read(m_service.uuid(),m_Ch.uuid());
        QMetaObject::invokeMethod(this, [ data]() {
            QString dataStr;
            for (uint8_t byte : data) {
                dataStr += QString("%1 ").arg(byte, 2, 16, QChar('0'));
            }
            qDebug()<<"读取成功: " + dataStr;
        }, Qt::QueuedConnection);
    } catch (const std::exception& e) {
        QMetaObject::invokeMethod(this, [ e]() {
           qDebug()<<"读取失败: " + QString::fromStdString(e.what());
        }, Qt::QueuedConnection);
    }

}

void HomeGui::writeCharacteristic( SimpleBLE::Service m_service, SimpleBLE::Characteristic m_Ch, SimpleBLE::ByteArray data)
{
    // 写入操作在单独线程中执行，避免阻塞UI
    // QTimer::singleShot(500, this,[this, m_service,m_Ch,data]()
    //                    {

    try {
        // connectedPeripheral->write_command(m_service.uuid(),m_Ch.uuid(), data);
        if (m_Ch.can_write_request()) {

            qDebug()<<"正在写入数据: write_request::"+data;
            connectedPeripheral->write_request(m_service.uuid(),m_Ch.uuid(), data);

        } else {
            qDebug()<<"正在写入数据: write_command::"+data;
            connectedPeripheral->write_command(m_service.uuid(),m_Ch.uuid(), data);

        }
        QMetaObject::invokeMethod(this, []() {
            qDebug("写入成功");
        }, Qt::QueuedConnection);
    } catch (const std::exception& e) {
        QMetaObject::invokeMethod(this, [ e]() {
            qDebug()<<"写入失败: " + QString::fromStdString(e.what());
        }, Qt::QueuedConnection);
    }
                       // });

}

void HomeGui::openNotify(SimpleBLE::Service m_service, SimpleBLE::Characteristic m_Ch)
{
    nextflag = false;
    // 如果特征可通知，设置通知回调
    if (m_Ch.can_notify() || m_Ch.can_indicate()) {
        try {
            SimpleBLE::BluetoothUUID chuuid = m_Ch.uuid();
            connectedPeripheral->notify(m_service.uuid(),m_Ch.uuid(), [this,m_Ch,chuuid](std::vector<uint8_t> data) {
                QString dataStr;

                for (uint8_t byte : data) {
                    dataStr += QString("%1").arg(byte, 2, 16, QChar('0'));
                }
                QMetaObject::invokeMethod(this, [this, dataStr,data,chuuid]() {
                    qDebug()<<("收到通知数据: " + dataStr);

                    QByteArray byteArray(reinterpret_cast<const char*>(data.data()), static_cast<int>(data.size()));
                    if(chuuid == SimpleBLE::BluetoothUUID(QString("8a2c6538-4041-5d83-906c-0408bfc7e4f9").toLatin1()))
                    {
                        if(dataStr == "00")
                        {
                            nextflag = true;
                        }
                        else{

                            emit writeMemory(byteArray);
                            // === 新增：数据保存逻辑 ===
                            if (isSavingData && dataFile.isOpen()) {
                                if(dataStr.indexOf("91c6")==-1)
                                {
                                    qDebug()<<("No 91c6 isSavingData:");
                                }
                                else
                                {
                                    dataFile.write(byteArray); // 直接写入原始二进制数据
                                    dataFile.flush(); // 确保数据及时写入磁盘
                                }
                            }

                        }
                    }

                    if( chuuid == SimpleBLE::BluetoothUUID(QString("62957be9-eff6-5424-871a-df61e8ef9653").toLatin1()))
                    {
                        Memerydata.writeBLEStatusDataSharedMemory(byteArray);

                        upStatus();
                    }

                    if( chuuid == SimpleBLE::BluetoothUUID(QString("88925663-d236-4757-a167-4a7d58637b24").toLatin1()))
                    {
                        // qDebug()<<"阈值";
                        if(byteArray.size()==128)
                        {
                            thflag = true;
                            byteArrayBuffer.append(byteArray);
                            qDebug()<<"byteArrayBuffer.size()"<<byteArrayBuffer.size();
                            if(byteArrayBuffer.size() == 256 && currentTableIndex == 1)
                            {
                                upThreshold(byteArrayBuffer);

                            }
                            if(byteArrayBuffer.size() == 512 && currentTableIndex == 2)
                            {
                                SaveWienerParam(byteArrayBuffer);
                            }
                        }
                    }

                }, Qt::QueuedConnection);

            });
            qDebug("已订阅特征通知");
        } catch (const std::exception& e) {
            qDebug()<<("订阅通知失败: " + QString::fromStdString(e.what()));
        }
    }

}

void HomeGui::onScanTimeout()
{
    scanTimer->stop();
    adapter.scan_stop();
    if (ui->listWidget_bledevice->count() > 0) {
         qDebug()<<"扫描完成，找到 " <<QString::number(ui->listWidget_bledevice->count()) + " 个设备";
    } else {
        qDebug("扫描完成，未找到任何设备");
    }

}

void HomeGui::onConnectError()
{
    qDebug()<<"device disconnect";
    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected()) {
        ui->label_Conectstate->setText("device disconnect");
        ui->label_Conectstate->setStyleSheet("QLabel { color : red; }");
    }

    connectTimer->stop();
}

void HomeGui::onsetSingleChannelFlag(int ch,bool flag)
{
    ch  = ch % 64;
    if(flag == true)
    {
        if (connectedPeripheral.has_value() && connectedPeripheral->is_connected()) {
            if(ch>=0&& ch<=7)
            {
                ch = ch % 8;
                quint8 mask = channelToBitmask(ch);

                QString chstr = QString::number(mask, 16).toUpper().rightJustified(2, '0');

                qDebug() << "Channel" << ch << "-> Hex: 0x"
                         << chstr;
                setFilter("0E",chstr);
                setFilter("0F","00");
                setFilter("10","00");
                setFilter("11","00");
                setFilter("12","00");
                setFilter("13","00");
                setFilter("14","00");
                setFilter("15","00");
            }

            if(ch>=8&& ch<=15)
            {
                ch = ch % 8;
                quint8 mask = channelToBitmask(ch);

                QString chstr = QString::number(mask, 16).toUpper().rightJustified(2, '0');

                qDebug() << "Channel" << ch << "-> Hex: 0x"
                         << chstr;
                setFilter("0E","00");
                setFilter("0F",chstr);
                setFilter("10","00");
                setFilter("11","00");
                setFilter("12","00");
                setFilter("13","00");
                setFilter("14","00");
                setFilter("15","00");
            }

            if(ch>=16&& ch<=23)
            {
                ch = ch % 8;
                quint8 mask = channelToBitmask(ch);

                QString chstr = QString::number(mask, 16).toUpper().rightJustified(2, '0');

                qDebug() << "Channel" << ch << "-> Hex: 0x"
                         << chstr;
                setFilter("0E","00");
                setFilter("0F","00");
                setFilter("10",chstr);
                setFilter("11","00");
                setFilter("12","00");
                setFilter("13","00");
                setFilter("14","00");
                setFilter("15","00");
            }

            if(ch>=24&& ch<=31)
            {
                ch = ch % 8;
                quint8 mask = channelToBitmask(ch);

                QString chstr = QString::number(mask, 16).toUpper().rightJustified(2, '0');

                qDebug() << "Channel" << ch << "-> Hex: 0x"
                         << chstr;
                setFilter("0E","00");
                setFilter("0F","00");
                setFilter("10","00");
                setFilter("11",chstr);
                setFilter("12","00");
                setFilter("13","00");
                setFilter("14","00");
                setFilter("15","00");
            }


            if(ch>=32&& ch<=39)
            {
                ch = ch % 8;
                quint8 mask = channelToBitmask(ch);

                QString chstr = QString::number(mask, 16).toUpper().rightJustified(2, '0');

                qDebug() << "Channel" << ch << "-> Hex: 0x"
                         << chstr;
                setFilter("0E","00");
                setFilter("0F","00");
                setFilter("10","00");
                setFilter("11","00");
                setFilter("12",chstr);
                setFilter("13","00");
                setFilter("14","00");
                setFilter("15","00");
            }

            if(ch>=40&& ch<=47)
            {
                ch = ch % 8;
                quint8 mask = channelToBitmask(ch);

                QString chstr = QString::number(mask, 16).toUpper().rightJustified(2, '0');

                qDebug() << "Channel" << ch << "-> Hex: 0x"
                         << chstr;
                setFilter("0E","00");
                setFilter("0F","00");
                setFilter("10","00");
                setFilter("11","00");
                setFilter("12","00");
                setFilter("13",chstr);
                setFilter("14","00");
                setFilter("15","00");
            }

            if(ch>=48&& ch<=55)
            {
                ch = ch % 8;
                quint8 mask = channelToBitmask(ch);

                QString chstr = QString::number(mask, 16).toUpper().rightJustified(2, '0');

                qDebug() << "Channel" << ch << "-> Hex: 0x"
                         << chstr;
                setFilter("0E","00");
                setFilter("0F","00");
                setFilter("10","00");
                setFilter("11","00");
                setFilter("12","00");
                setFilter("13","00");
                setFilter("14",chstr);
                setFilter("15","00");
            }

            if(ch>=56&& ch<=63)
            {
                ch = ch % 8;
                quint8 mask = channelToBitmask(ch);

                QString chstr = QString::number(mask, 16).toUpper().rightJustified(2, '0');

                qDebug() << "Channel" << ch << "-> Hex: 0x"
                         << chstr;
                setFilter("0E","00");
                setFilter("0F","00");
                setFilter("10","00");
                setFilter("11","00");
                setFilter("12","00");
                setFilter("13","00");
                setFilter("14","00");
                setFilter("15",chstr);
            }
        } else {
            ui->label_Conectstate->setText("没有连接的设备...");
            ui->label_Conectstate->setStyleSheet("QLabel { color : red; }");
        }

    }
    else
    {
        if (connectedPeripheral.has_value() && connectedPeripheral->is_connected()) {

            setFilter("0E","FF");
            setFilter("0F","FF");
            setFilter("10","FF");
            setFilter("11","FF");
            setFilter("12","FF");
            setFilter("13","FF");
            setFilter("14","FF");
            setFilter("15","FF");

        } else {
            ui->label_Conectstate->setText("没有连接的设备...");
            ui->label_Conectstate->setStyleSheet("QLabel { color : red; }");
        }

    }


}

void HomeGui::refreshServices()
{
    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected()) {
        qDebug("请先连接到一个设备");
        return;
    }

    qDebug("正在发现服务和特征...");

    // 发现服务和特征操作在单独线程中执行，避免阻塞UI

    connectionFuture = QtConcurrent::run([this]() {
        try {
            connectedPeripheral->connect();
            QThread::msleep(100);
            services = connectedPeripheral->services();

            QMetaObject::invokeMethod(this, [this]() {
                qDebug()<<"发现 " <<QString::number(services.size()) + " 个服务";

                // 显示服务列表
                for (size_t i = 0; i < services.size(); i++) {
                    SimpleBLE::Service service = services[i];
                    QString serviceInfo = "服务 UUID: " + QString::fromStdString(service.uuid());
                    characteristics = service.characteristics();

                    qDebug()<<"该服务包含 " + QString::number(characteristics.size()) + " 个特征";
                    qDebug()<<serviceInfo;

                    for (size_t i = 0; i < characteristics.size(); i++) {
                        SimpleBLE::Characteristic characteristic = characteristics[i];
                        QString charInfo = "特征 UUID: " + QString::fromStdString(characteristic.uuid());

                        // 添加属性信息
                        QString properties;
                        if (characteristic.can_read()) properties += "可读 ";
                        if (characteristic.can_write_request()||characteristic.can_write_command()) properties += "可写 ";
                        if (characteristic.can_notify()) properties += "可通知 ";
                        if (characteristic.can_indicate()) properties += "可指示 ";

                        if (!properties.isEmpty()) {
                            charInfo += " [" + properties + "]";
                        }

                         qDebug()<<"特征 UUID: " + QString::fromStdString(characteristic.uuid());

                    }
                }

                // startFPGA();//打开FPGA

                // ResetFPGA();//复位fpga
            }, Qt::QueuedConnection);
        } catch (const std::exception& e) {
            QMetaObject::invokeMethod(this, [this, e]() {
                qDebug()<<"发现服务失败: " << QString::fromStdString(e.what());
            }, Qt::QueuedConnection);
        }
    });

}

bool HomeGui::sendDataToFPGA(QByteArray byte)
{
    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected())
    {
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return false;

    }
    for (size_t i = 0; i < services.size(); i++) {
        if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("f046097f-a921-431c-a749-81d17f1add88").toLatin1()))
        {
            service = services[i];
            characteristics = service.characteristics();
            break;
        }
    }
    for(int i =0; i < characteristics.size(); i++)
    {
        if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("39ce7243-d128-48f6-8a0b-0d32f948e464").toLatin1()))
        {
            characteristic = characteristics[i];
            break;
        }

    }
    SimpleBLE::ByteArray data(byte.begin(), byte.end());
    writeCharacteristic(service,characteristic,data);


}

bool HomeGui::sendsoftToMCU(QByteArray byte)
{
    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected())
    {
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return false;

    }
    for (size_t i = 0; i < services.size(); i++) {
        // qDebug()<<"services[i].uuid()"<<services[i].uuid();
        if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("8d53dc1d-1db7-4cd3-868b-8a527460aa84").toLatin1()))
        {
            service = services[i];
            characteristics = service.characteristics();
            break;
        }
    }
    for(int i =0; i < characteristics.size(); i++)
    {
        if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("da2e7828-fbce-4e01-ae9e-261174997c48").toLatin1()))
        {
            characteristic = characteristics[i];
            break;
        }
    }
    SimpleBLE::ByteArray data(byte.begin(), byte.end());
    writeCharacteristic(service,characteristic,data);

}

bool HomeGui::sendUpdataFPGA()
{
    for (size_t i = 0; i < services.size(); i++) {
        if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("f046097f-a921-431c-a749-81d17f1add88").toLatin1()))
        {
            service = services[i];
            characteristics = service.characteristics();
            break;
        }
    }
    for(int i =0; i < characteristics.size(); i++)
    {
        if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("c3a02d50-a3d7-4e5d-b8b2-d7b34655023e").toLatin1()))
        {
            characteristic = characteristics[i];
            break;
        }

    }
    QString dataToWrite = "00";
    // 将字符串转换为字节数组
    SimpleBLE::ByteArray data = SimpleBLE::ByteArray::fromHex(dataToWrite.toStdString());
    writeCharacteristic(service,characteristic,data);
    return true;

}

bool HomeGui::sendStopFPGA()
{
    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected())
    {
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return false;
    }
    for (size_t i = 0; i < services.size(); i++) {
        if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("f046097f-a921-431c-a749-81d17f1add88").toLatin1()))
        {
            service = services[i];
            characteristics = service.characteristics();
            break;
        }
    }
    for(int i =0; i < characteristics.size(); i++)
    {
        if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("c3a02d50-a3d7-4e5d-b8b2-d7b34655023e").toLatin1()))
        {
            characteristic = characteristics[i];
            break;
        }

    }
    QString dataToWrite = "01";
    // 将字符串转换为字节数组
    SimpleBLE::ByteArray data = SimpleBLE::ByteArray::fromHex(dataToWrite.toStdString());
    writeCharacteristic(service,characteristic,data);
    return true;

}

bool HomeGui::ResetFPGA()
{
    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected())
    {
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return false;
    }
    //复位fpga
    for (size_t i = 0; i < services.size(); i++) {
        if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
        {
            service = services[i];
            characteristics = service.characteristics();
            break;
        }
    }
    for(int i =0; i < characteristics.size(); i++)
    {
        if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("1f393840-1711-5955-86e6-c1b77090e7fe").toLatin1()))
        {
            characteristic = characteristics[i];
            break;
        }
    }
    QString dataToWrite1 = "C7E50900";//C7E5050DC7E50700C7E50800C7E5050CC7E5073EC7E50800C7E50900

    // 将字符串转换为字节数组
    SimpleBLE::ByteArray data1 = SimpleBLE::ByteArray::fromHex(dataToWrite1.toStdString());
    writeCharacteristic(service,characteristic,data1);

    QThread::msleep(50);

    return true;


}

bool HomeGui::readFPGAData()
{

    for (size_t i = 0; i < services.size(); i++) {
        if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
        {
            service = services[i];
            characteristics = service.characteristics();
            break;
        }
    }
    for(int i =0; i < characteristics.size(); i++)
    {
        if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("1f393840-1711-5955-86e6-c1b77090e7fe").toLatin1()))
        {
            characteristic = characteristics[i];
            break;
        }
    }
    // QString dataToWrite1 = "C7E50900";
    //C7E5050D C7E5077C C7E50800 C7E5050C C7E50710 C7E50800 C7E50900
    QString dataToWrite1 = "C7E5050DC7E5077CC7E50800C7E5050CC7E50710C7E50800C7E50900";
    // 将字符串转换为字节数组
    SimpleBLE::ByteArray data1 = SimpleBLE::ByteArray::fromHex(dataToWrite1.toStdString());
    writeCharacteristic(service,characteristic,data1);

    return true;

}

bool HomeGui::RHDFPGAPowerDown()
{
    for (size_t i = 0; i < services.size(); i++) {
        if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
        {
            service = services[i];
            characteristics = service.characteristics();
            break;
        }
    }
    for(int i =0; i < characteristics.size(); i++)
    {
        if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("1f393840-1711-5955-86e6-c1b77090e7fe").toLatin1()))
        {
            characteristic = characteristics[i];
            break;
        }
    }
    QString dataToWrite1 = "C7E55202";
    // 将字符串转换为字节数组
    SimpleBLE::ByteArray data1 = SimpleBLE::ByteArray::fromHex(dataToWrite1.toStdString());
    writeCharacteristic(service,characteristic,data1);


    QThread::msleep(100);

    return true;

}

bool HomeGui::startFPGA()
{
    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected())
    {
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return false;
    }
    if(services.size() == 0 || characteristics.size() == 0){

        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return false;

    }
    for (size_t i = 0; i < services.size(); i++) {
        if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
        {
            service = services[i];
            characteristics = service.characteristics();
            break;
        }
    }
    for(int i =0; i < characteristics.size(); i++)
    {
        if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("8a2c6538-4041-5d83-906c-0408bfc7e4f9").toLatin1()))
        {
            characteristic = characteristics[i];
            break;
        }

    }

    QString dataToWrite = "02";
    // 将字符串转换为字节数组
    SimpleBLE::ByteArray data = SimpleBLE::ByteArray::fromHex(dataToWrite.toStdString());
    openNotify(service,characteristic);


    writeCharacteristic(service,characteristic,data);

    QElapsedTimer timer;
    timer.start();

    nextflag = false;

    while(timer.elapsed() < 4000) {
        QThread::msleep(10); // 避免CPU占用过高
        QApplication::processEvents();
        // 读取响应特征值
        qDebug()<<"nextflag"<<nextflag;
        if(nextflag)
        {
            QThread::msleep(50); // 避免CPU占用过高
            return true;
        }
    }

    return false;

}




void HomeGui::on_pbtn_start_clicked()
{
    qDebug() << "on_pbtn_start_clicked::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected())
    {
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;
    }
    if(services.size() == 0 || characteristics.size() == 0){

        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;

    }
    // stop_clicked();

    ui->pbtn_start->setEnabled(false);
    ui->pbtn_statusUpdata->setEnabled(false);

    bool start = startFPGA();

    if(start)
    {

        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("8a2c6538-4041-5d83-906c-0408bfc7e4f9").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }

        }
        QString dataToWrite1 = "01"+QString("%1").arg(CurrentMode, 2, 16, QLatin1Char('0')).toUpper();// 将字符串转换为字节数组
        SimpleBLE::ByteArray data1 = SimpleBLE::ByteArray::fromHex(dataToWrite1.toStdString());

         writeCharacteristic(service,characteristic,data1);

         statusflag = false;

         plotUpdateTimer->start(50);
    }
    else
    {
        QMessageBox mes(this);
        mes.setText(QString("start FPGA FAIL"));
        mes.exec();
    }

}

void HomeGui::on_pbtn_stop_clicked()
{
    qDebug() << "on_pbtn_stop_clicked::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    ui->pbtn_start->setEnabled(true);
    ui->pBtn_Decodingstart->setEnabled(true);
    ui->pbtn_statusUpdata->setEnabled(true);
    m_buffer.clear();
    plotUpdateTimer->stop();
    plotspikeUpdateTimer->stop();
    plotISIUpdateTimer->stop();
    plotRasterUpdateTimer->stop();
    plotDecodingUpdateTimer->stop();



    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected())
    {
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;
    }

    if(services.size() == 0 || characteristics.size() == 0){

        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;

    }
    closeAutospikeDetection();

    on_pBtn_stopImpedance_clicked();

    RHDFPGAPowerDown();

    for (size_t i = 0; i < services.size(); i++) {
        if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
        {
            service = services[i];
            characteristics = service.characteristics();
            break;
        }
    }
    for(int i =0; i < characteristics.size(); i++)
    {
        if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("8a2c6538-4041-5d83-906c-0408bfc7e4f9").toLatin1()))
        {
            characteristic = characteristics[i];
            break;
        }

    }

    QString dataToWrite0 = "00";
    // 将字符串转换为字节数组
    SimpleBLE::ByteArray data0 = SimpleBLE::ByteArray::fromHex(dataToWrite0.toStdString());

    writeCharacteristic(service,characteristic,data0);



    QString dataToWrite = "03";
    // 将字符串转换为字节数组
    SimpleBLE::ByteArray data = SimpleBLE::ByteArray::fromHex(dataToWrite.toStdString());

    writeCharacteristic(service,characteristic,data);

    statusflag = true;



}

void HomeGui::stop_clicked()
{
    qDebug() << "stop_clicked::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    ui->pbtn_start->setEnabled(true);
    ui->pbtn_statusUpdata->setEnabled(true);
    ui->pBtn_Decodingstart->setEnabled(true);
    m_buffer.clear();
    plotUpdateTimer->stop();
    plotspikeUpdateTimer->stop();
    plotISIUpdateTimer->stop();
    plotRasterUpdateTimer->stop();

    plotDecodingUpdateTimer->stop();

    if(isSpikeDetection == true)
    {
        spikeUpdateTimer->stop();
    }
    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected())
    {
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;
    }

    if(services.size() == 0 || characteristics.size() == 0){

        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;

    }


    for (size_t i = 0; i < services.size(); i++) {
        if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
        {
            service = services[i];
            characteristics = service.characteristics();
            break;
        }
    }
    for(int i =0; i < characteristics.size(); i++)
    {
        if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("8a2c6538-4041-5d83-906c-0408bfc7e4f9").toLatin1()))
        {
            characteristic = characteristics[i];
            break;
        }

    }

    QString dataToWrite0 = "00";
    // 将字符串转换为字节数组
    SimpleBLE::ByteArray data0 = SimpleBLE::ByteArray::fromHex(dataToWrite0.toStdString());

    writeCharacteristic(service,characteristic,data0);


    QString dataToWrite = "03";
    // 将字符串转换为字节数组
    SimpleBLE::ByteArray data = SimpleBLE::ByteArray::fromHex(dataToWrite.toStdString());

    writeCharacteristic(service,characteristic,data);

    statusflag = true;

    Wienerflag = true;

}

void HomeGui::on_pbtn_impedance_clicked()
{
    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected())
    {
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;
    }
    if(services.size() == 0 || characteristics.size() == 0){

        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;

    }

    closeAutospikeDetection();

    bool status = statusflag;

    if(!status || !Wienerflag){
        stop_clicked();
        QThread::msleep(1000);
    }

    if(!statusflag || !Wienerflag){
        QMessageBox mes(this);
        mes.setText("请先停止信号采集");
        mes.exec();
        return;
    }

    ui->pbtn_impedance->setEnabled(false);

    Memerydata.m_impedancebuffer.clear();

    Memerydata.impedanceflag = true;

    m_buffer.clear();
    SaveimpedancefileName = QString("BLE_impedance_data_%1.txt").arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss"));

    dataImpedanceFile.setFileName(SaveimpedancefileName);

    if (dataImpedanceFile.open(QIODevice::WriteOnly)) {

    } else {
    }

    impedanceFuture = QtConcurrent::run([this]() {

        //打开FPGA
        bool start = startFPGA();
        if(!start)
        {
            return;
        }

        //阻抗测量
        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("1f393840-1711-5955-86e6-c1b77090e7fe").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }
        }
        QString str = QString("%1").arg(dacpower, 2, 16, QLatin1Char('0'));
        QString dataToWrite = "C7E550"+str;

        qDebug()<<"dacpower"<<dataToWrite;

        // 将字符串转换为字节数组
        SimpleBLE::ByteArray data = SimpleBLE::ByteArray::fromHex(dataToWrite.toStdString());
        writeCharacteristic(service,characteristic,data);

        QThread::msleep(200);

        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("8a2c6538-4041-5d83-906c-0408bfc7e4f9").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }

        }
        QString dataToWrite4 = "01";
        // 将字符串转换为字节数组
        SimpleBLE::ByteArray data4 = SimpleBLE::ByteArray::fromHex(dataToWrite4.toStdString());

        writeCharacteristic(service,characteristic,data4);


        // 启动定时器 (主线程操作)
        QMetaObject::invokeMethod(this, [this] {
            if(ui->checkBox_SingleCh->checkState())
            {
                plotimpedanceTimer->start(100);
            }
            else
            {
                plotimpedanceTimer->start(4000);
            }

        });

    });
}


void HomeGui::on_pbtn_statusUpdata_clicked()
{
    //读取状态时停止采集数据等操作
  if(!statusflag || !Wienerflag){
      QMessageBox mes(this);
      mes.setText("请先停止信号采集");
      mes.exec();
      return;

  }
    for (size_t i = 0; i < services.size(); i++) {
        if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("855d2600-bdef-51a9-b626-739b4e5b0cd5").toLatin1()))
        {
            service = services[i];
            characteristics = service.characteristics();
            break;
        }
    }
    for(int i =0; i < characteristics.size(); i++)
    {
        if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("62957be9-eff6-5424-871a-df61e8ef9653").toLatin1()))
        {
            characteristic = characteristics[i];
            break;
        }

    }
    openNotify(service,characteristic);
    readCharacteristic(service,characteristic);

}



void HomeGui::on_pbtn_scanStart_clicked()
{
    qDebug("开始扫描蓝牙设备...");
   ui->listWidget_bledevice->clear();
    peripherals.clear();

    // 设置扫描回调
    adapter.set_callback_on_scan_found([this](SimpleBLE::Peripheral peripheral) {
        {
            peripherals.push_back(peripheral);
            if(QString::fromStdString(peripheral.identifier())!="")
            {
                QString deviceInfo = QString::fromStdString(peripheral.identifier()) +
                                     " (" + QString::fromStdString(peripheral.address()) + ")";
                if (peripheral.rssi() != 0) {
                    deviceInfo += " [RSSI: " + QString::number(peripheral.rssi()) + "]";
                }

                QListWidgetItem* item = new QListWidgetItem(deviceInfo);
                item->setData(Qt::UserRole, QVariant::fromValue(peripherals.size() - 1));
                ui->listWidget_bledevice->addItem(item);
            }

        }
    });

    // 开始扫描
    adapter.scan_start();

    // 设置扫描超时
    scanTimer->start(20000); // 20秒

}

void HomeGui::on_pbtn_sacnStop_clicked()
{
    // bleController::getObject()->stopScanDevices();
    if (scanTimer->isActive()) {
        scanTimer->stop();
    }
    adapter.scan_stop();
    qDebug("扫描已停止");
}

void HomeGui::on_pbtn_connect_clicked()
{

    QList<QListWidgetItem*> selectedItems = ui->listWidget_bledevice->selectedItems();
    if (selectedItems.isEmpty()) {
        ui->label_Conectstate->setText("请先选择一个设备");
        qDebug("请先选择一个设备");
        return;
    }

    int deviceIndex = selectedItems.first()->data(Qt::UserRole).toInt();
    if (deviceIndex >= 0 && deviceIndex < peripherals.size()) {
        qDebug()<<"正在连接到设备: " << QString::fromStdString(peripherals[deviceIndex].identifier());
        connectedPeripheral = peripherals[deviceIndex];

        // 禁用UI防止重复操作
        ui->label_Conectstate->setText("连接中...");
        ui->label_Conectstate->setStyleSheet("QLabel { color : orange; }");

        connectionFuture = QtConcurrent::run([this, deviceIndex]() {
                try {
                    connectedPeripheral->connect();
                    QThread::msleep(100);
                    QMetaObject::invokeMethod(this, [this, deviceIndex]() {
                        refreshServices();
                        QThread::msleep(100);
                        QString str = "成功连接到设备: "+QString::fromStdString(peripherals[deviceIndex].identifier());
                        qDebug()<<str;
                        ui->label_Conectstate->setText(str);
                        ui->label_Conectstate->setStyleSheet("QLabel { color : blue; }");
                        ui->listWidget_bledevice->setSelectionMode(QAbstractItemView::NoSelection);
                        ui->listWidget_bledevice->setStyleSheet("QListWidget { color: gray; }");

                        connectTimer->start(100);
                    }, Qt::QueuedConnection);
                } catch (const std::exception& e) {
                    QMetaObject::invokeMethod(this, [this, e]() {
                        QString str1 = "连接失败";
                        qDebug()<<"连接失败: " << QString::fromStdString(e.what());

                        ui->label_Conectstate->setText(str1);
                        ui->label_Conectstate->setStyleSheet("QLabel { color : red; }");
                        // connectedPeripheral.reset();
                    }, Qt::QueuedConnection);
                }


        });
    }


}

void HomeGui::on_pbtn_disconnect_clicked()
{
    stop_clicked();
    if(!statusflag || !Wienerflag){
        QMessageBox mes(this);
        mes.setText("请先停止信号采集");
        mes.exec();
        return;
    }
    ui->listWidget_bledevice->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->listWidget_bledevice->setStyleSheet("QListWidget { color: black; }");
    if (connectedPeripheral.has_value() && connectedPeripheral->is_connected()) {

        ui->label_Conectstate->setText("正在断开连接...");
        ui->label_Conectstate->setStyleSheet("QLabel { color : black; }");

        connectionFuture = QtConcurrent::run([this]() {
            try {
                connectedPeripheral->disconnect();
                QMetaObject::invokeMethod(this, [this]() {
                    qDebug("已断开连接");
                    ui->label_Conectstate->setText("BLE Device disConnect ");

                }, Qt::QueuedConnection);
            } catch (const std::exception& e) {
                QMetaObject::invokeMethod(this, [this, e]() {
                    qDebug()<<("断开连接失败: " + QString::fromStdString(e.what()));
                    ui->label_Conectstate->setText("断开连接失败 ");
                }, Qt::QueuedConnection);
            }
        });
    } else {
        ui->label_Conectstate->setText("没有连接的设备...");
        ui->label_Conectstate->setStyleSheet("QLabel { color : black; }");
    }



}

void HomeGui::onMaxGraphCountChanged(int value)
{
    maxGraphCount = value;
    queue_spike.clear();
}

void HomeGui::handleProcessingFinished()
{
    // 更新UI状态

    qDebug()<<"handleProcessingFinished";
    if (plotUpdateTimer_file->isActive()) {
        plotUpdateTimer_file->stop();
    }

    // 清理线程
    cleanupThread();

}

void HomeGui::closeEvent(QCloseEvent *event)
{
    // 询问用户是否真的要关闭窗口
    QMessageBox::StandardButton resBtn =
            QMessageBox::question(this, "bleController","quit?", QMessageBox::No | QMessageBox::Yes);

    if (resBtn != QMessageBox::Yes) {
        event->ignore(); // 忽略关闭事件，不关闭窗口
    } else {

        on_pbtn_disconnect_clicked();
        if (connectionFuture.isRunning()|| impedanceFuture.isRunning()||CalculateThresholdFuture.isRunning()) {
            connectionFuture.cancel();
            impedanceFuture.cancel();
            CalculateThresholdFuture.cancel();
        }
        event->accept(); // 接受关闭事件，正常关闭窗口

    }

}
void HomeGui::keyPressEvent(QKeyEvent *event)
{
    // Plus 组合键（放大）
    if(event->key() == Qt::Key_Plus ||((event->key() == Qt::Key_Equal) && (event->modifiers() & Qt::ShiftModifier)))
    {
        if(currentTableIndex == 0)
        {
            on_pbtn_timeadd_clicked();
        }
        else if(currentTableIndex == 2)
        {
            on_tbtn_IncreaseTime_clicked();
        }

    }
    // Minus 组合键（缩小）
    else if( event->key() == Qt::Key_Minus)
    {
        if(currentTableIndex == 0)
        {
            on_pbtn_timeReduce_clicked();
        }
        else if(currentTableIndex == 2)
        {
            on_tbtn_DecreaseTime_clicked();
        }

    }

    // Key_A
    else if( event->key() == Qt::Key_A)
    {
        double time = customPlot->xAxis->range().upper/2;
        time = time - time/2;
        m_MarkA = time;
        addMark(time, Qt::green);
        qDebug() << "Mark A at:" << time;
    }

    // Key_B
    else if( event->key() == Qt::Key_B)
    {
        double time = customPlot->xAxis->range().upper/2;
        time = time + time/2;
        m_MarkB = time;
        addMarkB(time, Qt::red);
        qDebug() << "Mark B at:" << time;
    }
    else {
        // 其他按键处理...
    }
    event->accept();
}

void HomeGui::on_cbox_channel_activated(int index)
{
    qDebug() << "channel_activated1::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected())
    {
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;
    }

    if(services.size() == 0 || characteristics.size() == 0){
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;
    }
    // 使用QTimer延迟显示消息框，避免阻塞UI线程

    if(ui->checkBox_SingleCh->checkState())
    {
        QTimer::singleShot(0, this, [this, index]() {
            if(isSpikeDetection == true)
            {

                QMessageBox *mes = new QMessageBox(this);
                mes->setAttribute(Qt::WA_DeleteOnClose);
                mes->setModal(false);
                mes->setText(QString("通道切换为:%1").arg(index));
                mes->show();
            }

        });
    }



    // 将耗时操作移到工作线程
    QFuture<void> future = QtConcurrent::run([this, index]() {
        bool status = statusflag;
        // if(!statusflag || !Wienerflag){
        //     stop_clicked();
        //     QThread::msleep(500);
        // }
        qDebug() << "channel_activated2::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");

        if(!startFPGA()) {
            return;
        }

        qDebug() << "channel_activated3::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1())) {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }

        for(int i = 0; i < characteristics.size(); i++) {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("1f393840-1711-5955-86e6-c1b77090e7fe").toLatin1())) {
                characteristic = characteristics[i];
                break;
            }
        }

        QString str2 = QString("%1").arg(index, 2, 16, QLatin1Char('0'));
        QString dataToWrite = "C7E547" + str2;
        SimpleBLE::ByteArray data = SimpleBLE::ByteArray::fromHex(dataToWrite.toStdString());

        writeCharacteristic(service, characteristic, data);

        qDebug() << "channel_activated4::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");

        currentChannel = index;

        emit thresholdChanged(result[currentChannel].toDouble());//更新阈值


        if(ui->cbox_singleChannel->isChecked()) {
            qDebug() << "打开单通道采集";
            onsetSingleChannelFlag(currentChannel, true);
            ResetFPGA();
        }

        qDebug() << "channel_activated5::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");

        // if(!status) {
        //     // 确保UI操作在主线程执行

        //     qDebug() << "channel_activated5::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
        //     // on_pbtn_start_clicked();
        //     QMetaObject::invokeMethod(this, "on_pbtn_start_clicked", Qt::QueuedConnection);
        // }

        qDebug() << "channel_activated6::" << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    });
}


void HomeGui::on_pbtn_readthreshold_clicked()
{

    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected())
    {
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;
    }
    if(services.size() == 0 || characteristics.size() == 0){

        QMessageBox mes(this);
        mes.setText("请先连接蓝牙设备");
        mes.exec();
        return;

    }

    closeAutospikeDetection();



    byteArrayBuffer.clear();
    bool status = statusflag;
    if(!statusflag || !Wienerflag){
        stop_clicked();
        // QThread::msleep(1000);
    }
    if(!statusflag){
        QMessageBox mes(this);
        mes.setText("请先停止信号采集");
        mes.exec();
        return;

    }
    // 创建等待对话框
    WaitingDialog *dialog = new WaitingDialog(this);
    dialog->show();

    QFutureWatcher<void> *watcher = new QFutureWatcher<void>;
    connect(watcher, &QFutureWatcher<void>::finished, [=]() {
        dialog->close();
        dialog->deleteLater();
        watcher->deleteLater();
    });


    CalculateThresholdFuture = QtConcurrent::run([this]() {
        if(!startFPGA())
        {
            return;
        }
        //1-64通道阈值读取
        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("1f393840-1711-5955-86e6-c1b77090e7fe").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }
        }
        QString dataToWrite = "C7E54902";
        // 将字符串转换为字节数组
        SimpleBLE::ByteArray data = SimpleBLE::ByteArray::fromHex(dataToWrite.toStdString());
        writeCharacteristic(service,characteristic,data);

        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("88925663-d236-4757-a167-4a7d58637b24").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }

        }
        openNotify(service,characteristic);

        thflag = false;

        QThread::msleep(3000);

        QString dataToWrite2 = "01";
        // 将字符串转换为字节数组
        SimpleBLE::ByteArray data2 = SimpleBLE::ByteArray::fromHex(dataToWrite2.toStdString());
        writeCharacteristic(service,characteristic,data2);


        QElapsedTimer timer;
        timer.start();

        while(timer.elapsed() < 8000) {
            QThread::msleep(10); // 避免CPU占用过高
            QApplication::processEvents();
            // 读取响应特征值
            if(thflag)
            {
                break;
            }
        }

        //65-128通道阈值读取
        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("1f393840-1711-5955-86e6-c1b77090e7fe").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }

        }
        QString dataToWrite3 = "C7E54903";
        // 将字符串转换为字节数组
        SimpleBLE::ByteArray data3 = SimpleBLE::ByteArray::fromHex(dataToWrite3.toStdString());

        writeCharacteristic(service,characteristic,data3);


        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("88925663-d236-4757-a167-4a7d58637b24").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }

        }
        openNotify(service,characteristic);

        thflag = false;

        QThread::msleep(3000);


        QString dataToWrite5 = "01";
        // 将字符串转换为字节数组
        SimpleBLE::ByteArray data5 = SimpleBLE::ByteArray::fromHex(dataToWrite5.toStdString());

        writeCharacteristic(service,characteristic,data5);
        QElapsedTimer timer1;
        timer1.start();
        while(timer1.elapsed() < 8000) {
            QThread::msleep(100); // 避免CPU占用过高
            QApplication::processEvents();
            // 读取响应特征值
            if(thflag)
            {
                qDebug()<<"thflag"<<thflag;
                break;
            }
        }
    });


    watcher->setFuture(CalculateThresholdFuture);

}


void HomeGui::on_pbtn_ConfThreshold_clicked()
{
    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected())
    {
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;
    }

    if(services.size() == 0 || characteristics.size() == 0){

        QMessageBox mes(this);
        mes.setText("请先连接蓝牙设备");
        mes.exec();
        return;

    }

    closeAutospikeDetection();


    bool status = statusflag;
    if(!statusflag || !Wienerflag){
        stop_clicked();
    }
    if (ui->tableWidget->rowCount() != 8 || ui->tableWidget->columnCount() != 16) {
        qWarning() << "Invalid table size. Expected 4x16, got"
                   << ui->tableWidget->rowCount() << "x" << ui->tableWidget->columnCount();

        return;
    }

    WaitingDialog *dialog = new WaitingDialog(this);
    dialog->show();

    QFutureWatcher<void> *watcher = new QFutureWatcher<void>;
    connect(watcher, &QFutureWatcher<void>::finished, [=]() {
        dialog->close();
        dialog->deleteLater();
        watcher->deleteLater();
    });

    CalculateThresholdFuture = QtConcurrent::run([this]() {
        if(!startFPGA())
        {
            return;
        }
        QString sendDatapre64 = "C7E54800";
        QString sendDatabehind64 = "C7E55100";

        double RMSParam = ui->lineEdit_RMSParam->text().toDouble();

        qDebug()<<"RMSParam value::"<<RMSParam;

        for (int row = 0; row < 4; row++) {
            for (int col = 0; col < 16; col++) {
                QTableWidgetItem *item = ui->tableWidget->item(row, col);
                if (!item) {
                    item = new QTableWidgetItem();
                    item->setText("200");
                    ui->tableWidget->setItem(row, col, item);
                }

                bool ok;
                qDebug()<<"item::"<<item->text();
                quint16 value = std::abs(item->text().toDouble(&ok))* RMSParam/0.195+32767;
                qDebug()<<"value::"<<value;

                if (!ok) {
                    qWarning() << "Invalid value at row" << row << "col" << col
                               << ":" << item->text();
                }

                QString ChannelThreshold = "C7E5";// 默认值（作为数据头使用）
                QString hexStrhighByte = "00"; // 默认值（空单元格或错误时使用）
                QString hexStrlowByte = "00"; // 默认值（空单元格或错误时使用）

                // 将16位整数拆分为两个字节（大端序）
                // quint8 highByte = static_cast<quint8>(value >> 8);   // 高位字节
                // quint8 lowByte = static_cast<quint8>(value & 0xFF);  // 低位字节

                 // 将16位整数拆分为两个字节（小端序）
                quint8 highByte = static_cast<quint8>(value & 0xFF);   // 高位字节
                quint8 lowByte = static_cast<quint8>(value >> 8);  // 低位字节

                hexStrhighByte = QString("%1").arg(highByte, 2, 16, QLatin1Char('0')).toUpper();
                hexStrlowByte = QString("%1").arg(lowByte, 2, 16, QLatin1Char('0')).toUpper();
                hexStrhighByte += hexStrlowByte;
                ChannelThreshold += hexStrhighByte;
                qDebug()<<"ChannelThreshold::"<<ChannelThreshold;

                sendDatapre64 = sendDatapre64+ ChannelThreshold;
                // qDebug()<<sendDatapre64;


            }
        }


        for (int row = 4; row < 8; row++) {
            for (int col = 0; col < 16; col++) {
                QTableWidgetItem *item = ui->tableWidget->item(row, col);
                if (!item) {
                    item = new QTableWidgetItem();
                    item->setText("200");
                    ui->tableWidget->setItem(row, col, item);
                }

                // 将单元格文本转换为整数
                // bool ok;
                qDebug()<<"item::"<<item->text();
                // quint16 value = item->text().toUShort(&ok);

                bool ok;

                quint16 value = std::abs(item->text().toDouble(&ok))* RMSParam/0.195+32767;


                qDebug()<<"value::"<<value;

                QString ChannelThreshold = "C7E5";// 默认值（作为数据头使用）
                QString hexStrhighByte = "00"; // 默认值（空单元格或错误时使用）
                QString hexStrlowByte = "00"; // 默认值（空单元格或错误时使用）

                // // 将16位整数拆分为两个字节（大端序）
                // quint8 highByte = static_cast<quint8>(value >> 8);   // 高位字节
                // quint8 lowByte = static_cast<quint8>(value & 0xFF);  // 低位字节

                // 将16位整数拆分为两个字节（小端序）
                quint8 highByte = static_cast<quint8>(value & 0xFF);   // 高位字节
                quint8 lowByte = static_cast<quint8>(value >> 8);  // 低位字节

                hexStrhighByte = QString("%1").arg(highByte, 2, 16, QLatin1Char('0')).toUpper();
                hexStrlowByte = QString("%1").arg(lowByte, 2, 16, QLatin1Char('0')).toUpper();

                qDebug()<<"hexStrhighByte::"<<hexStrhighByte;
                qDebug()<<"hexStrlowByte::"<<hexStrlowByte;
                hexStrhighByte += hexStrlowByte;
                ChannelThreshold += hexStrhighByte;
                qDebug()<<"ChannelThreshold::"<<ChannelThreshold;

                sendDatabehind64 = sendDatabehind64+ ChannelThreshold;
                // qDebug()<<sendDatabehind64;
            }
        }

        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("1f393840-1711-5955-86e6-c1b77090e7fe").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }

        }
        // 将字符串转换为字节数组
        SimpleBLE::ByteArray datapre = SimpleBLE::ByteArray::fromHex(sendDatapre64.toStdString());
        writeCharacteristic(service,characteristic,datapre);
        QThread::msleep(500);


        // 将字符串转换为字节数组
        SimpleBLE::ByteArray databind = SimpleBLE::ByteArray::fromHex(sendDatabehind64.toStdString());
        writeCharacteristic(service,characteristic,databind);

        QThread::msleep(500);

    });

    watcher->setFuture(CalculateThresholdFuture);

}


void HomeGui::on_pBtn_CalculateThreshold_clicked()
{
    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected())
    {
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;
    }
    if(services.size() == 0 || characteristics.size() == 0){

        QMessageBox mes(this);
        mes.setText("请先连接蓝牙设备");
        mes.exec();
        return;

    }

    closeAutospikeDetection();

    byteArrayBuffer.clear();



    if(!statusflag || !Wienerflag){
        stop_clicked();
    }

    // 创建等待对话框
    WaitingDialog *dialog = new WaitingDialog(this);
    dialog->show();

    QFutureWatcher<void> *watcher = new QFutureWatcher<void>;
    connect(watcher, &QFutureWatcher<void>::finished, [=]() {
        dialog->close();
        dialog->deleteLater();
        watcher->deleteLater();
    });

    CalculateThresholdFuture = QtConcurrent::run([this]() {
        if(!startFPGA())
        {
            return;
        }
        //1-64通道阈值计算
        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("1f393840-1711-5955-86e6-c1b77090e7fe").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }
        }
        QString dataToWrite = "C7E54900";
        // 将字符串转换为字节数组
        SimpleBLE::ByteArray data = SimpleBLE::ByteArray::fromHex(dataToWrite.toStdString());
        writeCharacteristic(service,characteristic,data);

        QThread::msleep(5000);

        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("88925663-d236-4757-a167-4a7d58637b24").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }

        }
        openNotify(service,characteristic);

        thflag = false;

        QThread::msleep(200);

        QString dataToWrite1 = "01";
        // 将字符串转换为字节数组
        SimpleBLE::ByteArray data1 = SimpleBLE::ByteArray::fromHex(dataToWrite1.toStdString());

        writeCharacteristic(service,characteristic,data1);


        QElapsedTimer timer;
        timer.start();

        while(timer.elapsed() < 10000) {
            QThread::msleep(100); // 避免CPU占用过高
            QApplication::processEvents();
            // 读取响应特征值
            if(thflag)
            {
                qDebug()<<"thflag"<<thflag;
                break;
            }
        }

        //65-158通道阈值计算
        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("1f393840-1711-5955-86e6-c1b77090e7fe").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }

        }
        QString dataToWrite3 = "C7E54901";
        // 将字符串转换为字节数组
        SimpleBLE::ByteArray data3 = SimpleBLE::ByteArray::fromHex(dataToWrite3.toStdString());

        writeCharacteristic(service,characteristic,data3);

        QThread::msleep(5000);

        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("88925663-d236-4757-a167-4a7d58637b24").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }

        }
        openNotify(service,characteristic);

        thflag = false;

        QThread::msleep(200);

        QString dataToWrite5 = "01";
        // 将字符串转换为字节数组
        SimpleBLE::ByteArray data5 = SimpleBLE::ByteArray::fromHex(dataToWrite5.toStdString());

        writeCharacteristic(service,characteristic,data5);

        QElapsedTimer timer1;
        timer1.start();



        while(timer1.elapsed() < 8000) {
            QThread::msleep(100); // 避免CPU占用过高
            QApplication::processEvents();
            // 读取响应特征值
            if(thflag)
            {
                qDebug()<<"thflag"<<thflag;
                break;
            }
        }
    });


    watcher->setFuture(CalculateThresholdFuture);

}
void HomeGui::on_pBtn_stopImpedance_clicked()
{
    closeAutospikeDetection();

    ui->pbtn_impedance->setEnabled(true);
    plotimpedanceTimer->stop();
    if (dataImpedanceFile.isOpen()) {
        dataImpedanceFile.close();
    }


    Memerydata.impedanceflag = false;
    Memerydata.m_impedancebuffer.clear();

    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected())
    {
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;
    }

    if(services.size() == 0 || characteristics.size() == 0){

        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;

    }

    impedanceFuture = QtConcurrent::run([this]() {

        //阻抗测量关闭
        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("1f393840-1711-5955-86e6-c1b77090e7fe").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }
        }
        QString dataToWrite = "C7E55000";
        // 将字符串转换为字节数组
        SimpleBLE::ByteArray data = SimpleBLE::ByteArray::fromHex(dataToWrite.toStdString());
        writeCharacteristic(service,characteristic,data);


        // QThread::msleep(4000);

        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("8a2c6538-4041-5d83-906c-0408bfc7e4f9").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }

        }
        QString dataToWrite4 = "00";
        // 将字符串转换为字节数组
        SimpleBLE::ByteArray data4 = SimpleBLE::ByteArray::fromHex(dataToWrite4.toStdString());

        writeCharacteristic(service,characteristic,data4);

        ResetFPGA();

        stop_clicked();

    });

}


void HomeGui::on_pbtn_shutdown_clicked()
{
    ui->listWidget_bledevice->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->listWidget_bledevice->setStyleSheet("QListWidget { color: black; }");
    QMessageBox::StandardButton resBtn =
        QMessageBox::question(this, "","Shut Down BLE Device Now?", QMessageBox::No | QMessageBox::Yes);

    if (resBtn != QMessageBox::Yes) {

    } else {

        if (connectedPeripheral.has_value() && connectedPeripheral->is_connected())
        {
            for (size_t i = 0; i < services.size(); i++) {
                if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("855d2600-bdef-51a9-b626-739b4e5b0cd5").toLatin1()))
                {
                    service = services[i];
                    characteristics = service.characteristics();
                    break;
                }
            }
            for(int i =0; i < characteristics.size(); i++)
            {
                if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("1fae4fa8-bb46-54f8-97d9-675d632ae901").toLatin1()))
                {
                    characteristic = characteristics[i];
                    break;
                }

            }
            QString dataToWrite = "01";
            // 将字符串转换为字节数组
            SimpleBLE::ByteArray data = SimpleBLE::ByteArray::fromHex(dataToWrite.toStdString());

            writeCharacteristic(service,characteristic,data);

            ui->label_Conectstate->setText(QString("设备已关机"));

        }
        else
        {
            QMessageBox mes(this);
            mes.setText(QString("device disconnected"));
            mes.exec();
        }
    }


}


void HomeGui::on_pbtn_FPGA_clicked()
{

    // 选择BIN文件
    QString filePath = QFileDialog::getOpenFileName(
        this,
        tr("选择BIN文件"),
        QString(),
        tr("BIN文件 (*.bin);;所有文件 (*.*)")
        );

    if (filePath.isEmpty()) {
        return; // 用户取消选择
    }

    ui->lineEdit_fpga->setText(filePath);

    // 创建文件对象
    m_fpgaFile = new QFile(filePath);
    if (!m_fpgaFile->open(QIODevice::ReadOnly)) {
        QMessageBox::critical(
            this,
            tr("错误"),
            tr("无法打开文件：%1\n错误信息：%2")
                .arg(filePath)
                .arg(m_fpgaFile->errorString())
            );
        delete m_fpgaFile;
        m_fpgaFile = nullptr;
        return;
    }

    // 获取文件大小并初始化进度条
    m_fileSize = m_fpgaFile->size();
    if (m_fileSize <= 0) {
        QMessageBox::warning(this, tr("警告"), tr("所选文件为空"));
        m_fpgaFile->close();
        delete m_fpgaFile;
        m_fpgaFile = nullptr;
        return;
    }

    qDebug() << "文件大小:" << m_fileSize << "字节";

    closeAutospikeDetection();

    // 重置进度条
    m_totalSent = 0;
    progressBar->setRange(0, m_fileSize);
    progressBar->setValue(0);
    progressBar->setVisible(true);

    // 开始清除flash中FPGA程序片区
    sendUpdataFPGA();

    // 3秒后开始发送数据
    m_sendFpgaFileTimer->start(3000);
}


void HomeGui::on_comboBox_mode_activated(int index)
{
    CurrentMode = index +1;
}


void HomeGui::on_pbtn_timeadd_clicked()
{

    double up = customPlot->xAxis->range().upper;

    up = up+200;

    if(up>10000)
    {
        // 设置X轴的范围从0到10000
        up = 10000;
    }
    customPlot->xAxis->setRange(0, up);
    customPlot_Raster->xAxis->setRange(0, up);

    // 如果你需要重新绘制图表以反映这个变化，可以调用：
    // 清除缓冲区
    customPlot->replot();
    customPlot_Raster->replot();

    Memerydata.packet = int(up/8);
    Memerydata.m_buffer.clear();
    Memerydata.m_Rawbuffer.clear();
    Memerydata.m_spikebuffer.clear();
}


void HomeGui::on_pbtn_timeReduce_clicked()
{
        double up = customPlot->xAxis->range().upper;
        up = up-200;

        if(up<100)
        {
            // 设置X轴的范围从0到100
            up = 200;
            customPlot->xAxis->setRange(0, 100);
            customPlot_Raster->xAxis->setRange(0, 100);


        }
        else
        {
            customPlot->xAxis->setRange(0, up);
            customPlot_Raster->xAxis->setRange(0, up);
        }

        // 如果你需要重新绘制图表以反映这个变化，可以调用：
        customPlot->replot();
        customPlot_Raster->replot();

        Memerydata.packet = int(up/8);

        Memerydata.m_buffer.clear();
        Memerydata.m_Rawbuffer.clear();
        Memerydata.m_spikebuffer.clear();


}


void HomeGui::on_ledit_imtime_textChanged(const QString &arg1)
{
    impedanceMaxTime = arg1.toDouble()*1000;

    if(impedanceMaxTime<200)
    {
        // 设置X轴的范围从0到100
        impedanceMaxTime = 200;
        customPlot_impedance->xAxis->setRange(0, 200);

    }
    if(impedanceMaxTime>10000)
    {
        impedanceMaxTime = 10000;
        // 设置X轴的范围从0到10000
        customPlot_impedance->xAxis->setRange(0, 10000);

    }
    else
    {
        customPlot_impedance->xAxis->setRange(0, impedanceMaxTime);
    }

    // 如果你需要重新绘制图表以反映这个变化，可以调用：
    customPlot_impedance->replot();

    m_buffer.clear();
    impedancepacket = int(impedanceMaxTime/8);
    Memerydata.impedancepacket = int(impedanceMaxTime/8);

}


void HomeGui::on_pbtn_viener_clicked()
{
    // 选择BIN文件
    QString filePath = QFileDialog::getOpenFileName(
        this,
        tr("Select Viener Filter"),
        QString(),
        tr("txt文件 (*.txt);;所有文件 (*.*)")
        );

    if (filePath.isEmpty()) {
        return; // 用户取消选择
    }

    ui->lineEdit_Viener->setText(filePath);

    int FilterParacount = 520;


    // 创建文件对象
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "无法打开文件:" << file.errorString();
        return;
    }
    // 3. 使用QTextStream读取文件
    QTextStream in(&file);
    QString data = ""; // 存储数据的容器
    int count = 0;

    // 4. 逐行读取并处理数据
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        line.remove(QRegularExpression("\\s"));//去除空格制表符等
        if (line.isEmpty()) continue; // 跳过空行
        data.append(line);
        // count++;
        // if (count >= FilterParacount) break; // 达到256个数据后停止读取
    }
    qDebug()<<"data"<<data;

    // return;

    // 6. 关闭文件
    file.close();

    // 7. 验证数据数量
    if (data.size() != FilterParacount) {
        qDebug() << "错误: 文件仅包含" << data.size() << "个有效数据（需要256个）";
        return;
    }

    sendVienerFilter(data);

    QMessageBox mes(this);
    mes.setText(QString("Viener Filter Config successful"));
    mes.exec();



}


void HomeGui::on_radioButton_clicked(bool checked)
{
    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected())
    {
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;
    }
    if(services.size() == 0 || characteristics.size() == 0){

        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;

    }

    if(!startFPGA())
    {
        return;
    }

    for (size_t i = 0; i < services.size(); i++) {
        if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
        {
            service = services[i];
            characteristics = service.characteristics();
            break;
        }
    }
    for(int i =0; i < characteristics.size(); i++)
    {
        if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("1f393840-1711-5955-86e6-c1b77090e7fe").toLatin1()))
        {
            characteristic = characteristics[i];
            break;
        }

    }
    QString data ;
    if(checked)
    {
        data =  "C7E55301";
    }
    else
    {
        data =  "C7E55300";
    }
    qDebug()<<"VienerFlagdata:"<<data;
    // 将字符串转换为字节数组
    SimpleBLE::ByteArray VienerFlagdata = SimpleBLE::ByteArray::fromHex(data.toStdString());
    writeCharacteristic(service,characteristic,VienerFlagdata);

}


void HomeGui::on_rbtn_savefile_clicked(bool checked)
{

    closeAutospikeDetection();
    if(checked)
    {
        // 生成带时间戳的文件名
        QString fileName = QString("BLE_Data_%1_mode_%2_ch%3.bin")
                               .arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss"))
                               .arg(CurrentMode)
                               .arg(currentChannel);
        dataFile.setFileName(fileName);

        if (dataFile.open(QIODevice::WriteOnly)) {
            isSavingData = checked;
            qDebug() << "开始保存数据到:" << fileName;
        } else {
            qDebug() << "无法打开文件:" << fileName;
        }
    }
    else
    {

        isSavingData = checked;
        if (dataFile.isOpen()) {
            // 创建数据流流对象，关联到文件
            QDataStream out(&dataFile);
            // 设置数据流版本，确保读写兼容性
            out.setVersion(QDataStream::Qt_5_15);
            // 先写入数据数量，方便读取时使用
            out << 3;
            out << m_MarkA;
            out << m_MarkB;
            out << Memerydata.packetloss;
            dataFile.flush(); // 确保数据及时写入磁盘
            dataFile.close();
            qDebug() << "已停止保存数据";
        }

    }
}

void HomeGui::addMark(double time, QColor color) {

    /**************** 信号图标记 ****************/
    // 创建竖线
    Rawline = new QCPItemLine(customPlot);
    Rawline->start->setType(QCPItemPosition::ptPlotCoords);
    Rawline->end->setType(QCPItemPosition::ptPlotCoords);
    Rawline->start->setCoords(time, customPlot->yAxis->range().lower);
    Rawline->end->setCoords(time, customPlot->yAxis->range().upper);
    Rawline->setPen(QPen(color, 1, Qt::DashLine));

    // 添加文本标签
    Rawlabel= new QCPItemText(customPlot);
    Rawlabel->position->setParentAnchor(Rawline->end);
    Rawlabel->setText("A");
    Rawlabel->setColor(color);
    Rawlabel->setFont(QFont("Arial", 10, QFont::Bold));
    Rawlabel->position->setCoords(-8, 8);  // 向左8像素，向下8像素的偏移

    /**************** raster图标记 ****************/

    // 创建竖线
    line_raster = new QCPItemLine(customPlot_Raster);
    line_raster->start->setType(QCPItemPosition::ptPlotCoords);
    line_raster->end->setType(QCPItemPosition::ptPlotCoords);
    line_raster->start->setCoords(time, customPlot_Raster->yAxis->range().lower);
    line_raster->end->setCoords(time, customPlot_Raster->yAxis->range().upper);
    line_raster->setPen(QPen(color, 1, Qt::DashLine));

    // 刷新显示
    customPlot->replot(QCustomPlot::rpQueuedReplot);
    customPlot_Raster->replot(QCustomPlot::rpQueuedReplot);
}

void HomeGui::addMarkB(double time, QColor color) {

    /**************** 信号图标记 ****************/
    // 创建竖线
    RawlineB = new QCPItemLine(customPlot);
    RawlineB->start->setType(QCPItemPosition::ptPlotCoords);
    RawlineB->end->setType(QCPItemPosition::ptPlotCoords);
    RawlineB->start->setCoords(time, customPlot->yAxis->range().lower);
    RawlineB->end->setCoords(time, customPlot->yAxis->range().upper);
    RawlineB->setPen(QPen(color, 1, Qt::DashLine));

    // 添加文本标签
    RawlabelB= new QCPItemText(customPlot);
    RawlabelB->position->setParentAnchor(RawlineB->end);
    RawlabelB->setText("B");
    RawlabelB->setColor(color);
    RawlabelB->setFont(QFont("Arial", 10, QFont::Bold));
    RawlabelB->position->setCoords(-8, 8);  // 向左8像素，向下8像素的偏移

    /**************** raster图标记 ****************/

    // 创建竖线
    line_rasterB = new QCPItemLine(customPlot_Raster);
    line_rasterB->start->setType(QCPItemPosition::ptPlotCoords);
    line_rasterB->end->setType(QCPItemPosition::ptPlotCoords);
    line_rasterB->start->setCoords(time, customPlot_Raster->yAxis->range().lower);
    line_rasterB->end->setCoords(time, customPlot_Raster->yAxis->range().upper);
    line_rasterB->setPen(QPen(color, 1, Qt::DashLine));

    // 刷新显示
    customPlot->replot(QCustomPlot::rpQueuedReplot);
    customPlot_Raster->replot(QCustomPlot::rpQueuedReplot);
}

void HomeGui::setFilter(QString ch, QString reg)
{
    for (size_t i = 0; i < services.size(); i++) {
        if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
        {
            service = services[i];
            characteristics = service.characteristics();
            break;
        }
    }
    for(int i =0; i < characteristics.size(); i++)
    {
        if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("1f393840-1711-5955-86e6-c1b77090e7fe").toLatin1()))
        {
            characteristic = characteristics[i];
            break;
        }
    }
    QString dataToWrite1 = "C7E505"+ch;
    // 将字符串转换为字节数组
    // SimpleBLE::ByteArray data1 = SimpleBLE::ByteArray::fromHex(dataToWrite1.toStdString());
    // writeCharacteristic(service,characteristic,data1);


    QString dataToWrite2 = "C7E507"+reg;
    // 将字符串转换为字节数组
    // SimpleBLE::ByteArray data2 = SimpleBLE::ByteArray::fromHex(dataToWrite2.toStdString());
    // writeCharacteristic(service,characteristic,data2);

    QString dataToWrite3 = dataToWrite1+dataToWrite2+"C7E50800";
    // 将字符串转换为字节数组
    SimpleBLE::ByteArray data3 = SimpleBLE::ByteArray::fromHex(dataToWrite3.toStdString());
    writeCharacteristic(service,characteristic,data3);

    QThread::msleep(5);



}
/**
*将10进制的字符串转化成16进制的字符串
*返回值必须是2位的字符串。
*/

QString decimalToHexSafe(const QString &decimalStr) {

    // 验证输入是否为有效的十进制数
    bool ok;
    int decimalValue = decimalStr.toInt(&ok);

    QString hexString = "00";

    if (!ok || decimalValue < 0 || decimalValue > 255) {
        return hexString;
    }

    // 转换为两位十六进制字符串
    hexString= QString("%1").arg(decimalValue, 2, 16, QChar('0')).toUpper();
    return hexString;
}


void HomeGui::on_tBtn_FilterConfig_clicked()
{
    QMap<QString, QString> LHPMap {
        {"20 KHz", "08000400"},
        {"15 KHz", "11000800"},
        {"10 KHz", "17000800"},
        {"7.5 KHz", "22002300"},
        {"5 KHz", "33003700"},
        {"3 KHz", "03011301"},
        {"2.5 KHz", "13012501"},
        {"2 KHz", "27014401"},
        {"1.5 KHz", "01022302"},
        {"1 KHz", "46023003"},
        {"750 Hz", "41033604"},
        {"500 Hz", "30054306"},
        {"300 Hz", "06090211"},
        {"250 Hz", "42100513"},
        {"200 Hz", "24130716"},
        {"150 Hz", "44170821"},
        {"100 Hz", "38260531"}
    };

    QMap<QString, QString> FHPMap
    {
        {"500 Hz", "130000"},
        {"300 Hz", "150000"},
        {"250 Hz", "170000"},
        {"200 Hz", "180000"},
        {"150 Hz", "210000"},
        {"100 Hz", "250000"},
        {"75 Hz", "280000"},
        {"50 Hz", "340000"},
        {"30 Hz", "440000"},
        {"25 Hz", "480000"},
        {"20 Hz", "540000"},
        {"15 Hz", "620000"},
        {"10 Hz", "050100"},
        {"7.5 Hz", "180100"},
        {"5.0 Hz", "400100"},
        {"3.0 Hz", "200200"},
        {"2.5 Hz", "420200"},
        {"2.0 Hz", "080300"},
        {"1.5 Hz", "090400"},
        {"1.0 Hz", "440600"},
        {"0.75 Hz", "490900"},
        {"0.50 Hz", "351700"},
        {"0.30 Hz", "014000"},
        {"0.25 Hz", "565400"},
        {"0.10 Hz", "166001"}
    };

    QString LPF = LHPMap[ui->comboBox_LPF_2->currentText()];
    QString HPF = FHPMap[ui->comboBox_HPF->currentText()];

    // qDebug()<<"LPF"<<LPF;
    // qDebug()<<"HPF"<<HPF;


    // QByteArray substring1 = HPF.mid(2, 2).toLatin1();  // "60"
    // QByteArray substring2 = HPF.mid(4, 2).toLatin1();  // "01"

    // // 将字符串转换为对应的数值
    // bool ok1, ok2;
    // int value1 = QString(substring1).toInt(&ok1);  // 60
    // int value2 = QString(substring2).toInt(&ok2);  // 1

    // // 进行位操作：将 value2 左移6位，然后与 value1 进行位或
    // int result = (value2 << 6) | value1;

    // // 将结果转换为十六进制字符串
    // QString substring = QString("%1").arg(result, 2, 16, QChar('0')).toUpper();
    // qDebug()<<"0d"<<substring;

    // QString substring0c = decimalToHexSafe(HPF.mid(0, 2));
    // qDebug()<<"0c"<<substring0c;

    bool status = statusflag;


    closeAutospikeDetection();

    if(!statusflag || !Wienerflag){
        stop_clicked();
    }

    if(!startFPGA())
    {
        return;
    }

    for (int i = 0; i < LPF.length(); i += 2) {
        QString substring = decimalToHexSafe(LPF.mid(i, 2));
        if(i == 0)
        {
            qDebug()<<"08"<<substring;
            setFilter("08",substring);
        }
        if(i == 2)
        {
            qDebug()<<"09"<<substring;
            setFilter("09",substring);
        }
        if(i == 4)
        {
            qDebug()<<"0a"<<substring;
            setFilter("0A",substring);
        }
        if(i == 6)
        {
            qDebug()<<"0b"<<substring;
            setFilter("0B",substring);
        }
    }
    QThread::msleep(50);
    for (int i = 0; i < HPF.length(); i += 2) {
        if(i == 0)
        {
            QString substring = decimalToHexSafe(HPF.mid(i, 2));
            qDebug()<<"0c"<<substring;
            setFilter("0C",substring);
        }
        if(i == 2)
        {

            // 提取后4位 "6001" 中的 "60" 和 "01"
            QByteArray substring1 = HPF.mid(i, 2).toLatin1();  // "60"
            QByteArray substring2 = HPF.mid(i+2, 2).toLatin1();  // "01"

            // 将字符串转换为对应的数值
            bool ok1, ok2;
            int value1 = QString(substring1).toInt(&ok1);  // 60
            int value2 = QString(substring2).toInt(&ok2);  // 1

            // 进行位操作：将 value2 左移6位，然后与 value1 进行位或
            int result = (value2 << 6) | value1;

            // 将结果转换为十六进制字符串
            QString substring = QString("%1").arg(result, 2, 16, QChar('0')).toUpper();
            qDebug()<<"0d"<<substring;
            setFilter("0D",substring);
        }
    }
    // readFPGAData();
    QThread::msleep(50);
    ResetFPGA();

    QMessageBox mes(this);
    mes.setText(QString("Filter Config successful"));
    mes.exec();

    if(!status)
    {
        on_pbtn_start_clicked();
    }
}

quint8 HomeGui::channelToBitmask(int channel) {
    // 确保通道号在有效范围内 (1-8)
    if (channel < 0 || channel > 7) {
        qWarning() << "Invalid channel number:" << channel << "(must be 0-7)";
        return 0x00;
    }

    // 使用位运算生成掩码：1 左移 (通道号) 位
    return static_cast<quint8>(1 << (channel));
}


quint8 HomeGui::channelToBitmask2(int channel) {
    // 确保通道号在有效范围内 (0-7)
    if (channel < 0 || channel > 7) {
        qWarning() << "Invalid channel number:" << channel << "(must be 0-7)";
        return 0x00;
    }
    // 使用位运算生成掩码：1 右移 (通道号) 位
    return static_cast<quint8>( (0x80)>>(channel));
}


void HomeGui::on_cbox_singleChannel_checkStateChanged(const Qt::CheckState &arg1)
{


    bool status = statusflag;


    closeAutospikeDetection();

    if(!statusflag){
        stop_clicked();
    }
    if(arg1 != Qt::Unchecked)
    {

        qDebug()<<"打开单通道采集";
        startFPGA();
        onsetSingleChannelFlag(currentChannel,true);
        ResetFPGA();
    }
    else
    {
        qDebug()<<"关闭单通道采集";
        startFPGA();
        onsetSingleChannelFlag(currentChannel,false);
        ResetFPGA();
    }
    if(!status)
    {
        on_pbtn_start_clicked();
    }

}




void HomeGui::on_pBtn_SavethresholdData_clicked()
{
    // 创建等待对话框
    WaitingDialog *dialog = new WaitingDialog(this);
    dialog->show();

    SavethresholdfileName = QString("Threshold_Data_%1_ch%2.csv")
                           .arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss"))
                           .arg(currentChannel);
    QFile file(SavethresholdfileName);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream stream(&file);


        // 获取表格行列数
        int rowCount = ui->tableWidget->rowCount();
        int colCount = ui->tableWidget->columnCount();

        // 写入数据行
        for (int row = 0; row < rowCount; ++row) {
            QStringList rowData;
            for (int col = 0; col < colCount; ++col) {
                QTableWidgetItem *item = ui->tableWidget->item(row, col);
                if (!item) {
                    qDebug()<<"item:null";

                    return;
                }
                QString text = item->text();
                rowData << text;
            }
            stream << rowData.join(",") << "\n";
        }
        file.close();
    }
    dialog->close();
    dialog->deleteLater();

    QMessageBox mes(this);
    mes.setText(QString("thresholdData save successful"));
    mes.exec();
}


void HomeGui::on_pbtn_soft_clicked()
{
    QString filePath = QFileDialog::getOpenFileName(
        this,
        tr("选择BIN文件"),
        QString(),
        tr("BIN文件 (*.bin);;所有文件 (*.*)")
        );

    if (filePath.isEmpty()) {
        return; // 用户取消选择
    }

    ui->lineEdit_soft->setText(filePath);

    // 创建文件对象
    m_otaFile = new QFile(filePath);
    if (!m_otaFile->open(QIODevice::ReadOnly)) {
        QMessageBox::critical(
            this,
            tr("错误"),
            tr("无法打开文件：%1\n错误信息：%2")
                .arg(filePath)
                .arg(m_otaFile->errorString())
            );
        delete m_otaFile;
        m_otaFile = nullptr;
        return;
    }

    // 获取文件大小并初始化进度条
    m_otafileSize = m_otaFile->size();
    if (m_otafileSize <= 0) {
        QMessageBox::warning(this, tr("警告"), tr("所选文件为空"));
        m_otaFile->close();
        delete m_otaFile;
        m_otaFile = nullptr;
        return;
    }

    qDebug() << "文件大小:" << m_otafileSize << "字节";

    // 重置进度条
    m_otatotalSent = 0;
    progressBar_ota->setRange(0, m_otafileSize);
    progressBar_ota->setValue(0);
    progressBar_ota->setVisible(true);

    m_sendotaFileTimer->start(1000);


}


void HomeGui::on_tbtn_IncreaseTime_clicked()
{

    double currentTime = customPlot_Decoding->xAxis->range().upper;

    currentTime = currentTime+200;

    if(currentTime>20000)
    {
        // 设置X轴的范围从0到20000
        currentTime = 20000;
    }

    customPlot_Decoding->xAxis->setRange(0, currentTime);
    // ui->lineEdit_DecodingTime->setText(QString::number(currentTime));
    // 如果你需要重新绘制图表以反映这个变化，可以调用：
    customPlot_Decoding->replot();

    Memerydata.wienerpacket = int(currentTime/8);
    Memerydata.m_wienerbuffer.clear();

}


void HomeGui::on_tbtn_DecreaseTime_clicked()
{
    double currentTime = customPlot_Decoding->xAxis->range().upper;

    currentTime = currentTime-200;

    if(currentTime<1000)
    {
        // 设置X轴的范围从0到1000
        currentTime = 1000;
    }

    customPlot_Decoding->xAxis->setRange(0, currentTime);
    // ui->lineEdit_DecodingTime->setText(QString::number(currentTime));
    // 如果你需要重新绘制图表以反映这个变化，可以调用：
    customPlot_Decoding->replot();

    Memerydata.wienerpacket = int(currentTime/8);
    Memerydata.m_wienerbuffer.clear();

}


void HomeGui::on_tabWidget_currentChanged(int index)
{
    qDebug()<<"current::"<<index;

    currentTableIndex = index;

    if(index <3 && index >4)
    {
        handleProcessingFinished();
    }
    if(index!=2)
    {
        plotDecodingUpdateTimer->stop();
    }

}


void HomeGui::on_pBtn_Decodingstart_clicked()
{
    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected())
    {
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;
    }
    if(services.size() == 0 || characteristics.size() == 0){

        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;
    }
    ui->pBtn_Decodingstart->setEnabled(false);
    closeAutospikeDetection();

    bool status = statusflag;
    if(!statusflag){
        stop_clicked();
    }
    // statusflag = false;
    bool start = startFPGA();

    if(start)
    {

        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("8a2c6538-4041-5d83-906c-0408bfc7e4f9").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }

        }
        QString dataToWrite1 = "01"+QString("%1").arg(CurrentMode, 2, 16, QLatin1Char('0')).toUpper();// 将字符串转换为字节数组
        SimpleBLE::ByteArray data1 = SimpleBLE::ByteArray::fromHex(dataToWrite1.toStdString());

        writeCharacteristic(service,characteristic,data1);
    }
    Wienerflag = false;
    plotDecodingUpdateTimer->start(50);
}



void HomeGui::on_pbtn_Decodingstop_clicked()
{
    // ui->pBtn_Decodingstart->setEnabled(true);
    stop_clicked();

    if(services.size() == 0 || characteristics.size() == 0){

        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;

    }
    for (size_t i = 0; i < services.size(); i++) {
        if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
        {
            service = services[i];
            characteristics = service.characteristics();
            break;
        }
    }
    for(int i =0; i < characteristics.size(); i++)
    {
        if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("8a2c6538-4041-5d83-906c-0408bfc7e4f9").toLatin1()))
        {
            characteristic = characteristics[i];
            break;
        }

    }

    QString dataToWrite0 = "00";
    // 将字符串转换为字节数组
    SimpleBLE::ByteArray data0 = SimpleBLE::ByteArray::fromHex(dataToWrite0.toStdString());

    writeCharacteristic(service,characteristic,data0);


    QString dataToWrite = "03";
    // 将字符串转换为字节数组
    SimpleBLE::ByteArray data = SimpleBLE::ByteArray::fromHex(dataToWrite.toStdString());

    writeCharacteristic(service,characteristic,data);
    Wienerflag = true;
}


void HomeGui::on_pbtn_channelreduce_clicked()
{

    int channel = ui->cbox_channel->currentIndex();

    channel = channel -1;

    if(channel<0)
    {
        channel = 0;
    }
    qDebug()<<"channel"<<channel;
    ui->cbox_channel->setCurrentIndex(channel);
    // return;

    ui->cbox_channel->activated(channel);
}


void HomeGui::on_pbtn_channeladd_clicked()
{
    int channel = ui->cbox_channel->currentIndex();

    channel = channel  + 1;

    if(channel>channelMax-1)
    {
        channel = 0;
    }
    qDebug()<<"channel"<<channel;
    ui->cbox_channel->setCurrentIndex(channel);
    // return;
    ui->cbox_channel->activated(channel);

}

int extractChannelNumber(const QString& filePath)
{
    QFileInfo fileInfo(filePath);
    QString fileName = fileInfo.fileName(); // 获取文件名

    QRegularExpression regExp("ch(\\d+)"); // 匹配ch后的数字
    QRegularExpressionMatch match = regExp.match(fileName);

    if (match.hasMatch()) {
        return match.captured(1).toInt(); // 返回捕获的数字
    }

    return -1; // 未找到时返回-1
}


void HomeGui::on_pbtn_loadDataFile_clicked()
{
    bool status = statusflag;

    if(!status || !Wienerflag){
        stop_clicked();
    }

    QString fileName = QFileDialog::getOpenFileName(this, "打开BIN文件", "", "BIN文件 (*.bin)");
    if (fileName.isEmpty()) {
        return;
    }
    ui->lineEdit_dataFile->setText(fileName);
    if (fileName.isEmpty() || !QFile::exists(fileName)) {
        QMessageBox::warning(this, "警告", "请先选择有效的文件");
        return;
    }

    filecurrentChannel = extractChannelNumber(fileName);

    qDebug()<<"filecurrentChannel"<<filecurrentChannel;

    if(filecurrentChannel<0)
    {
        return;
    }


    // 创建新的工作线程
    m_workerThread = new QThread();
    m_fileProcessor = new FileProcessor();

    // 将处理器移动到工作线程
    m_fileProcessor->moveToThread(m_workerThread);

    // 连接信号槽
    connect(m_workerThread, &QThread::started, [this, fileName]() {
        m_fileProcessor->processFile(fileName);
    });

    // 启动线程
    m_workerThread->start();
    plotUpdateTimer_file->start(10);
    connect(m_fileProcessor, &FileProcessor::processingFinished, this, &HomeGui::handleProcessingFinished);
    // connect(m_fileProcessor, &FileProcessor::errorOccurred, this, &HomeGui::handleErrorOccurred);

    connect(m_workerThread, &QThread::finished, m_fileProcessor, &QObject::deleteLater);
    connect(m_workerThread, &QThread::finished, m_workerThread, &QObject::deleteLater);

    // 新增：线程结束时停止定时器
    connect(m_workerThread, &QThread::finished, this, [this]() {
        if (plotUpdateTimer_file->isActive()) {
            plotUpdateTimer_file->stop();
        }
    });


}


void HomeGui::on_pBtn_cancel_clicked()
{
    plotUpdateTimer_file->stop();
}


void HomeGui::on_checkBox_LPF_checkStateChanged(const Qt::CheckState &arg1)
{
    // 获取当前复选框状态对应的布尔值
    bool enableLPF = (arg1 == Qt::Checked);
    // 调用低通滤波器控制逻辑
    if (enableLPF) {
        // 启用低通滤波器
        ui->checkBox_HPF->setCheckState(Qt::Unchecked);  // 高通滤波器
        ui->checkBox_NF->setCheckState(Qt::Unchecked);  // 陷波滤波器
        lowPassFilterFlag = true;
        highPassFilterFlag = false;
        notchFilterFlag = false;

    } else {
        // 禁用低通滤波器
        lowPassFilterFlag = false;
    }

    // updatePlot_file();

}


void HomeGui::on_checkBox_HPF_checkStateChanged(const Qt::CheckState &arg1)
{
    // 获取当前复选框状态对应的布尔值
    bool enableHPF = (arg1 == Qt::Checked);
    // 调用高通滤波器控制逻辑
    if (enableHPF) {
        // 启用高通滤波器，关闭其他滤波器
        ui->checkBox_LPF->setCheckState(Qt::Unchecked);  // 低通滤波器
        ui->checkBox_NF->setCheckState(Qt::Unchecked);  // 陷波滤波器
        lowPassFilterFlag = false;
        highPassFilterFlag = true;
        notchFilterFlag = false;

    } else {
        // 禁用高通滤波器
        highPassFilterFlag = false;
    }

}
void HomeGui::on_checkBox_NF_checkStateChanged(const Qt::CheckState &arg1)
{
    // 获取当前复选框状态对应的布尔值
    bool enableNF = (arg1 == Qt::Checked);
    // 调用陷波滤波器控制逻辑
    if (enableNF) {
        // 启用陷波滤波器，关闭其他滤波器
        ui->checkBox_LPF->setCheckState(Qt::Unchecked);  // 低通滤波器
        ui->checkBox_HPF->setCheckState(Qt::Unchecked);  // 高通滤波器
        lowPassFilterFlag = false;
        highPassFilterFlag = false;
        notchFilterFlag = true;

    } else {
        // 禁用陷波滤波器
        notchFilterFlag = false;

    }
}


void HomeGui::on_comboBox_LPF_soft_currentTextChanged(const QString &arg1)
{
    QMap<QString, double> LHPMap {
            {"20 KHz", 20000},
            {"15 KHz", 15000},
            {"10 KHz", 10000},
            {"7.5 KHz", 7500},
            {"5 KHz", 5000},
            {"3 KHz", 3000},
            {"2.5 KHz", 2500},
            {"2 KHz", 2000},
            {"1.5 KHz", 1500},
            {"1 KHz", 1000},
            {"750 Hz", 750},
            {"500 Hz", 500},
            {"300 Hz", 300},
            {"250 Hz",250},
            {"200 Hz", 200},
            {"150 Hz", 150},
            {"100 Hz", 100}
        };


    double LPF = LHPMap[arg1];

    lowPassFilter = LPF;

}


void HomeGui::on_comboBox_HPF_soft_currentTextChanged(const QString &arg1)
{
    QMap<QString, double> FHPMap
        {
            {"500 Hz", 500},
            {"300 Hz", 300},
            {"250 Hz", 250},
            {"200 Hz", 200},
            {"150 Hz", 150},
            {"100 Hz", 150},
            {"75 Hz", 75},
            {"50 Hz", 50},
            {"30 Hz", 30},
            {"25 Hz", 25},
            {"20 Hz", 20},
            {"15 Hz", 15},
            {"10 Hz", 10},
            {"7.5 Hz", 7.5},
            {"5.0 Hz", 5},
            {"3.0 Hz", 3},
            {"2.5 Hz", 2.5}
        };

    double HPF = FHPMap[arg1];
    highPassFilter = HPF;
}


void HomeGui::on_horizontalSlider_valueChanged(int value)
{
    qDebug()<<"Volume"<<value;
    double Volume = value /100.0;
    qDebug()<<"Volume2"<<Volume;
    beeper->setVolume(Volume);
}


void HomeGui::on_pushButton_clicked()
{
    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected())
    {
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;
    }
    if(services.size() == 0 || characteristics.size() == 0){
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;
    }
    if(isSpikeDetection){

        QMessageBox mes(this);
        mes.setText("开始进行spike检测");
        mes.exec();

        isSpikeDetection =false;
        spikeUpdateTimer->start(5000);

    }
    else{
        QMessageBox mes(this);
        mes.setText("停止进行spike检测");
        mes.exec();
        isSpikeDetection =true;
        spikeUpdateTimer->stop();
    }
}


void HomeGui::on_lineEdit_threshold_factor_textChanged(const QString &arg1)
{


    bool ok; // 用于判断转换是否成功

    // 转换为double，第二个参数是输出参数，标识转换是否成功
    double num = arg1.toDouble(&ok);

    if (ok) {
        qDebug() << "转换成功，结果：" << num; // 输出：3.14159
        threshold_factor = num;
    } else {
        qDebug() << "转换失败";
    }



}




void HomeGui::on_pBtn_saveWienerParam_clicked()
{
    if (!connectedPeripheral.has_value() || !connectedPeripheral->is_connected())
    {
        QMessageBox mes(this);
        mes.setText("未连接蓝牙设备");
        mes.exec();
        return;
    }
    if(services.size() == 0 || characteristics.size() == 0){

        QMessageBox mes(this);
        mes.setText("请先连接蓝牙设备");
        mes.exec();
        return;

    }

    closeAutospikeDetection();

    byteArrayBuffer.clear();


    bool status = statusflag;
    if(!statusflag || !Wienerflag){
         stop_clicked();
        // QThread::msleep(1000);
    }
    if(!statusflag){
        QMessageBox mes(this);
        mes.setText("请先停止信号采集");
        mes.exec();
        return;

    }
    // 创建等待对话框
    WaitingDialog *dialog = new WaitingDialog(this);
    dialog->show();

    QFutureWatcher<void> *watcher = new QFutureWatcher<void>;
    connect(watcher, &QFutureWatcher<void>::finished, [=]() {
        dialog->close();
        dialog->deleteLater();
        watcher->deleteLater();
    });

    CalculateThresholdFuture = QtConcurrent::run([this]() {
        if(!startFPGA()) {
            return;
        }

        //1-64通道读取
        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("1f393840-1711-5955-86e6-c1b77090e7fe").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }
        }
        QString dataToWrite = "C7E54904";
        // 将字符串转换为字节数组
        SimpleBLE::ByteArray data = SimpleBLE::ByteArray::fromHex(dataToWrite.toStdString());
        writeCharacteristic(service,characteristic,data);

        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("88925663-d236-4757-a167-4a7d58637b24").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }

        }
        openNotify(service,characteristic);
        thflag = false;

        QThread::msleep(4000);

        QString dataToWrite2 = "01";
        // 将字符串转换为字节数组
        SimpleBLE::ByteArray data2 = SimpleBLE::ByteArray::fromHex(dataToWrite2.toStdString());
        writeCharacteristic(service,characteristic,data2);


        QElapsedTimer timer;
        timer.start();
        while(timer.elapsed() < 8000) {
            QThread::msleep(10); // 避免CPU占用过高
            QApplication::processEvents();
            // 读取响应特征值
            if(thflag)
            {
                break;
            }
        }

        //65-128通道阈值读取
        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("1f393840-1711-5955-86e6-c1b77090e7fe").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }

        }
        QString dataToWrite3 = "C7E54905";
        // 将字符串转换为字节数组
        SimpleBLE::ByteArray data3 = SimpleBLE::ByteArray::fromHex(dataToWrite3.toStdString());

        writeCharacteristic(service,characteristic,data3);


        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("88925663-d236-4757-a167-4a7d58637b24").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }

        }
        openNotify(service,characteristic);
        thflag = false;

        QThread::msleep(4000);


        QString dataToWrite4 = "01";
        // 将字符串转换为字节数组
        SimpleBLE::ByteArray data4 = SimpleBLE::ByteArray::fromHex(dataToWrite4.toStdString());

        writeCharacteristic(service,characteristic,data4);

        QElapsedTimer timer1;
        timer1.start();

        while(timer1.elapsed() < 8000) {
            QThread::msleep(10); // 避免CPU占用过高
            QApplication::processEvents();
            // 读取响应特征值
            if(thflag)
            {
                break;
            }
        }

        //129-192通道读取
        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("1f393840-1711-5955-86e6-c1b77090e7fe").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }
        }
        QString dataToWrite6 = "C7E54906";
        // 将字符串转换为字节数组
        SimpleBLE::ByteArray data6 = SimpleBLE::ByteArray::fromHex(dataToWrite6.toStdString());
        writeCharacteristic(service,characteristic,data6);

        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("88925663-d236-4757-a167-4a7d58637b24").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }

        }
        openNotify(service,characteristic);

        thflag = false;

        QThread::msleep(4000);

        QString dataToWrite7 = "01";
        // 将字符串转换为字节数组
        SimpleBLE::ByteArray data7 = SimpleBLE::ByteArray::fromHex(dataToWrite7.toStdString());
        writeCharacteristic(service,characteristic,data7);


        QElapsedTimer timer2;
        timer2.start();


        while(timer2.elapsed() < 8000) {
            QThread::msleep(10); // 避免CPU占用过高
            QApplication::processEvents();
            // 读取响应特征值
            if(thflag)
            {
                break;
            }
        }

        //193-256通道阈值读取
        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("1f393840-1711-5955-86e6-c1b77090e7fe").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }

        }
        QString dataToWrite8 = "C7E54907";
        // 将字符串转换为字节数组
        SimpleBLE::ByteArray data8 = SimpleBLE::ByteArray::fromHex(dataToWrite8.toStdString());

        writeCharacteristic(service,characteristic,data8);


        for (size_t i = 0; i < services.size(); i++) {
            if(services[i].uuid() == SimpleBLE::BluetoothUUID(QString("230b741d-26cf-4daa-ac6c-802f5de699be").toLatin1()))
            {
                service = services[i];
                characteristics = service.characteristics();
                break;
            }
        }
        for(int i =0; i < characteristics.size(); i++)
        {
            if(characteristics[i].uuid() == SimpleBLE::BluetoothUUID(QString("88925663-d236-4757-a167-4a7d58637b24").toLatin1()))
            {
                characteristic = characteristics[i];
                break;
            }

        }
        openNotify(service,characteristic);

        thflag = false;

        QThread::msleep(4000);


        QString dataToWrite9 = "01";
        // 将字符串转换为字节数组
        SimpleBLE::ByteArray data9 = SimpleBLE::ByteArray::fromHex(dataToWrite9.toStdString());

        writeCharacteristic(service,characteristic,data9);

        QElapsedTimer timer3;
        timer3.start();


        while(timer3.elapsed() < 8000) {
            QThread::msleep(10); // 避免CPU占用过高
            QApplication::processEvents();
            // 读取响应特征值
            if(thflag)
            {
                break;
            }
        }
    });
    watcher->setFuture(CalculateThresholdFuture);

}


void HomeGui::on_pBtn_LoadThreshold_clicked()
{
    QString fileName =  SavethresholdfileName;

    if (fileName.isEmpty())
    {
       fileName = QFileDialog::getOpenFileName(this,
                tr("打开阈值数据文件"), "", tr("CSV文件 (*.csv);;所有文件 (*)"));
        // QMessageBox::warning(this, tr("错误"),tr("无文件"));
        // return; // 用户取消选择
    }

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, tr("错误"),
                             tr("无法打开文件：%1").arg(file.errorString()));
        return;
    }

    QTextStream stream(&file);
    // 建议显式指定UTF-8编码（保存时若未指定则可能为系统编码，可按需调整）
    stream.setEncoding(QStringConverter::Utf8);

    QStringList lines;
    while (!stream.atEnd()) {
        QString line = stream.readLine().trimmed();
        if (!line.isEmpty())
            lines.append(line);
    }
    file.close();

    if (lines.isEmpty()) {
        QMessageBox::information(this, tr("提示"), tr("文件为空，没有数据可加载。"));
        return;
    }

    // 根据第一行确定列数
    int colCount = lines.first().split(',').size();
    int rowCount = lines.size();

    // if(colCount)

    // 调整表格大小
    // ui->tableWidget->clearContents();          // 清除原有数据，保留表头
    // ui->tableWidget->setRowCount(rowCount);
    // ui->tableWidget->setColumnCount(colCount);

    // 填充数据
    for (int row = 0; row < rowCount; ++row) {
        QStringList fields = lines[row].split(',');
        for (int col = 0; col < fields.size() && col < colCount; ++col) {
            QTableWidgetItem *item = new QTableWidgetItem(fields[col]);
            ui->tableWidget->setItem(row, col, item);
        }
    }

    QMessageBox::information(this, tr("成功"), tr("数据加载完成。"));

}


void HomeGui::on_cb_dacpower_activated(int index)
{
    double dacpower_raw[] = {0.36125,3.6125,36.125};
    double dacpower_ui[] = {1,3,7};
    Memerydata.dacpower = dacpower_raw[index];
    dacpower = dacpower_ui[index];


    QTimer::singleShot(0, this, [this]() {
        QMessageBox *mes = new QMessageBox(this);
        mes->setAttribute(Qt::WA_DeleteOnClose);
        mes->setModal(false);
        mes->setText(QString("DAC Power config"));
        mes->show();

    });

}

void HomeGui::on_checkBox_impBandpass_toggled(bool checked)
{
    impedanceBandpassFlag = checked;
}

void HomeGui::on_ledit_impLowCut_textChanged(const QString &arg1)
{
    bool ok = false;
    double val = arg1.toDouble(&ok);
    if (ok && val > 0 && val < samplingRate / 2.0) {
        impedanceLowCut = val;
    }
}

void HomeGui::on_ledit_impHighCut_textChanged(const QString &arg1)
{
    bool ok = false;
    double val = arg1.toDouble(&ok);
    if (ok && val > 0 && val < samplingRate / 2.0) {
        impedanceHighCut = val;
    }
}

