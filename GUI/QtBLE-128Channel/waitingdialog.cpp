#include "waitingdialog.h"

WaitingDialog::WaitingDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Wait");
    setFixedSize(200, 120);
    setModal(true); // 设置为模态对话框

    QVBoxLayout *layout = new QVBoxLayout(this);

    // 加载动画
    movie = new QMovie(":/loading.gif"); // 使用资源文件中的GIF
    label = new QLabel(this);
    // label->setMovie(movie);
    label->setText("处理中");
    label->setAlignment(Qt::AlignCenter);

    layout->addWidget(label);
    movie->start();
}

WaitingDialog::~WaitingDialog() {
    delete movie;
}
