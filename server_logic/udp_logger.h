#include <QUdpSocket>
#include <QHostAddress>
#include "event_item.h"
#include <mutex>

class UdpLogger{
public:
    UdpLogger(uint16_t port = 45454, const QString& groupAddress = "239.255.43.21")
        : port_(port), multicastGroup(groupAddress){}

    void log(const QString& sender, const QString& message){
        std::lock_guard<std::mutex> lock(mutex);
        EventItem event = EventItem::create(sender,message);
        QByteArray data = event.serialize();
        socket.writeDatagram(data, multicastGroup, port_);
    }
    private:
    QUdpSocket socket;
    uint16_t port_;
    QHostAddress multicastGroup;
    std::mutex mutex;
};