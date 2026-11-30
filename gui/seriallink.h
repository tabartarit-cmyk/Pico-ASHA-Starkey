#pragma once

#include <QByteArray>
#include <QObject>
#include <QSerialPort>
#include <QString>

// Liaison série USB avec la Pico (VID 0xCAFE, PID 0x4011), via QSerialPort.
class SerialLink : public QObject
{
    Q_OBJECT
public:
    static constexpr quint16 vendorId = 0xCAFE;
    static constexpr quint16 productId = 16401;

    explicit SerialLink(QObject* parent = nullptr);
    ~SerialLink() override;

    // Cherche la Pico et ouvre la liaison. Renvoie true si elle est ouverte.
    bool tryOpen();
    void close();
    bool isOpen() const;
    QByteArray readAll();
    qint64 write(char const* data, qint64 len);
    QString errorString() const;

signals:
    void readyRead();
    void disconnected();     // liaison perdue (câble débranché, Pico redémarrée...)

private:
    QSerialPort m_port;
};
