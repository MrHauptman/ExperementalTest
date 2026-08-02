#include <QCoreApplication>
#include <QTcpServer>
#include <QTcpSocket>
#include <thread>
#include <vector>
#include <deque>
#include <list>
#include <atomic>
#include <QDebug>
#include "config_command.h"
#include "image_item.h"
#include "thread_safe_queue.h"
#include "udp_logger.h"
#include "event_item.h"

std::atomic<bool> g_externalStop(false);
std::mutex        g_simMutex;
std::thread       g_simThread;
std::thread       g_loggerThread;

template<typename Container>
void workerThreads(ThreadSafeQueue<Container>& queue,
                   const AppConfig& config,
                   std::atomic<bool>& stop_flag,
                   size_t i,
                   ThreadSafeQueue<std::vector<EventItem>>& eventqueue)
{
    while (!stop_flag.load()) {
        std::vector<Image> batch;
        batch.reserve(config.N);
        for (size_t k = 0; k < config.N; ++k) {
            batch.emplace_back();
        }
        queue.push_batch(std::move(batch));

        QString state = QString("Записано: %1. Состояние [размер=%2]")
                            .arg(config.N).arg(queue.size());

        eventqueue.push_batch({ EventItem::create(QString("Writer #%1").arg(i), state) });

        std::this_thread::sleep_for(std::chrono::milliseconds(config.T2_ms));
    }
}

template<typename Container>
void readerThreads(ThreadSafeQueue<Container>& queue,
                   const AppConfig& config,
                   std::atomic<bool>& stop_flag,
                   size_t i,
                   ThreadSafeQueue<std::vector<EventItem>>& eventqueue)
{
    std::vector<Image> read_buffer;
    while (queue.pop_batch(config.M, read_buffer, stop_flag)) {
        QString state = QString("Считано: %1. Состояние [размер=%2]")
                            .arg(read_buffer.size()).arg(queue.size());

        eventqueue.push_batch({ EventItem::create(QString("Reader #%1").arg(i), state) });

        read_buffer.clear();
    }
}

void loggerQueue(ThreadSafeQueue<std::vector<EventItem>>& eventQueue, std::atomic<bool>& stop_flag)
{
    UdpLogger logger(45454);

    std::vector<EventItem> batch;
    while (eventQueue.pop_batch(1, batch, stop_flag)) {
        for (const auto& item : batch) {
            logger.log(item.sender, item.message);
        }
        batch.clear();
    }
}

template<typename Container>
void runWithContainer(const AppConfig& config)
{
    ThreadSafeQueue<Container> queue;
    ThreadSafeQueue<std::vector<EventItem>> eventqueue;
    std::vector<std::thread> threads;

    for (size_t i = 0; i < config.Nwrite; ++i) {
        threads.emplace_back(workerThreads<Container>,
                             std::ref(queue), std::cref(config),
                             std::ref(g_externalStop), i, std::ref(eventqueue));
    }
    for (size_t i = 0; i < config.Nread; ++i) {
        threads.emplace_back(readerThreads<Container>,
                             std::ref(queue), std::cref(config),
                             std::ref(g_externalStop), i, std::ref(eventqueue));
    }

    g_loggerThread = std::thread(loggerQueue, std::ref(eventqueue), std::ref(g_externalStop));

    auto startTime = std::chrono::steady_clock::now();
    while (!g_externalStop.load()) {
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
                           std::chrono::steady_clock::now() - startTime).count();
        if (elapsed >= config.T1_sec) {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    g_externalStop.store(true);
    queue.wake_all();

    for (auto& t : threads) {
        if (t.joinable()) {
            t.join();
        }
    }

    eventqueue.push_batch({ EventItem::create("System",QString("Finished successfully! Final queue size: %1").arg(queue.size())) });

    eventqueue.wake_all();
    if (g_loggerThread.joinable()) {
        g_loggerThread.join();
    }
}

void coreFunction(AppConfig config, std::atomic<bool>& externalStop)
{
    (void)externalStop;

    switch (config.containerType) {
    case ContainerType::Vector:
        runWithContainer<std::vector<Image>>(config);
        break;
    case ContainerType::Deque:
        runWithContainer<std::deque<Image>>(config);
        break;
    case ContainerType::List:
        runWithContainer<std::list<Image>>(config);
        break;
    }
}

void stopCurrentSimulation()
{
    if (g_simThread.joinable()) {
        g_externalStop.store(true);
        g_simThread.join();

    }
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    QTcpServer server;
    if (!server.listen(QHostAddress::Any, 12345)) {
        qWarning() << "Failed to start TCP server on port 12345";
        return 1;
    }

    QObject::connect(&server, &QTcpServer::newConnection, [&server]() {
        QTcpSocket *clientSocket = server.nextPendingConnection();

        QObject::connect(clientSocket, &QTcpSocket::readyRead, [clientSocket]() {
            QByteArray data = clientSocket->readAll();
            AppConfig config = AppConfig::deserialize(data);

            std::lock_guard<std::mutex> lock(g_simMutex);

            if (config.command == CommandType::Start) {
                qDebug() << "START";
                stopCurrentSimulation();
                g_externalStop.store(false);
                g_simThread = std::thread(coreFunction, config, std::ref(g_externalStop));
            } else if (config.command == CommandType::Stop) {
                qDebug() << "Получена команда STOP";
                stopCurrentSimulation();
            }

            clientSocket->disconnectFromHost();
        });

        QObject::connect(clientSocket, &QTcpSocket::disconnected,
                         clientSocket, &QTcpSocket::deleteLater);
    });

    int result = app.exec();

    {
        std::lock_guard<std::mutex> lock(g_simMutex);
        stopCurrentSimulation();
    }

    return result;
}