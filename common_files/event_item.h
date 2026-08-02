#pragma once
#include <QString>
#include <QDateTime>
#include <QJsonObject>
#include <QJsonDocument>
#include <chrono>


struct EventItem{
    QString timestamp;
    QString sender;
    QString message;

    static EventItem create(const QString& sender, const QString& message){
        EventItem event;
        auto now = std::chrono::system_clock::now();
        auto micros = std::chrono::duration_cast<std::chrono::milliseconds>(
                          now.time_since_epoch()).count()%1000000;
        QString timeStr = QDateTime::currentDateTime().toString("HH:mm:ss");
        event.timestamp = QString("%1.%2")
                              .arg(timeStr)
                              .arg(micros, 6, 10, QChar('0'));
        event.sender = sender;
        event.message = message;
        return event;
    }
    QByteArray serialize() const
    {
        QByteArray data;
        QDataStream out(&data, QIODevice::WriteOnly);
        out.setVersion(QDataStream::Qt_6_11);
        out << this->message;
        out << this->sender;
        out << this->timestamp;
        return data;

    }
    static EventItem deserialize(const QByteArray& data)
    {
        EventItem event;
        QDataStream in(data);
        in.setVersion(QDataStream::Qt_6_11);
        in >> event.message;
        in >> event.sender;
        in >> event.timestamp;
        return event;
    }
};
