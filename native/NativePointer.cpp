#include "NativePointer.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <cmath>
#include <unistd.h>

NativePointer::NativePointer(QObject *parent) : QObject(parent)
{
    const QString runtime=qEnvironmentVariable("XDG_RUNTIME_DIR",QStringLiteral("/run/user/")+QString::number(getuid()));
    m_path=runtime+QStringLiteral("/hypr/")+qEnvironmentVariable("HYPRLAND_INSTANCE_SIGNATURE")+QStringLiteral("/.socket.sock");
    m_poll.setInterval(34);
    m_timeout.setInterval(80);
    m_timeout.setSingleShot(true);
    connect(&m_poll,&QTimer::timeout,this,&NativePointer::poll);
    connect(&m_timeout,&QTimer::timeout,this,[this] { m_socket.abort();m_payload.clear(); });
    connect(&m_socket,&QLocalSocket::connected,this,[this] { m_socket.write("j/cursorpos"); });
    connect(&m_socket,&QLocalSocket::readyRead,this,&NativePointer::receive);
    connect(&m_socket,&QLocalSocket::disconnected,this,&NativePointer::finish);
    connect(&m_socket,&QLocalSocket::errorOccurred,this,[this](QLocalSocket::LocalSocketError error) {
        if(error==QLocalSocket::PeerClosedError)return;
        m_timeout.stop();m_payload.clear();m_socket.abort();
    });
}
void NativePointer::setEnabled(bool value)
{
    if(value==m_enabled)return;
    m_enabled=value;
    if(value) {m_poll.start();poll();}
    else {m_poll.stop();m_timeout.stop();m_socket.abort();m_payload.clear();}
    emit enabledChanged();
}
void NativePointer::poll()
{
    if(!m_enabled || m_socket.state()!=QLocalSocket::UnconnectedState)return;
    m_payload.clear();
    m_timeout.start();
    m_socket.connectToServer(m_path);
}
void NativePointer::receive()
{
    m_payload+=m_socket.readAll();
    if(m_payload.size()>4096) {m_payload.clear();m_socket.abort();m_timeout.stop();}
}
void NativePointer::finish()
{
    m_timeout.stop();
    if(!m_enabled || m_payload.isEmpty())return;
    const auto object=QJsonDocument::fromJson(m_payload).object();
    m_payload.clear();
    if(!object.value("x").isDouble() || !object.value("y").isDouble())return;
    const qreal x=object.value("x").toDouble(),y=object.value("y").toDouble();
    if(!std::isfinite(x) || !std::isfinite(y) || (x==m_x && y==m_y))return;
    m_x=x;m_y=y;emit positionChanged();
}
