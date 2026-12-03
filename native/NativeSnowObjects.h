#pragma once
#include <QQuickItem>
#include <QVariantList>

// Cached sprite geometry for balls and snowmen; physics and hit testing stay in NativeSnow.
class NativeSnowObjects : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(QVariantList ballStates READ ballStates WRITE setBallStates NOTIFY ballStatesChanged)
public:
    explicit NativeSnowObjects(QQuickItem *parent=nullptr);
    QVariantList ballStates() const{return m_balls;}
    void setBallStates(const QVariantList &values);
signals:
    void ballStatesChanged();
protected:
    QSGNode *updatePaintNode(QSGNode *oldNode,UpdatePaintNodeData *) override;
private:
    QVariantList m_balls;
};
