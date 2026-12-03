#pragma once

#include "SnowField.h"

#include <QImage>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QSGRenderNode>

#include <algorithm>
#include <array>
#include <map>
#include <vector>

// Draw straight into Qt Quick's existing raster target. Unlike a painted item,
// this node owns no viewport-sized image, FBO, textures or shader pipelines.
class SoftwareSnowNode final : public QSGRenderNode
{
public:
    explicit SoftwareSnowNode(QQuickWindow *window, QImage atlas)
        : m_window(window), m_atlas(std::move(atlas)) {}

    RenderingFlags flags() const override { return BoundedRectRendering; }
    QRectF rect() const override { return m_bounds; }

    void sync(const SnowField &field, const QSizeF &size)
    {
        m_bounds = QRectF(QPointF(), size);
        m_air.resize(field.air().size());
        for (std::size_t i = 0; i < m_air.size(); ++i) {
            const auto &grain = field.air()[i];
            m_air[i] = {grain.x, grain.y, grain.radius, grain.tone};
        }
        // Release a rare shatter peak only after five seconds of smaller skies.
        m_smallFrames = m_air.capacity() > 2048 && m_air.size() < m_air.capacity() / 4 ? m_smallFrames + 1 : 0;
        if (m_smallFrames >= 150) {
            std::vector<Sprite>(m_air).swap(m_air);
            m_smallFrames = 0;
        }
        if (m_revision != field.bedRevision()) {
            m_revision = field.bedRevision();
            syncBed(field.bar());
            syncBed(field.floor());
            for (const auto &bed : field.windows()) syncBed(bed);
            for (auto it = m_beds.begin(); it != m_beds.end();) {
                if (it->second.seen == m_revision) ++it;
                else it = m_beds.erase(it);
            }
        }
        markDirty(DirtyGeometry | DirtyMaterial);
    }

    void render(const RenderState *state) override
    {
        auto *painter = static_cast<QPainter *>(m_window->rendererInterface()->getResource(
            m_window, QSGRendererInterface::PainterResource));
        if (!painter) return;
        painter->save();
        if (const QRegion *clip = state->clipRegion()) painter->setClipRegion(*clip, Qt::ReplaceClip);
        painter->setTransform(matrix()->toTransform());
        painter->setOpacity(inheritedOpacity());
        paint(*painter);
        painter->restore();
    }

    // Also usable by the raster regression test; it exercises the exact render path.
    void paint(QPainter &painter) const
    {
        painter.setClipRect(m_bounds, Qt::IntersectClip);
        painter.setPen(Qt::NoPen);
        for (const auto &[id, bed] : m_beds) {
            Q_UNUSED(id);
            painter.save();
            painter.translate(bed.origin);
            painter.setRenderHint(QPainter::Antialiasing, true);
            if (!bed.body.isEmpty()) {
                QLinearGradient gradient(0, bed.body.boundingRect().top(), 0, 0);
                gradient.setColorAt(0, QColor(241, 248, 255));
                gradient.setColorAt(1, QColor(207, 224, 236));
                painter.fillPath(bed.body, gradient);
                painter.setPen(QPen(QColor(241, 248, 255, 100), .85));
                painter.drawPath(bed.contour);
                painter.setPen(Qt::NoPen);
            }
            // A settled grain is still exactly one logical pixel, with no smoothing.
            painter.setRenderHint(QPainter::Antialiasing, false);
            static const std::array<int, 4> alpha{221, 232, 244, 255};
            for (int tone = 0; tone < 4; ++tone) {
                painter.setBrush(QColor(235 + 6 * tone, 245 + 3 * tone, 255, alpha[tone]));
                const auto &rects = bed.exposed[tone];
                if (!rects.empty()) painter.drawRects(rects.data(), int(rects.size()));
            }
            painter.restore();
        }
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        for (const Sprite &grain : m_air) {
            const QRectF target(grain.x-grain.radius, grain.y-grain.radius, 2*grain.radius, 2*grain.radius);
            painter.drawImage(target, m_atlas, QRectF(grain.tone*20+2, 2, 16, 16));
        }
    }

private:
    struct Sprite { float x, y, radius; int tone; };
    struct BedSnapshot {
        QPointF origin;
        QPainterPath body, contour;
        std::array<std::vector<QRectF>, 4> exposed;
        std::uint64_t shape = ~std::uint64_t(0), seen = 0;
    };

    void syncBed(const SnowField::Bed &bed)
    {
        if (!bed.id) return;
        auto &snapshot = m_beds[bed.id];
        snapshot.origin = QPointF(bed.x, bed.y);
        snapshot.seen = m_revision;
        std::uint64_t shape = 0;
        for (const auto &chunk : bed.chunks) shape = std::max(shape, chunk.revision);
        if (snapshot.shape == shape) return;
        snapshot.shape = shape;
        snapshot.body.clear();
        snapshot.contour.clear();
        for (auto &rects : snapshot.exposed) rects.clear();
        const int columns = int(bed.columns.size());
        const auto height = [&](int column) {
            return column >= 0 && column < columns ? float(bed.columns[column].size()) : 0.0f;
        };
        const auto smooth = [&](int boundary) {
            if (boundary <= 0 || boundary > columns) return 0.0f;
            const int column = boundary - 1;
            return .2f * height(column-1) + .6f * height(column) + .2f * height(column+1);
        };
        float h0 = 0;
        bool active = false;
        float endX = 0;
        for (int i = 0; i <= columns; ++i) {
            const float h1 = smooth(i+1);
            const float x0 = i == 0 ? 0 : (i-.5f)*bed.spacing;
            const float x1 = i == columns ? bed.width : (i+.5f)*bed.spacing;
            if (h0 > 0 || h1 > 0) {
                if (!active) {
                    snapshot.body.moveTo(x0, 0);
                    snapshot.body.lineTo(x0, -h0);
                    snapshot.contour.moveTo(x0, -h0);
                    active = true;
                }
                snapshot.body.lineTo(x1, -h1);
                snapshot.contour.lineTo(x1, -h1);
                endX = x1;
            } else if (active) {
                snapshot.body.lineTo(endX, 0);
                snapshot.body.closeSubpath();
                active = false;
            }
            h0 = h1;
        }
        if (active) {
            snapshot.body.lineTo(endX, 0);
            snapshot.body.closeSubpath();
        }
        for (const auto &stack : bed.columns)
            for (int i = std::max(0, int(stack.size())-2); i < int(stack.size()); ++i) {
                const auto &grain = stack[i];
                snapshot.exposed[grain.tone].emplace_back(grain.x-.5f, grain.y-.5f, 1, 1);
            }
    }

    QQuickWindow *m_window;
    QImage m_atlas;
    QRectF m_bounds;
    std::vector<Sprite> m_air;
    std::map<std::uint64_t, BedSnapshot> m_beds;
    std::uint64_t m_revision = ~std::uint64_t(0);
    int m_smallFrames = 0;
};
