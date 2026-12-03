#include "NativeSnow.h"
#include "SoftwareSnowNode.h"

#include <QImage>
#include <QJSValue>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQuickWindow>
#include <QSGGeometryNode>
#include <QSGTextureMaterial>
#include <QSGVertexColorMaterial>
#include <QSGTransformNode>

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <memory>
#include <utility>

namespace {
constexpr int textureMargin = 2;
constexpr int textureShapeSize = 16;
constexpr int textureTileSize = textureShapeSize + 2 * textureMargin;
constexpr int toneCount = 4;
constexpr int textureWidth = 2 * toneCount * textureTileSize;
constexpr int frameInterval = 34;

QImage snowTexture()
{
    const std::array<int, 2 * toneCount> alphas{147, 184, 222, 250, 221, 232, 244, 255};
    QImage texture(textureWidth, textureTileSize, QImage::Format_ARGB32_Premultiplied);
    texture.fill(Qt::transparent);
    for (int y = 0; y < textureShapeSize; ++y) {
        const float distanceY = (2.0f * y + 1) / textureShapeSize - 1.0f;
        for (int x = 0; x < textureShapeSize; ++x) {
            const float distanceX = (2.0f * x + 1) / textureShapeSize - 1.0f;
            const float distance = std::hypot(distanceX, distanceY);
            for (int tone = 0; tone < 2 * toneCount; ++tone) {
                const bool resting = tone >= toneCount;
                const float opacity = std::clamp((1.0f - distance) * (resting ? 4.3f : 2.7f), 0.0f, 1.0f);
                const int alpha = int(alphas[tone] * opacity);
                const int shade = tone % toneCount;
                texture.setPixel(tone * textureTileSize + textureMargin + x, y + textureMargin,
                                 qPremultiply(qRgba(235 + 6 * shade, 245 + 3 * shade, 255, alpha)));
            }
        }
    }
    return texture;
}

class GrainNode : public QSGGeometryNode
{
public:
    explicit GrainNode(QSGTexture *texture)
    {
        auto *mesh = new QSGGeometry(QSGGeometry::defaultAttributes_TexturedPoint2D(),
                                     0, 0, QSGGeometry::UnsignedIntType);
        mesh->setDrawingMode(QSGGeometry::DrawTriangles);
        mesh->setVertexDataPattern(QSGGeometry::DynamicPattern);
        mesh->setIndexDataPattern(QSGGeometry::StaticPattern);
        setGeometry(mesh);
        setFlag(OwnsGeometry);

        auto *paint = new QSGTextureMaterial;
        paint->setTexture(texture);
        paint->setFiltering(QSGTexture::Linear);
        // Keep dirty sections independent; batching them increased resident
        // memory in the measured workload without a meaningful CPU gain.
        paint->setFlag(QSGMaterial::NoBatching);
        setMaterial(paint);
        setFlag(OwnsMaterial);
    }

    QSGGeometry::TexturedPoint2D *prepare(int count)
    {
        QSGGeometry *mesh = geometry();
        // A large shattered ball can briefly put the entire field in flight. Do not
        // pin that peak-sized CPU/GPU buffer for the rest of the session.
        m_smallFrames = m_capacity > 512 && count < m_capacity / 4 ? m_smallFrames + 1 : 0;
        const bool shrink = m_smallFrames >= 150;
        if (count > m_capacity || shrink) {
            m_capacity = shrink ? std::max(64, count + count / 2 + 32)
                                : std::max(count, m_capacity + m_capacity / 2 + 32);
            m_smallFrames = 0;
            mesh->allocate(4 * m_capacity, 6 * m_capacity);
            auto *indices = mesh->indexDataAsUInt();
            for (unsigned int i = 0; i < unsigned(m_capacity); ++i) {
                const unsigned int start = 4 * i;
                *indices++ = start;
                *indices++ = start + 1;
                *indices++ = start + 2;
                *indices++ = start + 2;
                *indices++ = start + 1;
                *indices++ = start + 3;
            }
        }
        if (mesh->indexCount() != 6 * count) {
            mesh->setIndexCount(6 * count);
            mesh->markIndexDataDirty();
        }
        mesh->setVertexCount(4 * count);
        mesh->markVertexDataDirty();
        markDirty(DirtyGeometry);
        return mesh->vertexDataAsTexturedPoint2D();
    }

