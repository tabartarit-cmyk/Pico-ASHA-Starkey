#include "seriallink.h"

#include <QDebug>
#include <QSerialPortInfo>

SerialLink::SerialLink(QObject* parent)
    : QObject(parent), m_port(this)
{
    m_port.setBaudRate(QSerialPort::Baud115200);
    m_port.setDataBits(QSerialPort::Data8);
    m_port.setStopBits(QSerialPort::OneStop);
    m_port.setParity(QSerialPort::NoParity);
    m_port.setFlowControl(QSerialPort::HardwareControl);

    QObject::connect(&m_port, &QSerialPort::readyRead, this, &SerialLink::readyRead);
    QObject::connect(&m_port, &QSerialPort::errorOccurred, this,
                     [this](QSerialPort::SerialPortError error) {
        if (error == QSerialPort::NoError) {
            return;
        }
        if (error == QSerialPort::ResourceError) {
            if (m_port.isOpen()) {
                m_port.close();
            }
            emit disconnected();
        } else {
            qDebug() << "Serial port error: " << error;
        }
    });
}

SerialLink::~SerialLink()
{
    close();
}

bool SerialLink::tryOpen()
{
    auto const ports = QSerialPortInfo::availablePorts();
    for (auto const& p : ports) {
        if (p.vendorIdentifier() == vendorId && p.productIdentifier() == productId) {
            m_port.setPort(p);
            if (m_port.open(QIODevice::ReadWrite)) {
                m_port.setDataTerminalReady(true);
                qDebug() << "Serial port opened to " << p.description();
                return true;
            }
        }
    }
    return false;
}

void SerialLink::close()
{
    if (m_port.isOpen()) {
        m_port.setDataTerminalReady(false);
        m_port.close();
    }
}

bool SerialLink::isOpen() const
{
    return m_port.isOpen();
}

QByteArray SerialLink::readAll()
{
    return m_port.readAll();
}

qint64 SerialLink::write(char const* data, qint64 len)
{
    return m_port.write(data, len);
}

QString SerialLink::errorString() const
{
    return m_port.errorString();
}
