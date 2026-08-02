#include <cstddef>
#include <QJsonObject>
#include <QJsonDocument>
enum class CommandType: quint8{
    Start,
    Stop
};
enum class ContainerType : quint8{
    Vector,
    List,
    Deque
};
struct AppConfig;
QDataStream &operator<<(QDataStream &out, const AppConfig &config);
QDataStream &operator>>(QDataStream &in, AppConfig &config);

struct AppConfig{
    CommandType command = CommandType::Start;
    ContainerType containerType = ContainerType::Vector;
    int T1_sec = 10;
    int T2_ms = 50;
    size_t N = 5;
    size_t M = 3;
    size_t Nread = 2;
    size_t Nwrite = 2;

    QByteArray serialize() const
    {
        QByteArray data;
        QDataStream out(&data, QIODevice::WriteOnly);
        out.setVersion(QDataStream::Qt_6_11);
        out << *this;
        return data;

    }
   static AppConfig deserialize(const QByteArray& data)
    {
        AppConfig config;
        QDataStream in(data);
        in.setVersion(QDataStream::Qt_6_11);
        in >> config;
        return config;
    }


};
inline QDataStream &operator<<(QDataStream &out, const AppConfig &config) {
    out << static_cast<quint8>(config.command);
    out << static_cast<quint8>(config.containerType);
    out << static_cast<qint32>(config.T1_sec);
    out << static_cast<qint32>(config.T2_ms);
    out << static_cast<quint64>(config.N);
    out << static_cast<quint64>(config.M);
    out << static_cast<quint64>(config.Nread);
    out << static_cast<quint64>(config.Nwrite);
    return out;
}
inline QDataStream &operator>>(QDataStream &in, AppConfig &config) {
    quint8 containerType, command;
    qint32 t1, t2;
    quint64 n, m, nRead, nWrite;
    in  >> command>> containerType >> t1 >> t2 >> n >> m >> nRead >> nWrite;
    config.command = static_cast<CommandType>(command);
    config.containerType = static_cast<ContainerType>(containerType);
    config.T1_sec = t1;
    config.T2_ms = t2;
    config.N = static_cast<size_t>(n);
    config.M = static_cast<size_t>(m);
    config.Nread = static_cast<size_t>(nRead);
    config.Nwrite = static_cast<size_t>(nWrite);
    return in;
}