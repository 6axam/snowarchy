#pragma once
#include <QObject>
#include <QPointer>
#include <QQmlComponent>
#include <QVariantList>
#include <vector>

// Maintains only the circles that actually receive clicks. Regions remain
// Quickshell-owned objects, so no private shell ABI or input interception is used.
class NativeInputMask : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QObject* target READ target WRITE setTarget NOTIFY targetChanged)
    Q_PROPERTY(QQmlComponent* factory READ factory WRITE setFactory NOTIFY factoryChanged)
    Q_PROPERTY(QVariantList rects READ rects WRITE setRects NOTIFY rectsChanged)
    Q_PROPERTY(int regionCount READ regionCount NOTIFY regionCountChanged)
public:
    explicit NativeInputMask(QObject *parent=nullptr):QObject(parent){}
    ~NativeInputMask() override;
    QObject *target() const {return m_target;}
    void setTarget(QObject *target);
    QQmlComponent *factory() const {return m_factory;}
    void setFactory(QQmlComponent *factory);
    QVariantList rects() const {return m_rects;}
    void setRects(const QVariantList &rects);
    int regionCount() const {return int(m_regions.size());}
Q_SIGNALS:
    void targetChanged();
    void factoryChanged();
    void rectsChanged();
    void regionCountChanged();
private:
    void clear();
    void sync();
    QPointer<QObject> m_target;
    QPointer<QQmlComponent> m_factory;
    QVariantList m_rects;
    std::vector<QPointer<QObject>> m_regions;
};
