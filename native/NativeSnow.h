#pragma once

#include "SnowField.h"

#include <QElapsedTimer>
#include <QQuickItem>
#include <QTimer>
#include <QVariantList>

class NativeSnow : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap tractorState READ tractorState NOTIFY tractorStateChanged)
    Q_PROPERTY(QVariantMap helperTractorState READ helperTractorState NOTIFY helperTractorStateChanged)
    Q_PROPERTY(bool tractorEnabled READ tractorEnabled WRITE setTractorEnabled NOTIFY tractorEnabledChanged)
    Q_PROPERTY(QVariantList ballStates READ ballStates NOTIFY ballStatesChanged)
    Q_PROPERTY(QVariantList smearStates READ smearStates NOTIFY smearStatesChanged)
    Q_PROPERTY(QVariantList ballRects READ ballRects NOTIFY ballRectsChanged)
    Q_PROPERTY(int topY READ topY WRITE setTopY NOTIFY topYChanged)
    Q_PROPERTY(QVariantList ledges READ ledges WRITE setLedges NOTIFY ledgesChanged)
    Q_PROPERTY(QVariantList inputRects READ inputRects NOTIFY inputRectsChanged)
    Q_PROPERTY(qreal emissionRate READ emissionRate WRITE setEmissionRate NOTIFY emissionRateChanged)
    Q_PROPERTY(qreal wind READ wind WRITE setWind NOTIFY windChanged)
    Q_PROPERTY(bool running READ running WRITE setRunning NOTIFY runningChanged)

public:
    explicit NativeSnow(QQuickItem *parent = nullptr);

    int topY() const { return m_topY; }
    void setTopY(int value);
    QVariantList ledges() const { return m_ledges; }
    void setLedges(const QVariantList &value);
    QVariantList inputRects() const { return m_inputRects; }
    qreal emissionRate() const { return m_emissionRate; }
    void setEmissionRate(qreal value);
    qreal wind() const { return m_wind; }
    void setWind(qreal value);
    bool running() const { return m_running; }
    void setRunning(bool value);

    QVariantMap tractorState() const { return m_tractorState; }
    QVariantMap helperTractorState() const { return m_helperTractorState; }
    Q_INVOKABLE void setTractorAction(const QString &action);
    Q_INVOKABLE void setTractorPointer(qreal x, qreal y);
    bool tractorEnabled() const { return m_tractorEnabled; }
    void setTractorEnabled(bool value);
    QVariantList ballStates() const { return m_ballStates; }
    QVariantList smearStates() const { return m_smearStates; }
    QVariantList ballRects() const { return m_ballRects; }
    Q_INVOKABLE bool press(qreal x, qreal y);
    Q_INVOKABLE void drag(qreal x, qreal y, qreal seconds);
    Q_INVOKABLE void release(qreal vx, qreal vy);
    Q_INVOKABLE int brush(qreal x, qreal y, qreal oldX, qreal oldY, qreal seconds);
    Q_INVOKABLE QString stats() const;

signals:
    // Kept for callers observing the whole scene; QML properties use focused signals.
    void objectsChanged();
    void tractorStateChanged();
    void helperTractorStateChanged();
    void ballStatesChanged();
    void smearStatesChanged();
    void ballRectsChanged();
    void tractorSnowStolen();
    void tractorEnabledChanged();
    void topYChanged();
    void ledgesChanged();
    void inputRectsChanged();
    void emissionRateChanged();
    void windChanged();
    void runningChanged();

protected:
    void componentComplete() override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    QSGNode *updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *) override;

private:
    void refreshObjects();
    void viewportChanged();
    void applyLedges();
    void refreshInputRects();
    void tick();

    SnowField m_field;
    QTimer m_timer;
    QElapsedTimer m_frameClock;
    QElapsedTimer m_inputClock;
    QVariantList m_ledges, m_inputRects;
    QVariantList m_ballStates, m_smearStates, m_ballRects;
    QVariantMap m_tractorState, m_helperTractorState;
    bool m_tractorEnabled = true;
    std::uint64_t m_objectsRevision = ~std::uint64_t(0);
    std::uint64_t m_inputRevision = 0, m_brushCalls = 0, m_totalKicked = 0;
    std::uint64_t m_profileFrames = 0, m_profilePhysicsNs = 0, m_profileObjectsNs = 0;
    std::uint64_t m_profileInputNs = 0, m_profileTickNs = 0;
    int m_topY = 34, m_lastBrushMoved = 0;
    qreal m_emissionRate = 110;
    qreal m_wind = 0;
    bool m_running = true;
};
