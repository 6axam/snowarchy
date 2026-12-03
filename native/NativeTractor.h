#pragma once
#include <QQuickItem>
#include <QVariantMap>
#include <QUrl>

// One cached atlas and a handful of native quads replace the live artwork tree.
class NativeTractor : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap vehicle READ vehicle WRITE setVehicle NOTIFY vehicleChanged)
    Q_PROPERTY(bool agitated READ agitated WRITE setAgitated NOTIFY agitatedChanged)
    Q_PROPERTY(qreal garlandPhase READ garlandPhase WRITE setGarlandPhase NOTIFY garlandPhaseChanged)
    Q_PROPERTY(QUrl atlasSource READ atlasSource WRITE setAtlasSource NOTIFY atlasSourceChanged)
public:
    explicit NativeTractor(QQuickItem *parent=nullptr);
    QVariantMap vehicle() const {return m_vehicle;}
    void setVehicle(const QVariantMap &value);
    bool agitated() const {return m_agitated;}
    void setAgitated(bool value);
    qreal garlandPhase() const {return m_phase;}
    void setGarlandPhase(qreal value);
    QUrl atlasSource() const {return m_source;}
    void setAtlasSource(const QUrl &value);
signals:
    void vehicleChanged();
    void agitatedChanged();
    void garlandPhaseChanged();
    void atlasSourceChanged();
protected:
    QSGNode *updatePaintNode(QSGNode *oldNode,UpdatePaintNodeData *) override;
private:
    QVariantMap m_vehicle;
    QUrl m_source;
    qreal m_phase=0;
    bool m_agitated=false;
};