    std::uint64_t revision = 0;

private:
    int m_capacity = 0, m_smallFrames = 0;
};

void addFlake(QSGGeometry::TexturedPoint2D *&out, const SnowField::Grain &grain, bool resting = false)
{
    const float radius = resting ? SnowField::settledRadius : grain.radius;
    const float left = grain.x - radius, right = grain.x + radius;
    const float top = grain.y - radius, bottom = grain.y + radius;
    const int tone = grain.tone + (resting ? toneCount : 0);
    const float u = float(tone * textureTileSize + textureMargin) / textureWidth;
    const float uEnd = u + float(textureShapeSize) / textureWidth;
    const float v = float(textureMargin) / textureTileSize;
    const float vEnd = v + float(textureShapeSize) / textureTileSize;
    (out++)->set(left, top, u, v);
    (out++)->set(left, bottom, u, vEnd);
    (out++)->set(right, top, uEnd, v);
    (out++)->set(right, bottom, uEnd, vEnd);
}

// The cohesive body is reconstructed from actual settled particles. Its volume never
// grows independently of them. The exposed grains retain a loose granular surface.
class SnowBodyNode : public QSGGeometryNode
{
public:
    SnowBodyNode() {
        auto *mesh = new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), 0);
        mesh->setDrawingMode(QSGGeometry::DrawTriangles);
        mesh->setVertexDataPattern(QSGGeometry::DynamicPattern);
        setGeometry(mesh); setFlag(OwnsGeometry);
        setMaterial(new QSGVertexColorMaterial); setFlag(OwnsMaterial);
    }
    void sync(const SnowField::Bed &bed) {
        std::uint64_t shape = 0;
        for (const auto &chunk : bed.chunks) shape = std::max(shape, chunk.revision);
        if (shape == revision) return;
        revision = shape;
        const int columns = int(bed.columns.size());
        const auto height = [&](int column) {
            return column >= 0 && column < columns ? float(bed.columns[column].size()) : 0.0f;
        };
        const auto smooth = [&](int boundary) {
            if (boundary <= 0 || boundary > columns) return 0.0f;
            const int column = boundary - 1;
            return .2f * height(column - 1) + .6f * height(column) + .2f * height(column + 1);
        };
        // Empty intervals only generated degenerate/invisible triangles. Keep
        // geometry proportional to the snow that is actually on this shelf.
        int segments = 0;
        float h0 = 0;
        for (int i = 0; i <= columns; ++i) {
            const float h1 = smooth(i + 1);
            if (h0 > 0 || h1 > 0) ++segments;
            h0 = h1;
        }
        const int vertices = 12 * segments;
        auto *mesh = geometry();
        smallUpdates = capacity > 2048 && vertices < capacity / 4 ? smallUpdates + 1 : 0;
        if (capacity < vertices || smallUpdates >= 150) {
            capacity = vertices;
            smallUpdates = 0;
            mesh->allocate(capacity);
        }
        auto *out=mesh->vertexDataAsColoredPoint2D();
        const auto point=[&out](float x,float y,bool top,int alpha) {
            (out++)->set(x,y,(top ? 241 : 207)*alpha/255,(top ? 248 : 224)*alpha/255,(top ? 255 : 236)*alpha/255,alpha);
        };
        h0 = 0;
        for(int i=0;i<=columns;i++) {
            const float h1 = smooth(i + 1);
            const float previousHeight = std::exchange(h0, h1);
            if (previousHeight <= 0 && h1 <= 0) continue;
            const float x0=i==0 ? 0 : (i-.5f)*bed.spacing;
            const float x1=i==columns ? bed.width : (i+.5f)*bed.spacing;
            const float h0 = previousHeight;
            point(x0,-h0,true,255);point(x0,0,false,255);point(x1,-h1,true,255);
            point(x1,-h1,true,255);point(x0,0,false,255);point(x1,0,false,255);
            // A one-pixel feather keeps the contour soft without a rectangular cap.
            point(x0,-h0-.85f,true,0);point(x0,-h0,true,h0>.1f?255:0);point(x1,-h1-.85f,true,0);
            point(x1,-h1-.85f,true,0);point(x0,-h0,true,h0>.1f?255:0);point(x1,-h1,true,h1>.1f?255:0);
        }
        mesh->setVertexCount(vertices); mesh->markVertexDataDirty(); markDirty(DirtyGeometry);
    }
