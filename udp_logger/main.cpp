#include <QApplication>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QListView>
#include <QStandardItemModel>
#include <QPushButton>
#include <QLabel>
#include <QUdpSocket>
#include "event_item.h"

class LoggerWindow : public QWidget {
    Q_OBJECT

public:
    LoggerWindow(QWidget *parent = nullptr) : QWidget(parent) {
        setWindowTitle("Система логирования (UDP Receiver: 45454)");
        resize(750, 450);


        QVBoxLayout *mainLayout = new QVBoxLayout(this);


        QHBoxLayout *topLayout = new QHBoxLayout();
        QLabel *statusLabel = new QLabel("<b>Прослушивание порта UDP 45454...</b>", this);
        QPushButton *clearButton = new QPushButton("Очистить логи", this);

        topLayout->addWidget(statusLabel);
        topLayout->addStretch();
        topLayout->addWidget(clearButton);
        mainLayout->addLayout(topLayout);

        listView_ = new QListView(this);
        logModel_ = new QStandardItemModel(this);
        listView_->setModel(logModel_);


        listView_->setEditTriggers(QAbstractItemView::NoEditTriggers);

        mainLayout->addWidget(listView_);

        udpSocket_ = new QUdpSocket(this);
        udpSocket_->bind(QHostAddress::AnyIPv4, 45454, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint);
        QHostAddress groupAddress("239.255.43.21");
        bool joined = udpSocket_->joinMulticastGroup(groupAddress);
        if(!joined){
            qWarning()<<"Не удалось вступить в Multicast группу";
        };
        connect(udpSocket_, &QUdpSocket::readyRead, this, &LoggerWindow::slotReadDatagrams);
        connect(clearButton, &QPushButton::clicked, this, [=] { logModel_->removeRows(0, logModel_->rowCount());});
    }

private slots:
    void slotReadDatagrams() {
        while (udpSocket_->hasPendingDatagrams()) {
            QByteArray datagram;
            datagram.resize(udpSocket_->pendingDatagramSize());
            udpSocket_->readDatagram(datagram.data(), datagram.size());

            EventItem event = EventItem::deserialize(datagram);

            QString logText = QString("[%1] [%2] %3")
                                  .arg(event.timestamp)
                                  .arg(event.sender)
                                  .arg(event.message);

            QStandardItem *item = new QStandardItem(logText);


            if (event.message.contains("Error", Qt::CaseInsensitive) ||
                event.message.contains("Ошибка", Qt::CaseInsensitive)) {


                item->setForeground(QBrush(Qt::red));

                QFont font = item->font();
                font.setBold(true);
                item->setFont(font);

            } else if (event.sender.startsWith("Writer")) {

                item->setForeground(QBrush(QColor("#2b5b84")));

            } else if (event.sender.startsWith("Reader")) {

                item->setForeground(QBrush(QColor("#2d862d")));

            } else if (event.sender == "System") {

                item->setForeground(QBrush(Qt::white));
                item->setBackground(QBrush(QColor("#6b3ba7")));
            }

            logModel_->appendRow(item);
            listView_->scrollToBottom();
        };

    }

private:
    QListView *listView_;
    QStandardItemModel *logModel_;
    QUdpSocket *udpSocket_;
};

#include "main.moc"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    LoggerWindow window;
    window.show();

    return app.exec();
}