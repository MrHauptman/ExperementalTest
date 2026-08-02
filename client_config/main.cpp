#include <QApplication>
#include <QWidget>
#include <QFormLayout>
#include <QSpinBox>
#include <QComboBox>
#include <QPushButton>
#include <QTcpSocket>
#include <QMessageBox>
#include <QSettings>

#include "config_command.h"

class ConfigWindow : public QWidget {
    Q_OBJECT

public:
    ConfigWindow(QWidget *parent = nullptr) : QWidget(parent) {
        setWindowTitle("Панель управления (Config GUI)");
        resize(350, 300);

        QFormLayout *layout = new QFormLayout(this);

        spinT1_ = new QSpinBox(this);
        spinT1_->setRange(1, 3600);
        spinT2_ = new QSpinBox(this);
        spinT2_->setRange(1, 10000);
        spinN_ = new QSpinBox(this);
        spinN_->setRange(1, 1000);
        spinM_ = new QSpinBox(this);
        spinM_->setRange(1, 1000);
        spinNwrite_ = new QSpinBox(this);
        spinNwrite_->setRange(1, 64);
        spinNread_ = new QSpinBox(this);
        spinNread_->setRange(1, 64);
        comboContainer_ = new QComboBox(this);
        comboContainer_->addItem("std::vector", 0);
        comboContainer_->addItem("std::list", 1);
        comboContainer_->addItem("std::deque", 2);
        btnStart_ = new QPushButton("Запустить симуляцию", this);
        btnStop_ = new QPushButton("Остановить симуляцию", this);
        layout->addRow("Время работы T1 (сек):", spinT1_);
        layout->addRow("Задержка T2 (мс):", spinT2_);
        layout->addRow("Кадров за запись N:", spinN_);
        layout->addRow("Кадров за чтение M:", spinM_);
        layout->addRow("Потоков записи N_write:", spinNwrite_);
        layout->addRow("Потоков чтения N_read:", spinNread_);
        layout->addRow("Контейнер очереди:", comboContainer_);
        layout->addRow(btnStart_);
        layout ->addRow(btnStop_);
        loadSettings();

        connect(btnStart_, &QPushButton::clicked, this, &ConfigWindow::sendConfig);
        connect(btnStop_, &QPushButton::clicked, this, &ConfigWindow::sendStopMessage);
    }

private slots:
    void sendConfig() {
        AppConfig config;
        config.T1_sec = spinT1_->value();
        config.T2_ms = spinT2_->value();
        config.N = spinN_->value();
        config.M = spinM_->value();
        config.Nwrite = spinNwrite_->value();
        config.Nread = spinNread_->value();
        config.containerType = static_cast<ContainerType>(comboContainer_->currentData().toInt());
        saveSettings();
        QTcpSocket socket;
        socket.connectToHost("127.0.0.1", 12345);

        if (socket.waitForConnected(1000)) {
            socket.write(config.serialize());
            socket.waitForBytesWritten(1000);
            socket.disconnectFromHost();
            QMessageBox::information(this, "Успех", "Конфигурация отправлена в Logic Core!");
        } else {
            QMessageBox::critical(this, "Ошибка", "Не удалось подключиться к Logic Core!\nУбедитесь, что бэкенд запущен.");
        }
    }
    void sendStopMessage() {
        AppConfig config;
        config.command = CommandType::Stop;

        QTcpSocket socket;
        socket.connectToHost("127.0.0.1", 12345);

        if (socket.waitForConnected(1000)) {
            socket.write(config.serialize());
            socket.waitForBytesWritten(1000);
            socket.disconnectFromHost();
            QMessageBox::information(this, "Успех", "Сигнал остановки отправлен!");
        } else {
            QMessageBox::critical(this, "Ошибка", "Не удалось подключиться к Logic Core!");
        }
    }
    void loadSettings(){
        QSettings settings("Org","ContainerApp");
        spinT1_->setValue(settings.value("T1_sec",3).toInt());
        spinT2_->setValue(settings.value("T2_ms",100).toInt());
        spinN_->setValue(settings.value("N", 5).toInt());
        spinM_->setValue(settings.value("M", 2).toInt());
        spinNwrite_->setValue(settings.value("Nwrite", 2).toInt());
        spinNread_->setValue(settings.value("Nread", 2).toInt());
        comboContainer_->setCurrentIndex(settings.value("containerType", 0).toInt());

    }
    void saveSettings(){
        QSettings settings("Org", "ContainerApp");
        settings.setValue("T1_sec", spinT1_->value());
        settings.setValue("T2_ms", spinT2_->value());
        settings.setValue("N", spinN_->value());
        settings.setValue("M", spinM_->value());
        settings.setValue("Nwrite", spinNwrite_->value());
        settings.setValue("Nread", spinNread_->value());
        settings.setValue("containerType", comboContainer_->currentData().toInt());
    }

private:
    QSpinBox *spinT1_;
    QSpinBox *spinT2_;
    QSpinBox *spinN_;
    QSpinBox *spinM_;
    QSpinBox *spinNwrite_;
    QSpinBox *spinNread_;
    QComboBox *comboContainer_;
    QPushButton *btnStart_;
    QPushButton *btnStop_;
};

#include "main.moc"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    ConfigWindow window;
    window.show();
    return app.exec();
}