private:
    std::uint64_t revision=0;
    int capacity=0, smallUpdates=0;
};

class SnowScene : public QSGNode
{
public:
    explicit SnowScene(QQuickWindow *window)
        : m_texture(window->createTextureFromImage(snowTexture())), m_air(new GrainNode(m_texture.get()))
    {
        appendChildNode(m_air);
    }

    ~SnowScene() override
    {
        while (QSGNode *node = firstChild()) {
            removeChildNode(node);
            delete node;
        }
    }

    void update(const SnowField &field)
    {
        const auto &air = field.air();
        {
            auto *vertices = m_air->prepare(int(air.size()));
            for (const SnowField::Grain &grain : air)
                addFlake(vertices, grain);
            m_airCount = air.size();
        }
        if (m_revision == field.bedRevision())
            return;
        m_revision = field.bedRevision();
        syncBed(field.bar());
        syncBed(field.floor());
        for (const SnowField::Bed &bed : field.windows())
            syncBed(bed);
        for (auto layer = m_beds.begin(); layer != m_beds.end();) {
            if (layer->second.lastSeen == m_revision) {
                ++layer;
            } else {
                removeChildNode(layer->second.root);
                delete layer->second.root;
                layer = m_beds.erase(layer);
            }
        }
    }

private:
    struct BedLayer {
        QSGTransformNode *root = nullptr;
        SnowBodyNode *body = nullptr;
        std::vector<GrainNode *> chunks;
        std::uint64_t lastSeen = 0;
        float x = 0, y = 0;
    };

    void syncBed(const SnowField::Bed &bed)
    {
        if (bed.id == 0)
            return;
        auto [layer, created] = m_beds.try_emplace(bed.id);
        BedLayer &renderBed = layer->second;
        if (created) {
            renderBed.root = new QSGTransformNode;
            renderBed.body = new SnowBodyNode;
            renderBed.root->appendChildNode(renderBed.body);
            insertChildNodeBefore(renderBed.root, m_air);
            renderBed.chunks.resize(bed.chunks.size(), nullptr);
        }
        if (bed.x != renderBed.x || bed.y != renderBed.y) {
            QMatrix4x4 transform;
            transform.translate(bed.x, bed.y);
            renderBed.root->setMatrix(transform);
            renderBed.x = bed.x;
            renderBed.y = bed.y;
        }
        renderBed.lastSeen = m_revision;
        renderBed.body->sync(bed);
        for (int index = 0; index < int(bed.chunks.size()); ++index) {
            const SnowField::Chunk &chunk = bed.chunks[index];
            GrainNode *&renderChunk = renderBed.chunks[index];
            if (chunk.count == 0) {
                if (renderChunk) {
                    renderBed.root->removeChildNode(renderChunk);
                    delete std::exchange(renderChunk, nullptr);
                }
                continue;
            }
            if (!renderChunk) {
                renderChunk = new GrainNode(m_texture.get());
                renderBed.root->appendChildNode(renderChunk);
            }
            if (renderChunk->revision == chunk.revision)
                continue;
            renderChunk->revision = chunk.revision;
            const int first = index * SnowField::columnsPerChunk;
            const int last = std::min(first + SnowField::columnsPerChunk, int(bed.columns.size()));
            int exposed=0;
            for(int column=first;column<last;++column) exposed+=std::min(2,int(bed.columns[column].size()));
            auto *vertices=renderChunk->prepare(exposed);
            for(int column=first;column<last;++column) {
                const auto &stack=bed.columns[column];
                for(int i=std::max(0,int(stack.size())-2);i<int(stack.size());++i)
                    addFlake(vertices,stack[i],true);
            }
        }
    }

    std::unique_ptr<QSGTexture> m_texture;
    GrainNode *m_air;
    std::map<std::uint64_t, BedLayer> m_beds;
    std::uint64_t m_revision = 0;
    std::size_t m_airCount = 0;
};
}

NativeSnow::NativeSnow(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents);
    m_timer.setTimerType(Qt::PreciseTimer);
    m_timer.setInterval(frameInterval);
    connect(&m_timer, &QTimer::timeout, this, &NativeSnow::tick);
}

void NativeSnow::componentComplete()
{
    QQuickItem::componentComplete();
    viewportChanged();
    m_field.setTractorEnabled(m_tractorEnabled);
    refreshObjects();
    if (m_running) {
        m_frameClock.start();
        m_timer.start();
    }
}

