#pragma once
#include <QObject>
#include <QLocalSocket>
#include <QTimer>

// Observes only cursor coordinates over Hyprland's local IPC; never captures input.
class NativePointer : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(qreal globalX READ globalX NOTIFY positionChanged)
    Q_PROPERTY(qreal globalY READ globalY NOTIFY positionChanged)
public:
    explicit NativePointer(QObject *parent = nullptr);
    bool enabled() const { return m_enabled; }
    void setEnabled(bool enabled);
    qreal globalX() const { return m_x; }
    qreal globalY() const { return m_y; }
signals:
    void positionChanged();
    void enabledChanged();
private:
    void poll();
    void receive();
    void finish();
    QLocalSocket m_socket;
    QTimer m_poll, m_timeout;
    QByteArray m_payload;
    QString m_path;
    qreal m_x = -9999, m_y = -9999;
    bool m_enabled = false;
};
