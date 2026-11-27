#include "config.h"
#include "ui_config.h"



Config::Config(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Config)
{
    ui->setupUi(this);

    selectedFilePath = "";
    progressBar = new QProgressBar(this);


}

Config::~Config()
{
    delete ui;
}

void Config::on_pbtn_FPGA_clicked()
{
    QString filePath = QFileDialog::getOpenFileName(this, "select BIN file", "", "(*.bin);; (*.*)");
    if (!filePath.isEmpty()) {
        ui->lineEdit_fpga->setText(filePath);
        selectedFilePath = filePath;
    }

}

void Config::on_pbtn_sendfpga_clicked()
{

    if (selectedFilePath.isEmpty()) {
               QMessageBox::warning(this, "错误", "请先选择BIN文件");
               return;
           }

           QFile file(selectedFilePath);
           if (!file.open(QIODevice::ReadOnly)) {
               QMessageBox::critical(this, "错误", "无法打开文件");
               return;
           }

           QByteArray fileData = file.readAll();
           file.close();

           if (fileData.isEmpty()) {
               QMessageBox::warning(this, "错误", "文件为空");
               return;
           }
           // 分块发送数据
           const int chunkSize = 1024; // 每次发送1KB
           for (int i = 0; i < fileData.size(); i += chunkSize) {
                QByteArray chunk = fileData.mid(i, chunkSize);

                progressBar->setValue(i + chunk.size());
                QApplication::processEvents(); // 更新UI
            }
}