void NativeSnow::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() != oldGeometry.size())
        viewportChanged();
}

void NativeSnow::setTopY(int value)
{
    value = std::max(0, value);
    if (m_topY == value)
        return;
    m_topY = value;
    viewportChanged();
    emit topYChanged();
}

void NativeSnow::setLedges(const QVariantList &value)
{
    if (m_ledges == value)
        return;
    m_ledges = value;
    applyLedges();
    emit ledgesChanged();
}

void NativeSnow::setEmissionRate(qreal value)
{
    if (!std::isfinite(value))
        return;
    value = std::clamp(value, 0.0, 2000.0);
    if (m_emissionRate == value)
        return;
    m_emissionRate = value;
    emit emissionRateChanged();
}

void NativeSnow::setWind(qreal value)
{
    if (!std::isfinite(value))
        return;
    value = std::clamp(value, -100.0, 100.0);
    if (m_wind == value)
        return;
    m_wind = value;
    m_field.setWind(float(value));
    emit windChanged();
}

void NativeSnow::setTractorEnabled(bool value)
{
    if(m_tractorEnabled == value) return;
    m_tractorEnabled=value;
    m_field.setTractorEnabled(value);
    refreshObjects();
    emit tractorEnabledChanged();
}

void NativeSnow::setTractorAction(const QString &action)
{
    m_field.setTractorAction(action);
    refreshObjects();
    update();
}

void NativeSnow::setTractorPointer(qreal x, qreal y)
{
    m_field.setTractorPointer(float(x),float(y));
}

void NativeSnow::setRunning(bool value)
{
    if (m_running == value)
        return;
    m_running = value;
    if (m_running && isComponentComplete()) {
        m_frameClock.start();
        m_timer.start();
    } else {
        m_timer.stop();
    }
    emit runningChanged();
}

void NativeSnow::viewportChanged()
{
    m_field.setViewport(float(width()), float(height()), float(std::min<qreal>(m_topY, height())));
    applyLedges();
    update();
}

void NativeSnow::applyLedges()
{
    std::vector<SnowField::Ledge> ledges;
    ledges.reserve(m_ledges.size());
    for (const QVariant &entry : std::as_const(m_ledges)) {
        const QVariantMap map = entry.canConvert<QJSValue>() && entry.metaType() == QMetaType::fromType<QJSValue>()
            ? qvariant_cast<QJSValue>(entry).toVariant().toMap()
            : entry.toMap();
        ledges.push_back({map.value(QStringLiteral("key")).toString(), map.value(QStringLiteral("x")).toFloat(),
                          map.value(QStringLiteral("y")).toFloat(), map.value(QStringLiteral("w")).toFloat()});
    }
    const auto previous = m_field.bedRevision();
    m_field.setLedges(ledges);
    if (previous != m_field.bedRevision())
        update();
    refreshInputRects();
}

void NativeSnow::refreshInputRects()
{
    if (m_inputRevision == m_field.bedRevision())
        return;
    m_inputRevision = m_field.bedRevision();
    m_inputClock.start();
    QVariantList next;
    for (const QRectF &rect : m_field.inputRects())
        next.push_back(rect);
    if (next == m_inputRects)
        return;
    m_inputRects = std::move(next);
    emit inputRectsChanged();
}

void NativeSnow::tick()
{
    const float dt = std::clamp(float(m_frameClock.nsecsElapsed() * 1e-9), 0.001f, 0.10f);
    m_frameClock.restart();
    if (width() <= 0 || height() <= 0 || !isVisible())
        return;
    QElapsedTimer workClock;
    workClock.start();
    const bool hadAir = !m_field.air().empty();
    const auto oldRevision = m_field.bedRevision();
    m_field.seedSky(float(m_emissionRate));
    m_field.advance(dt, float(m_emissionRate));
    const auto physicsDone = workClock.nsecsElapsed();
    refreshObjects();
    const auto objectsDone = workClock.nsecsElapsed();
    if (hadAir || !m_field.air().empty() || oldRevision != m_field.bedRevision())
        update();
    if (!m_inputClock.isValid() || m_inputClock.hasExpired(200))
        refreshInputRects();
    const auto tickDone = workClock.nsecsElapsed();
    ++m_profileFrames;
    m_profilePhysicsNs += std::uint64_t(physicsDone);
    m_profileObjectsNs += std::uint64_t(objectsDone-physicsDone);
    m_profileInputNs += std::uint64_t(tickDone-objectsDone);
    m_profileTickNs += std::uint64_t(tickDone);
}

void NativeSnow::refreshObjects()
{
    if(m_objectsRevision == m_field.objectsRevision()) return;
    m_objectsRevision = m_field.objectsRevision();
    const auto vehicleState = [&](const SnowField::Tractor &tractor, bool helper) {
        int mass=0; double radius=0;
        for(const auto &ball:m_field.balls()) if(ball.id==tractor.ballId) {mass=int(ball.grains.size());radius=ball.radius;break;}
        const QString action = helper ? QStringLiteral("work") : m_field.tractorAction();
        const bool parked = action=="engineOff" || action=="strike" || action=="sick" || action=="complaint"
            || action=="lunch" || action=="breakdown";
        const bool honking = !helper && (action=="horn" || action=="chase" || action=="patrol");
        const bool flash = std::fmod(m_field.tractorActionElapsed(), .65f) < .23f;
        const bool horn = honking && flash;
        return QVariantMap{{"x",tractor.x},{"y",tractor.y},{"direction",tractor.direction},
            {"wheelAngle",tractor.wheelAngle},{"lift",tractor.lift},{"dumping",tractor.dumping},
            {"enabled",tractor.enabled && m_tractorEnabled},{"load",mass},{"loadRadius",radius},
            {"ballId",QString::number(tractor.ballId)},{"dumped",qulonglong(tractor.dumped)},
            {"trips",qulonglong(tractor.trips)},{"action",action},{"engineOn",!parked},
            {"headlights",!parked && (!honking || flash)},{"horn",horn},{"hidden",action=="home" && (tractor.x < -80 || tractor.x > width()+80)}};
    };
    QVariantMap tractor = vehicleState(m_field.tractor(), false);
    QVariantMap helper = vehicleState(m_field.helperTractor(), true);
    QVariantList balls, smears, rects;
    for(const auto &ball : m_field.balls()) {
        balls.push_back(QVariantMap{
            {"key", QString::number(ball.id)}, {"x",ball.x}, {"y",ball.y},
            {"radius",ball.radius}, {"angle",ball.angle}, {"held",ball.held},
            {"support",QString::number(ball.supportBall)}, {"mass",int(ball.grains.size())}, {"volume",ball.compactedVolume}});
        rects.push_back(QRectF(ball.x-ball.radius-3,ball.y-ball.radius-3,2*ball.radius+6,2*ball.radius+6));
    }
    for(const auto &smear : m_field.smears()) {
        smears.push_back(QVariantMap{{"key",QString::number(smear.id)}, {"x",smear.x},
            {"y",smear.y}, {"rx",smear.rx}, {"ry",smear.ry}});
    }
    // A moving tractor must not invalidate an unchanged helper, empty smear
    // model or stationary snowball input region on every frame. Assign the
    // complete snapshot first, then notify only the properties that changed.
    const bool tractorChanged = tractor != m_tractorState;
    const bool helperChanged = helper != m_helperTractorState;
    const bool ballsChanged = balls != m_ballStates;
    const bool smearsChanged = smears != m_smearStates;
    const bool rectsChanged = rects != m_ballRects;
    if (tractorChanged) m_tractorState = std::move(tractor);
    if (helperChanged) m_helperTractorState = std::move(helper);
    if (ballsChanged) m_ballStates = std::move(balls);
    if (smearsChanged) m_smearStates = std::move(smears);
    if (rectsChanged) m_ballRects = std::move(rects);
    if (tractorChanged) emit tractorStateChanged();
    if (helperChanged) emit helperTractorStateChanged();
    if (ballsChanged) emit ballStatesChanged();
    if (smearsChanged) emit smearStatesChanged();
    if (rectsChanged) emit ballRectsChanged();
    if (tractorChanged || helperChanged || ballsChanged || smearsChanged || rectsChanged)
        emit objectsChanged();
}

bool NativeSnow::press(qreal x,qreal y)
{
    const auto before = m_field.tractorThefts();
    const bool picked=m_field.grabBall(float(x),float(y));
    refreshObjects();
    if (m_field.tractorThefts() != before) emit tractorSnowStolen();
    return picked;
}

void NativeSnow::drag(qreal x,qreal y,qreal seconds)
{
    m_field.dragBall(float(x),float(y),float(seconds));
    refreshObjects();
}

void NativeSnow::release(qreal vx,qreal vy)
{
    m_field.releaseBall(float(vx),float(vy));
    refreshObjects();
}

int NativeSnow::brush(qreal x, qreal y, qreal oldX, qreal oldY, qreal seconds)
{
    ++m_brushCalls;
    m_lastBrushMoved = m_field.brush(float(x), float(y), float(oldX), float(oldY), float(seconds));
    m_totalKicked += m_lastBrushMoved;
    refreshObjects();
    if (m_lastBrushMoved > 0) {
        update();
        refreshInputRects();
    }
    return m_lastBrushMoved;
}

QString NativeSnow::stats() const
{
    int windows = 0;
    for (const SnowField::Bed &bed : m_field.windows())
        windows += bed.count;
    int ballMass=0,smearMass=0;
    double ballVolume=0;
    for(const auto &b:m_field.balls()) ballVolume+=b.compactedVolume;
    for(const auto &b:m_field.balls()) ballMass+=int(b.grains.size());
    for(const auto &b:m_field.smears()) smearMass+=int(b.grains.size());
    const auto &tractor=m_field.tractor();
    int pushedMass=0;
    for(const auto &ball:m_field.balls()) if(ball.id==tractor.ballId) {pushedMass=int(ball.grains.size());break;}
    const QJsonObject counts{
        {QStringLiteral("tractorEnabled"),tractor.enabled},
        {QStringLiteral("tractorLoad"),pushedMass},
        {QStringLiteral("tractorBallId"),QString::number(tractor.ballId)},
        {QStringLiteral("tractorDumped"),qint64(tractor.dumped)},
        {QStringLiteral("tractorTrips"),qint64(tractor.trips)},
        {QStringLiteral("balls"),int(m_field.balls().size())},
        {QStringLiteral("smears"),int(m_field.smears().size())},
        {QStringLiteral("ballVolume"),ballVolume},
        {QStringLiteral("ballMass"),ballMass}, {QStringLiteral("smearMass"),smearMass},
        {QStringLiteral("spawned"), qint64(m_field.spawned())},
        {QStringLiteral("exited"), qint64(m_field.exited())},
        {QStringLiteral("airborne"), qint64(m_field.air().size())},
        {QStringLiteral("top"), m_field.bar().count},
        {QStringLiteral("bottom"), m_field.floor().count},
        {QStringLiteral("windows"), windows},
        {QStringLiteral("windowShelves"), qint64(m_field.windows().size())},
        {QStringLiteral("emissionRate"), m_emissionRate},
        {QStringLiteral("wind"), m_wind},
        {QStringLiteral("massValid"), m_field.massValid()},
        {QStringLiteral("brushCalls"), qint64(m_brushCalls)},
        {QStringLiteral("lastBrushMoved"), m_lastBrushMoved},
        {QStringLiteral("totalKicked"), qint64(m_totalKicked)},
        {QStringLiteral("tickProfileSamples"), qint64(m_profileFrames)},
        {QStringLiteral("physicsUsPerFrame"), m_profileFrames ? double(m_profilePhysicsNs)/(1000*m_profileFrames) : 0},
        {QStringLiteral("objectSyncUsPerFrame"), m_profileFrames ? double(m_profileObjectsNs)/(1000*m_profileFrames) : 0},
        {QStringLiteral("inputGeometryUsPerFrame"), m_profileFrames ? double(m_profileInputNs)/(1000*m_profileFrames) : 0},
        {QStringLiteral("nativeTickUsPerFrame"), m_profileFrames ? double(m_profileTickNs)/(1000*m_profileFrames) : 0}
    };
    return QString::fromUtf8(QJsonDocument(counts).toJson(QJsonDocument::Compact));
}

QSGNode *NativeSnow::updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *)
{
    if (window()->rendererInterface()->graphicsApi() == QSGRendererInterface::Software) {
        auto *scene = static_cast<SoftwareSnowNode *>(oldNode);
        if (!scene) scene = new SoftwareSnowNode(window(), snowTexture());
        scene->sync(m_field, QSizeF(width(), height()));
        return scene;
    }
    auto *scene = static_cast<SnowScene *>(oldNode);
    if (!scene)
        scene = new SnowScene(window());
    scene->update(m_field);
    return scene;
}
