#include "SnowField.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
#include <QStringList>

namespace {
constexpr float gutter = 30.0f;
constexpr float brushRadius = 25.0f;
constexpr float ballBreakSpeed = 140.0f;
constexpr std::size_t airborneBirthLimit = 1800;
constexpr std::uint64_t grainLimit = 100000;
constexpr float referenceWidth = 1920.0f;
constexpr float maximumStep = 1.0f / 60.0f;
constexpr float maximumPackingStep = 1.0f;
constexpr float packingHeight = 1.0f;
constexpr float yieldSlope = 0.42f;
constexpr float viscosity = 3.1f;
constexpr float momentumLimit = 180.0f;
constexpr int flowBudget = 240;
constexpr std::size_t maxBalls = 32;
constexpr double unitSphereVolume = 4.1887902047863905; // 4π/3.
// The projection is 2D, but each grain represents a sphere in a virtual third dimension.
// Snow grains fill 70% of the packed ball volume, with the rest representing pores.
constexpr double ballPacking = 0.70;
constexpr float shelfBarGap = 6.0f;
constexpr float tractorSpeed = 50.0f;
constexpr float tractorBucketReach = 38.0f;
constexpr float tractorBladeHeight = 8.0f;
constexpr float tractorWheelRadius = 8.0f;
constexpr float tractorParkingOffset = 40.0f;
constexpr float tractorLiftSeconds = 0.65f;
constexpr float tractorDumpSeconds = 0.24f;
constexpr float tractorLowerSeconds = 0.48f;

struct Stroke {
    float x, y, dx, dy, lengthSquared;

    float strength(const SnowField::Grain &grain, float &offsetX) const
    {
        const float t = lengthSquared > 0
            ? std::clamp(((grain.x - x) * dx + (grain.y - y) * dy) / lengthSquared, 0.0f, 1.0f)
            : 0.0f;
        offsetX = grain.x - (x + t * dx);
        const float offsetY = grain.y - (y + t * dy);
        return std::max(0.0f, 1.0f - (offsetX * offsetX + offsetY * offsetY) / (brushRadius * brushRadius));
    }
};

SnowField::Grain inViewport(SnowField::Grain grain, const SnowField::Bed &bed)
{
    grain.x += bed.x;
    grain.y += bed.y;
    return grain;
}
}

SnowField::SnowField(std::uint32_t seed)
    : m_random(seed)
{
    m_air.reserve(airborneBirthLimit);
    m_balls.reserve(maxBalls + 1);
}

SnowField::Bed SnowField::makeBed(float x, float y, float width, float depth)
{
    Bed bed;
    bed.id = m_nextBed++;
    bed.x = x;
    bed.y = y;
    bed.width = width;
    bed.layers = std::max(0, int(depth / packingHeight));
    if (width < cellSize || bed.layers == 0)
        return bed;

    const int columns = std::max(1, int(width / cellSize));
    bed.spacing = cellSize;
    bed.columns.resize(columns);
    bed.chunks.resize((columns + columnsPerChunk - 1) / columnsPerChunk);
    bed.faces.resize(columns + 1);
    return bed;
}

void SnowField::setViewport(float width, float height, float topY)
{
    if (width == m_width && height == m_height && topY == m_topY)
        return;

    if (width != m_width || topY != m_topY) {
        release(m_bar);
        m_bar = makeBed(gutter, topY, std::max(0.0f, width - 2 * gutter), topY);
    }
    if (width != m_width || height != m_height) {
        release(m_floor, true);
        m_floor = makeBed(gutter, height, std::max(0.0f, width - 2 * gutter), height);
    }
    m_width = width;
    m_height = height;
    m_topY = topY;
    const int parkingSide = m_tractorPhase == TractorPhase::Lowering ? -m_tractor.direction : m_tractor.direction;
    const float tractorX = m_tractorPhase == TractorPhase::Driving
        ? std::clamp(m_tractor.x, -55.0f, width + tractorParkingOffset)
        : (parkingSide > 0 ? width + tractorParkingOffset : -tractorParkingOffset);
    if (m_tractor.x != tractorX || m_tractor.y != height) {
        m_tractor.x = tractorX;
        m_tractor.y = height;
        ++m_objectsRevision;
    }
    positionTractorBall(0);
    m_helperTractor.y = height;
    m_helperTractor.x = std::clamp(m_helperTractor.x, -100.0f, width + 100.0f);
    ++m_bedRevision;
}

void SnowField::setLedges(const std::vector<Ledge> &ledges)
{
    std::vector<Ledge> visible;
    for (const Ledge &ledge : ledges) {
        if (ledge.key.isEmpty() || !std::isfinite(ledge.x) || !std::isfinite(ledge.y)
            || !std::isfinite(ledge.width) || ledge.y < m_topY + shelfBarGap || ledge.y >= m_height)
            continue;
        if (ledge.x >= m_width || ledge.x + ledge.width <= 0.0f || ledge.width < cellSize)
            continue;
        if (std::any_of(visible.begin(), visible.end(), [&](const Ledge &existing) {
                return existing.key == ledge.key;
            }))
            continue;
        visible.push_back(ledge);
        if (visible.size() == maxWindowShelves)
            break;
    }
    std::sort(visible.begin(), visible.end(), [](const Ledge &left, const Ledge &right) {
        return left.y == right.y ? left.key < right.key : left.y < right.y;
    });

    std::vector<Bed> next;
    std::vector<QString> keys;
    next.reserve(visible.size());
    keys.reserve(visible.size());
    for (const Ledge &ledge : visible) {
        keys.push_back(ledge.key);
        const auto key = std::find(m_windowKeys.begin(), m_windowKeys.end(), ledge.key);
        if (key != m_windowKeys.end()) {
            Bed &old = m_windows[key - m_windowKeys.begin()];
            if (std::abs(old.width - ledge.width) < 0.25f) {
                if (old.x != ledge.x || old.y != ledge.y) {
                    for (Ball &ball : m_balls) {
                        if (ball.supportBed == old.id) {
                            ball.x += ledge.x - old.x;
                            ball.y += ledge.y - old.y;
                            ++m_objectsRevision;
                        }
                    }
                    old.x = ledge.x;
                    old.y = ledge.y;
                    ++m_bedRevision;
                }
                next.push_back(std::exchange(old, {}));
                continue;
            }
            Bed resized = makeBed(ledge.x, ledge.y, ledge.width, std::min(115.0f, ledge.y - m_topY));
            transferResize(old, resized);
            old = {};
            next.push_back(std::move(resized));
            ++m_bedRevision;
            continue;
        }
        next.push_back(makeBed(ledge.x, ledge.y, ledge.width, std::min(115.0f, ledge.y - m_topY)));
        ++m_bedRevision;
    }
    for (Bed &bed : m_windows) {
        if (bed.id != 0) {
            release(bed);
            ++m_bedRevision;
        }
    }
    m_windows = std::move(next);
    m_windowKeys = std::move(keys);
}

void SnowField::transferResize(const Bed &before, Bed &after)
{
    const float deltaY = after.y - before.y;
    for (const auto &column : before.columns) {
        for (Grain grain : column) {
            const float x = before.x + grain.x;
            if (!after.columns.empty() && x >= after.x && x < after.x + after.width) {
                const int target = std::min(int(after.columns.size()) - 1, int((x - after.x) / after.spacing));
                if (int(after.columns[target].size()) < after.layers) {
                    grain.jitterX = x - after.x - (target + 0.5f) * after.spacing;
                    put(after, target, grain);
                    continue;
                }
            }
            grain.x = x;
            grain.y += after.y;
            launch(grain, (sample() - 0.5f) * 25.0f, 28.0f + sample() * 35.0f);
        }
    }
    for (Ball &ball : m_balls) {
        if (ball.supportBed == before.id && ball.x >= after.x && ball.x < after.x + after.width) {
            ball.supportBed = after.id;
            ball.y += deltaY;
            ++m_objectsRevision;
        }
    }
}

void SnowField::setWind(float wind)
{
    if (std::isfinite(wind))
        m_wind = std::clamp(wind, -100.0f, 100.0f);
}

void SnowField::setTractorEnabled(bool enabled)
{
    if (m_tractor.enabled != enabled) {
        m_tractor.enabled = enabled;
        m_tractor.speed = enabled && m_tractorPhase == TractorPhase::Driving && m_width > 0 ? tractorSpeed : 0;
        ++m_objectsRevision;
    }
}

void SnowField::setTractorPointer(float x, float y)
{
    if (std::isfinite(x) && std::isfinite(y)) { m_pointerX = x; m_pointerY = y; }
}

void SnowField::setTractorAction(const QString &requested)
{
    static const QStringList allowed = {"work", "engineOff", "home", "strike", "chase", "dump", "pile",
        "lunch", "reinforcement", "slow", "avoid", "breakdown", "patrol", "horn", "complaint", "sick"};
    const QString action = allowed.contains(requested) ? requested : QStringLiteral("work");
    if (action == m_tractorAction) return;
    const QString previous = m_tractorAction;
    m_tractorAction = action;
    m_actionElapsed = 0;
    m_tractorPhase = TractorPhase::Driving;
    m_tractorPhaseElapsed = 0;
    m_tractor.dumping = false;
    m_tractor.lift = 0;
    if (previous == QStringLiteral("reinforcement") || action == QStringLiteral("home"))
        m_helperLeaving = true;
    // A promised stoppage always happens in view, not at the off-screen turnaround.
    if (action != QStringLiteral("home") && action != QStringLiteral("work"))
        m_tractor.x = std::clamp(m_tractor.x, 45.0f, std::max(45.0f, m_width - 45.0f));
    m_tractor.y = m_height;
    if (action == QStringLiteral("home")) m_tractor.direction = m_tractor.x < m_width * .5f ? -1 : 1;
    if (action == QStringLiteral("pile")) collectTractor(0, m_width);
    if (action == QStringLiteral("dump") || action == QStringLiteral("pile")) {
        if (Ball *ball = findBall(m_tractor.ballId)) {
            if (action == QStringLiteral("pile")) {
                ball->x = std::clamp(m_pointerX, 40.0f, std::max(40.0f, m_width - 40.0f));
                ball->y = m_height - ball->radius - 8;
            }
            breakBall(*ball, 190);
        }
        m_tractor.ballId = 0;
    } else if (action == QStringLiteral("chase") || action == QStringLiteral("patrol")) {
        const auto dumped = m_tractor.dumped;
        releaseTractorBall();
        m_tractor.dumped = dumped;
    }
    if (action == QStringLiteral("reinforcement") && !m_helperTractor.enabled) {
        m_helperTractor.enabled = true;
        m_helperTractor.x = m_width + 55;
        m_helperTractor.y = m_height;
        m_helperTractor.direction = -1;
        m_helperPhase = TractorPhase::Driving;
        m_helperPhaseElapsed = 0;
        m_helperLeaving = false;
    }
    if (action == QStringLiteral("reinforcement")) m_helperLeaving = false;
    if (action == QStringLiteral("work")) {
        if(previous == QStringLiteral("home")) {
            if(m_tractor.x < 0) m_tractor.direction = 1;
            else if(m_tractor.x > m_width) m_tractor.direction = -1;
        }
        m_tractor.x = std::clamp(m_tractor.x, -45.0f, m_width + 45);
        m_tractor.y = m_height;
    }
    positionTractorBall(0);
    ++m_objectsRevision;
}

float SnowField::sample()
{
    return float(m_random() >> 8) * (1.0f / 16777216.0f);
}

void SnowField::spawn(float x, float y, bool seeded)
{
    Grain grain;
    grain.id = ++m_spawned;
    grain.x = x;
    grain.y = y;
    grain.vx = m_wind + (sample() - 0.5f) * 24.0f;
    grain.fallSpeed = 96.0f + sample() * 83.0f;
    grain.vy = seeded ? grain.fallSpeed : grain.fallSpeed * (0.62f + sample() * 0.26f);
    grain.radius = 1.40f + sample() * 0.50f;
    grain.phase = sample() * 6.2831853f;
    grain.jitterX = (sample() - 0.5f) * (cellSize * 0.82f);
    grain.jitterY = (sample() - 0.5f) * 3.16f;
    grain.tone = std::uint8_t(sample() * 4);
    grain.catchesBar = y < m_topY - grain.radius && sample() < 0.45f;
    m_air.push_back(grain);
}

void SnowField::seedSky(float emissionRate)
{
    if (m_seeded || m_width <= 0 || m_height <= 0 || emissionRate <= 0)
        return;
    m_seeded = true;
    const float estimatedAirborne = emissionRate * (m_width / referenceWidth) * m_height / 175.0f;
    const int count = int(std::min(float(airborneBirthLimit), estimatedAirborne));
    float clusterX = 0, clusterY = 0;
    int clusterRemaining = 0;
    for (int i = 0; i < count; ++i) {
        if (clusterRemaining == 0) {
            clusterX = sample() * m_width;
            clusterY = sample() * m_height;
            clusterRemaining = sample() < 0.27f ? 2 + int(sample() * 5) : 1;
        }
        const float x = std::clamp(clusterX + (sample() - 0.5f) * 68.0f, 0.0f, m_width);
        const float y = std::clamp(clusterY + (sample() - 0.5f) * 52.0f, 0.0f, m_height);
        spawn(x, y, true);
        --clusterRemaining;
    }
}

void SnowField::emitSnow(float seconds, float emissionRate)
{
    m_emissionCredit += emissionRate * m_width / referenceWidth * seconds;
    while (m_emissionCredit >= 1.0f) {
        if (m_air.size() >= airborneBirthLimit || m_spawned - m_exited >= grainLimit) {
            m_emissionCredit = 0;
            return;
        }
        if (m_clusterRemaining == 0) {
            m_clusterX = sample() * m_width;
            m_clusterRemaining = sample() < 0.25f ? 2 + int(sample() * 5) : 1;
        }
        const float x = std::clamp(m_clusterX + (sample() - 0.5f) * 74.0f, 0.0f, m_width);
        spawn(x, -2.0f - sample() * 41.0f, false);
        --m_clusterRemaining;
        m_emissionCredit -= 1.0f;
    }
}

void SnowField::advance(float seconds, float emissionRate)
{
    if (m_width <= 0 || m_height <= 0 || !std::isfinite(seconds) || seconds <= 0)
        return;

    const int steps = std::max(1, int(std::ceil(seconds / maximumStep)));
    const float dt = seconds / steps;
    for (int n = 0; n < steps; ++n) {
        emitSnow(dt, emissionRate);
        step(dt);
    }
}

void SnowField::step(float dt)
{
    ++m_flowStep;
    m_time = std::fmod(m_time + dt, 6283.1853f);
    const float drag = 1.0f - 0.62f * dt;
    const float breeze = m_wind + 7.0f * std::sin(m_time * 0.28f);
    std::size_t active = 0;
    for (Grain &grain : m_air) {
        const float oldY = grain.y;
        if (grain.kicked) {
            grain.vx = grain.vx * drag + m_wind * (0.12f * dt);
            grain.vy = std::min(570.0f, grain.vy + 570.0f * dt);
        } else {
            const float flutter = 19.0f * std::sin(m_time * 1.67f + grain.phase + grain.y * 0.008f);
            grain.vx += (breeze + flutter - grain.vx) * (0.70f * dt);
            grain.vy = std::min(grain.fallSpeed, grain.vy + 38.0f * dt);
        }
        grain.x += grain.vx * dt;
        grain.y += grain.vy * dt;
        if (!grain.kicked && (grain.x < 0 || grain.x >= m_width))
            grain.x -= m_width * std::floor(grain.x / m_width);
        if (grain.y > m_height + 12.0f) {
            ++m_exited;
            continue;
        }

        bool settled = false;
        if (grain.vy >= 0 && !grain.bypassShelves) {
            if (grain.catchesBar)
                settled = land(grain, m_bar, oldY, false);
            for (Bed &bed : m_windows) {
                if (settled)
                    break;
                if (grain.y + grain.radius < bed.y - bed.layers * maximumPackingStep)
                    continue;
                settled = land(grain, bed, oldY, false);
            }
        }
        if (!settled && grain.vy >= 0)
            settled = land(grain, m_floor, oldY, true);
        if (!settled) {
            if (&m_air[active] != &grain)
                m_air[active] = grain;
            ++active;
        }
    }
    m_air.resize(active);
    flow(m_bar, dt, false);
    flow(m_floor, dt, true);
    for (Bed &bed : m_windows)
        flow(bed, dt, false);
    advanceTractor(dt);
    advanceHelperTractor(dt);
    advanceBalls(dt);
}

bool SnowField::land(Grain &grain, Bed &bed, float oldY, bool floor)
{
    if (bed.columns.empty() || grain.x < bed.x || grain.x >= bed.x + bed.width
        || oldY - grain.radius > bed.y)
        return false;

    const int column = std::min(int(bed.columns.size()) - 1, int((grain.x - bed.x) / bed.spacing));
    const float surfaceY = bed.y + surface(bed, column);
    if (grain.y + grain.radius < surfaceY || (!floor && oldY - grain.radius > surfaceY))
        return false;
    if (floor && grain.kicked && grain.bounces < 2 && grain.vy > 30.0f) {
        grain.y = surfaceY - grain.radius - 0.1f;
        grain.vy *= -0.26f;
        grain.vx *= 0.74f;
        ++grain.bounces;
        return false;
    }

    if (int(bed.columns[column].size()) >= bed.layers) {
        if (floor) {
            // A full column deflects this grain along the exposed surface.
            grain.y = surfaceY - grain.radius - 0.1f;
            grain.vx += grain.x < m_width * 0.5f ? -20.0f : 20.0f;
            grain.vy = -35.0f;
            grain.kicked = true;
        }
        return false;
    }
    put(bed, column, grain);
    return true;
}

void SnowField::touch(Bed &bed, int column, int difference)
{
    bed.count += difference;
    Chunk &chunk = bed.chunks[column / columnsPerChunk];
    chunk.count += difference;
    chunk.revision = ++m_bedRevision;
    enqueue(bed, column);
    enqueue(bed, column + 1);
}

void SnowField::enqueue(Bed &bed, int face)
{
    if (!bed.faces[face].queued) {
        bed.faces[face].queued = true;
        bed.unsettled.push_back(face);
    }
}

float SnowField::surface(const Bed &bed, int column) const
{
    const auto &stack = bed.columns[column];
    return -float(stack.size());
}

void SnowField::flow(Bed &bed, float dt, bool drains)
{
    const int columns = int(bed.columns.size());
    const int faces = std::min(flowBudget, int(bed.unsettled.size()));
    const float damping = 1.0f - viscosity * dt;
    const float yield = bed.spacing * yieldSlope;

    for (int index = 0; index < faces; ++index) {
        const int face = bed.unsettled.front();
        bed.unsettled.pop_front();
        Flow &state = bed.faces[face];
        state.queued = false;
        state.momentum *= damping;
        if (std::abs(state.momentum) > 2.5f)
            enqueue(bed, face);
        else
            state.momentum = 0;

        const bool edge = face == 0 || face == columns;
        if (edge && (!drains || std::abs(state.momentum) < 12.0f)) {
            state.credit = 0;
            continue;
        }

        // Across a steep face, pressure adds downhill flux. Enough horizontal momentum
        // can also drive an uphill transfer, piling snow at the front of the stroke.
        const float heightDifference = edge ? 0.0f : surface(bed, face) - surface(bed, face - 1);
        const float pressure = (heightDifference - std::clamp(heightDifference, -yield, yield)) * 20.0f;
        const float speed = std::clamp(state.momentum + pressure, -momentumLimit, momentumLimit);
        const int direction = speed > 0 ? 1 : -1;
        const int source = direction > 0 ? face - 1 : face;
        const int target = source + direction;
        if (source < 0 || source >= columns || bed.columns[source].empty() || std::abs(speed) < 1.0f) {
            state.credit = 0;
            continue;
        }

        if (state.credit * speed < 0)
            state.credit = 0;
        auto &stack = bed.columns[source];
        const float impulse = state.momentum * direction;
        const float shear = std::clamp(impulse / 110.0f, 0.0f, 1.0f);
        const float mobileLayers = 1.0f + shear * std::min(3.2f, float(stack.size()) * 0.65f);
        state.credit = std::clamp(state.credit + speed * dt / bed.spacing * mobileLayers, -3.0f, 3.0f);
        const float head = std::max(0.0f, impulse - 17.0f) * 0.073f;
        while (!stack.empty()) {
            int level = int(stack.size()) - 1;
            // A fast stroke carries a shallow layer beneath the exposed surface as well.
            const int subsurface = impulse > 45.0f ? std::max(0, level - 4) : level;
            while (stack[level].lastFlowStep == m_flowStep && level > subsurface)
                --level;
            const Grain &grain = stack[level];
            if (!edge) {
                const int targetLevel = int(bed.columns[target].size());
                Grain candidate = grain;
                position(candidate, bed, target, targetLevel);
                if (targetLevel >= bed.layers || candidate.y - grain.y + head < yield) {
                    state.credit = 0;
                    break;
                }
            }
            if (std::abs(state.credit) < 1.0f || grain.lastFlowStep == m_flowStep) {
                enqueue(bed, face);
                break;
            }

            Grain moving = grain;
            moving.lastFlowStep = m_flowStep;
            for (int above = level + 1; above < int(stack.size()); ++above) {
                stack[above - 1] = stack[above];
                position(stack[above - 1], bed, source, above - 1);
            }
            stack.pop_back();
            touch(bed, source, -1);
            state.credit -= direction;
            if (edge) {
                moving = inViewport(moving, bed);
                moving.x = direction < 0 ? bed.x - 0.4f : bed.x + bed.width + 0.4f;
                moving.y = bed.y - moving.radius;
                launch(moving, speed, 24.0f);
            } else {
                put(bed, target, moving);
                Flow &next = bed.faces[face + direction];
                next.momentum += std::max(0.0f, (state.momentum - next.momentum) * direction) * direction * 0.22f;
                state.momentum *= 0.95f;
            }
        }
    }
}

void SnowField::put(Bed &bed, int column, Grain grain)
{
    auto &stack = bed.columns[column];
    position(grain, bed, column, int(stack.size()));
    grain.vx = 0;
    grain.vy = 0;
    stack.push_back(grain);
    touch(bed, column, 1);
}

void SnowField::position(Grain &grain, const Bed &bed, int column, int level) const
{
    // Resting snow is compacted onto a true one-pixel raster. Keep the original
    // physical radius for 3D snowball volume and airborne drawing.
    grain.x = (column + 0.5f) * bed.spacing;
    grain.y = -(level + 0.5f);

}

void SnowField::launch(Grain grain, float vx, float vy)
{
    grain.vx = vx;
    grain.vy = vy;
    grain.bounces = 0;
    grain.kicked = true;
    grain.bypassShelves = true;
    m_air.push_back(grain);
}

void SnowField::release(Bed &bed, bool bottom)
{
    for (auto &stack : bed.columns) {
        for (const Grain &grain : stack)
            launch(inViewport(grain, bed), (sample() - 0.5f) * 55.0f,
                   bottom ? -65.0f : 23.0f + sample() * 70.0f);
    }
}

SnowField::Ball *SnowField::findBall(std::uint64_t id)
{
    const auto ball = std::find_if(m_balls.begin(), m_balls.end(), [id](const Ball &entry) { return entry.id == id; });
    return ball == m_balls.end() ? nullptr : &*ball;
}

const SnowField::Bed *SnowField::findBed(std::uint64_t id) const
{
    if (id == 0)
        return nullptr;
    if (m_floor.id == id)
        return &m_floor;
    if (m_bar.id == id)
        return &m_bar;
    const auto bed = std::find_if(m_windows.begin(), m_windows.end(), [id](const Bed &entry) { return entry.id == id; });
    return bed == m_windows.end() ? nullptr : &*bed;
}

float SnowField::shelfHeight(const Bed &bed, float x) const
{
    if (bed.columns.empty() || x < bed.x || x >= bed.x + bed.width)
        return bed.y;
    const int column = std::min(int(bed.columns.size()) - 1, int((x - bed.x) / bed.spacing));
    return bed.y + surface(bed, column);
}

bool SnowField::grabBall(float x, float y)
{
    if (!std::isfinite(x) || !std::isfinite(y) || m_heldBall != 0)
        return false;
    Ball *hit = nullptr;
    float nearest = std::numeric_limits<float>::infinity();
    for (Ball &ball : m_balls) {
        const float distance = std::hypot(ball.x - x, ball.y - y);
        if (distance <= ball.radius + 4 && distance < nearest) {
            nearest = distance;
            hit = &ball;
        }
    }
    if (!hit)
        return false;

    stopRolling();
    if (m_tractor.ballId == hit->id) {
        m_tractor.ballId = 0;
        ++m_tractorThefts;
    }
    if (m_helperTractor.ballId == hit->id) {
        m_helperTractor.ballId = 0;
        ++m_tractorThefts;
    }
    m_heldBall = hit->id;
    m_grabX = hit->x - x;
    m_grabY = hit->y - y;
    hit->held = true;
    hit->resting = hit->rolling = false;
    hit->supportBall = hit->supportBed = 0;
    hit->vx = hit->vy = 0;
    ++m_objectsRevision;
    return true;
}

void SnowField::dragBall(float x, float y, float seconds)
{
    Ball *ball = findBall(m_heldBall);
    if (!ball || !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(seconds))
        return;
    const float radiusX = std::min(ball->radius, m_width * 0.5f);
    const float radiusY = std::min(ball->radius, m_height * 0.5f);
    ball->x = std::clamp(x + m_grabX, radiusX, m_width - radiusX);
    ball->y = std::clamp(y + m_grabY, radiusY, m_height - radiusY);
    ++m_objectsRevision;
}

void SnowField::releaseBall(float vx, float vy)
{
    Ball *ball = findBall(m_heldBall);
    if (!ball)
        return;
    m_heldBall = 0;
    ball->held = false;
    ball->vx = std::isfinite(vx) ? std::clamp(vx, -1350.0f, 1350.0f) : 0.0f;
    ball->vy = std::isfinite(vy) ? std::clamp(vy, -950.0f, 950.0f) : 0.0f;
    ++m_objectsRevision;
}

void SnowField::stopRolling()
{
    if (Ball *ball = findBall(m_rollingBall)) {
        ball->rolling = false;
        ball->resting = true;
        ball->vx = 0;
        ++m_objectsRevision;
    }
    m_rollingBall = 0;
}

int SnowField::rollSnow(float x, float y, float oldX, float oldY, float seconds)
{
    Bed &bed = m_floor;
    const float dx = x - oldX, dy = y - oldY;
    const float maximumTravel = 110.0f + 1700.0f * std::clamp(seconds, 0.0f, 0.4f);
    if (bed.columns.empty() || m_heldBall || std::hypot(dx, dy) > maximumTravel) {
        stopRolling();
        return 0;
    }
    if (std::abs(dx) < 0.001f) {
        if (y + brushRadius < shelfHeight(bed, x) || y - brushRadius > bed.y)
            stopRolling();
        return 0;
    }

    Ball *ball = findBall(m_rollingBall);
    if (ball && std::abs(ball->x - oldX) > ball->radius + brushRadius) {
        stopRolling();
        ball = nullptr;
    }
    if (!ball) {
        float nearest = std::numeric_limits<float>::infinity();
        for (Ball &existing : m_balls) {
            const float gap = std::abs(existing.x - oldX);
            if (existing.id != m_tractor.ballId && existing.id != m_helperTractor.ballId && existing.resting && existing.supportBed == bed.id
                && gap < existing.radius + brushRadius
                && gap < nearest && std::abs(oldY - (existing.y + existing.radius)) <= brushRadius) {
                ball = &existing;
                nearest = gap;
            }
        }
    }
    if (!ball && m_balls.size() >= maxBalls)
        return 0;

    // The projection of the ground contact traces a strip through complete pile columns.
    const float start = std::clamp(ball ? ball->x : oldX, 0.0f, m_width);
    const float target = std::clamp(x, 0.0f, m_width);
    const float length = std::abs(target - start);
    if (length < 0.001f)
        return 0;
    const int direction = target > start ? 1 : -1;
    float obstacle = std::numeric_limits<float>::infinity();
    for (const Ball &other : m_balls) {
        const float ahead = direction * (other.x - start);
        if ((ball && other.id == ball->id) || other.id == m_tractor.ballId || other.id == m_helperTractor.ballId || other.held
            || other.supportBed != bed.id || ahead <= 0)
            continue;
        obstacle = std::min(obstacle, ahead - other.radius);
    }
    const auto howFar = [&](float radius) { return std::clamp(obstacle - radius, 0.0f, length); };
    float reached = howFar(ball ? ball->radius : 0.0f);
    if (reached <= 0)
        return 0;

    const float floorAtEnd = shelfHeight(bed, start + direction * reached);
    const bool endNearFloor = y >= floorAtEnd - brushRadius && y <= bed.y + brushRadius;
    const int last = int(bed.columns.size()) - 1;
    const auto columnAt = [&](float point) {
        return int(std::clamp((point - bed.x) / bed.spacing, 0.0f, float(last)));
    };
    const auto pointerHeight = [&](float distance) {
        const float t = std::clamp((start + direction * distance - oldX) / dx, 0.0f, 1.0f);
        return oldY + dy * t;
    };
    int picked = 0;
    float lastContact = 0;
    const int lastColumn = columnAt(start + direction * reached);
    for (int column = columnAt(start); column != lastColumn + direction; column += direction) {
        const float left = bed.x + column * bed.spacing;
        const float right = left + bed.spacing;
        const float near = std::max(0.0f, direction > 0 ? left - start : start - right);
        const float far = std::min(reached, direction > 0 ? right - start : start - left);
        if (far < near)
            continue;
        auto &stack = bed.columns[column];
        if (stack.empty())
            continue;
        const float nearY = pointerHeight(near), farY = pointerHeight(far);
        const float top = bed.y + surface(bed, column) - brushRadius;
        const float bottom = bed.y + brushRadius;
        if (std::max(nearY, farY) < top || std::min(nearY, farY) > bottom)
            continue;

        if (!ball) {
            ball = &m_balls.emplace_back();
            ball->id = m_nextObject++;
            ball->x = start;
        }
        picked += packColumn(bed, column, *ball);
        reached = howFar(ball->radius);
        lastContact = far;
        if (farY < top || farY > bottom) {
            const float edgeY = std::clamp(farY, top, bottom);
            lastContact = near + (far - near) * (edgeY - nearY) / (farY - nearY);
        }
    }

    if (!ball || (picked == 0 && !endNearFloor)) {
        stopRolling();
        return 0;
    }
    const float destination = start + direction * (endNearFloor ? reached : std::min(reached, lastContact));
    ball->angle = std::fmod(ball->angle + (destination - ball->x) / std::max(1.0f, ball->radius), 6.2831853f);
    ball->x = destination;
    ball->y = shelfHeight(bed, destination) - ball->radius;
    ball->vx = 0;
    ball->vy = 0;
    ball->rolling = endNearFloor;
    ball->resting = !endNearFloor;
    ball->supportBall = 0;
    ball->supportBed = bed.id;
    m_rollingBall = endNearFloor ? ball->id : 0;
    m_rollSeconds = 0.15f;
    ++m_objectsRevision;
    return picked;
}

int SnowField::packColumn(Bed &bed, int column, Ball &ball)
{
    auto &stack = bed.columns[column];
    const int count = int(stack.size());
    for (const Grain &grain : stack) {
        const double radius = grain.radius;
        ball.compactedVolume += unitSphereVolume * radius * radius * radius / ballPacking;
    }
    ball.grains.insert(ball.grains.end(), stack.begin(), stack.end());
    stack.clear();
    touch(bed, column, -count);
    ball.radius = float(std::cbrt(ball.compactedVolume / unitSphereVolume));
    return count;
}

void SnowField::collectTractor(float from, float to)
{
    Bed &bed = m_floor;
    const float left = std::min(from, to) - bed.x;
    const float right = std::max(from, to) - bed.x;
    if (bed.count == 0 || right < 0 || left >= bed.width)
        return;
    const int last = int(bed.columns.size()) - 1;
    const int firstColumn = int(std::clamp(left / bed.spacing, 0.0f, float(last)));
    const int lastColumn = int(std::clamp(right / bed.spacing, 0.0f, float(last)));
    Ball *ball = findBall(m_tractor.ballId);
    for (int column = firstColumn; column <= lastColumn; ++column) {
        if (bed.columns[column].empty())
            continue;
        if (!ball) {
            if (m_balls.size() >= maxBalls + 1)
                return;
            ball = &m_balls.emplace_back();
            ball->id = m_nextObject++;
            m_tractor.ballId = ball->id;
        }
        packColumn(bed, column, *ball);
    }
}

void SnowField::mergeTractorBalls(float from, float to)
{
    const int direction = m_tractor.direction;
    const float start = from * direction, end = to * direction;
    for (;;) {
        Ball *pushed = findBall(m_tractor.ballId);
        const float radius = pushed ? pushed->radius : 0.0f;
        auto nearest = m_balls.end();
        float nearestX = std::numeric_limits<float>::infinity();
        for (auto ball = m_balls.begin(); ball != m_balls.end(); ++ball) {
            const float x = ball->x * direction;
            if (ball->id == m_tractor.ballId || x < start || x >= nearestX || ball->held || ball->rolling
                || !ball->resting || ball->supportBed != m_floor.id || ball->supportBall)
                continue;

            // Project both balls to the floor contact plane. For two spheres resting on it,
            // their horizontal center distance at contact is 2 sqrt(r1 * r2).
            const float bladeGap = std::max(0.0f, ball->radius - tractorBladeHeight);
            const float contact = pushed ? 2 * std::sqrt(radius * ball->radius)
                                         : std::sqrt(ball->radius * ball->radius - bladeGap * bladeGap);
            if (x > end + radius + contact)
                continue;
            if (std::any_of(m_balls.begin(), m_balls.end(), [&](const Ball &upper) { return upper.supportBall == ball->id; }))
                continue;
            nearest = ball;
            nearestX = x;
        }
        if (nearest == m_balls.end())
            return;
        if (!pushed) {
            m_tractor.ballId = nearest->id;
        } else {
            pushed->grains.insert(pushed->grains.end(), nearest->grains.begin(), nearest->grains.end());
            pushed->compactedVolume += nearest->compactedVolume;
            pushed->radius = float(std::cbrt(pushed->compactedVolume / unitSphereVolume));
            m_balls.erase(nearest);
        }
    }
}

void SnowField::positionTractorBall(float displacement)
{
    if (!m_tractor.ballId)
        return;
    Ball *ball = findBall(m_tractor.ballId);
    if (!ball) {
        m_tractor.ballId = 0;
        ++m_objectsRevision;
        return;
    }
    ball->x = m_tractor.x + m_tractor.direction * (tractorBucketReach + ball->radius);
    ball->y = m_tractor.y - ball->radius;
    ball->angle = std::fmod(ball->angle + displacement / std::max(1.0f, ball->radius), 6.2831853f);
    ball->vx = ball->vy = 0;
    ball->supportBed = m_floor.id;
    ball->supportBall = 0;
    ball->rolling = true;
    ball->resting = false;
}

void SnowField::releaseTractorBall()
{
    if (Ball *ball = findBall(m_tractor.ballId)) {
        ball->rolling = false;
        ball->resting = false;
        ball->supportBed = 0;
        ball->vx = m_tractor.direction * tractorSpeed;
        ball->vy = 20;
        m_tractor.dumped += ball->grains.size();
    }
    m_tractor.ballId = 0;
}

void SnowField::advanceTractor(float dt)
{
    if (!m_tractor.enabled) return;
    m_actionElapsed += dt;
    const QString &a = m_tractorAction;
    if (a == QStringLiteral("work") || a == QStringLiteral("slow") || a == QStringLiteral("reinforcement")) {
        advanceTractorDriving(dt);
        return;
    }
    Tractor &t = m_tractor;
    const float oldX = t.x, oldY = t.y;
    if (a == QStringLiteral("home")) {
        t.x += t.direction * (3.5f * tractorSpeed) * dt;
        t.x = std::clamp(t.x, -100.0f, m_width + 100);
    } else if (a == QStringLiteral("chase") || a == QStringLiteral("patrol")) {
        const float tx = a == QStringLiteral("chase") ? std::clamp(m_pointerX, 40.0f, std::max(40.0f,m_width-40))
            : m_width * (.5f + .42f * std::sin(m_actionElapsed * 1.1f));
        const float ty = a == QStringLiteral("chase") ? std::clamp(m_pointerY+30, 80.0f, std::max(80.0f,m_height))
            : m_height * (.62f + .27f * std::cos(m_actionElapsed * 1.3f));
        const float dx = tx-t.x, dy = ty-t.y, distance = std::hypot(dx,dy);
        const float fraction = distance > .01f ? std::min(1.0f, (2.45f * tractorSpeed) * dt / distance) : 0;
        t.x += dx*fraction; t.y += dy*fraction;
        if (std::abs(dx)>1) t.direction = dx>0 ? 1 : -1;
        t.lift = .5f + .5f * std::sin(m_actionElapsed * 12);
    } else if (a == QStringLiteral("avoid")) {
        if (std::hypot(m_pointerX-t.x,m_pointerY-t.y)<230) {
            t.direction = m_pointerX < t.x ? 1 : -1;
            t.x = std::clamp(t.x + t.direction * tractorSpeed * 1.3f * dt, 40.0f, std::max(40.0f,m_width-40));
        }
    } else {
        // Parked actions share one engine state; visual props distinguish strike/lunch/repair.
        t.lift = a == QStringLiteral("dump") || a == QStringLiteral("pile")
            ? std::min(1.0f,m_actionElapsed*2) : 0;
    }
    t.speed = std::hypot(t.x-oldX,t.y-oldY) / std::max(.001f,dt);
    t.wheelAngle = std::fmod(t.wheelAngle+(t.x-oldX)/tractorWheelRadius,6.2831853f);
    positionTractorBall(t.x-oldX);
    ++m_objectsRevision;
}

void SnowField::advanceHelperTractor(float dt)
{
    if (!m_tractor.enabled || !m_helperTractor.enabled) return;
    // Run the same collector for the second vehicle with its own trip and bucket state.
    std::swap(m_tractor,m_helperTractor);
    std::swap(m_tractorPhase,m_helperPhase);
    std::swap(m_tractorPhaseElapsed,m_helperPhaseElapsed);
    if (m_helperLeaving) {
        const float dx = m_tractor.direction * tractorSpeed * dt;
        m_tractor.x += dx;
        m_tractor.wheelAngle = std::fmod(m_tractor.wheelAngle+dx/tractorWheelRadius,6.2831853f);
        positionTractorBall(dx);
        if (m_tractor.x < -85 || m_tractor.x > m_width+85) {
            releaseTractorBall();
            m_tractor.enabled = false;
        }
    } else {
        advanceTractorDriving(dt);
    }
    std::swap(m_tractor,m_helperTractor);
    std::swap(m_tractorPhase,m_helperPhase);
    std::swap(m_tractorPhaseElapsed,m_helperPhaseElapsed);
    ++m_objectsRevision;
}

void SnowField::advanceTractorDriving(float dt)
{
    Tractor &tractor = m_tractor;
    if (!tractor.enabled)
        return;

    switch (m_tractorPhase) {
    case TractorPhase::Driving: {
        const float edge = tractor.direction > 0 ? m_width + tractorParkingOffset : -tractorParkingOffset;
        const float oldX = tractor.x;
        const float speed = m_tractorAction == QStringLiteral("slow") ? tractorSpeed * .5f : tractorSpeed;
        const float displacement = tractor.direction * speed * dt;
        tractor.x = tractor.direction > 0 ? std::min(edge, oldX + displacement) : std::max(edge, oldX + displacement);
        tractor.speed = speed;
        const float reach = tractor.direction * tractorBucketReach;
        if (tractor.x != oldX) {
            // Only the driven bucket track collects snow. Growth can move the ball center ahead of it.
            collectTractor(oldX + reach, tractor.x + reach);
            mergeTractorBalls(oldX + reach, tractor.x + reach);
            tractor.wheelAngle = std::fmod(tractor.wheelAngle + (tractor.x - oldX) / tractorWheelRadius, 6.2831853f);
            positionTractorBall(tractor.x - oldX);
        }
        if (tractor.x == edge) {
            tractor.speed = 0;
            tractor.dumping = true;
            m_tractorPhase = TractorPhase::Lifting;
            m_tractorPhaseElapsed = 0;
        }
        break;
    }
    case TractorPhase::Lifting:
        m_tractorPhaseElapsed += dt;
        tractor.lift = std::min(1.0f, m_tractorPhaseElapsed / tractorLiftSeconds);
        if (tractor.lift == 1) {
            releaseTractorBall();
            m_tractorPhase = TractorPhase::Dumping;
            m_tractorPhaseElapsed = 0;
        }
        break;
    case TractorPhase::Dumping:
        m_tractorPhaseElapsed += dt;
        if (m_tractorPhaseElapsed >= tractorDumpSeconds) {
            ++tractor.trips;
            tractor.direction = -tractor.direction;
            tractor.dumping = false;
            m_tractorPhase = TractorPhase::Lowering;
            m_tractorPhaseElapsed = 0;
        }
        break;
    case TractorPhase::Lowering:
        m_tractorPhaseElapsed += dt;
        tractor.lift = std::max(0.0f, 1.0f - m_tractorPhaseElapsed / tractorLowerSeconds);
        if (tractor.lift == 0) {
            tractor.speed = tractorSpeed;
            m_tractorPhase = TractorPhase::Driving;
        }
        break;
    }
    ++m_objectsRevision;
}

void SnowField::breakBall(Ball &ball, float impactSpeed)
{
    // Reuse the original grains: impact unpacks the sphere rather than creating particles.
    const float spread = std::min(190.0f, 40.0f + impactSpeed * .18f);
    const float burst = std::min(210.0f, 65.0f + impactSpeed * .20f);
    m_air.reserve(m_air.size() + ball.grains.size());
    for (Grain grain : ball.grains) {
        const float angle = sample() * 6.2831853f;
        const float distance = std::sqrt(sample()) * ball.radius * .85f;
        grain.x = ball.x + std::cos(angle) * distance;
        grain.y = std::min(ball.y + std::sin(angle) * distance,
                           ball.y + ball.radius - grain.radius - .25f);
        launch(grain, ball.vx * .28f + (sample() * 2 - 1) * spread,
               -burst * (.50f + sample() * .50f));
    }
    if (m_rollingBall == ball.id) m_rollingBall = 0;
    if (m_heldBall == ball.id) m_heldBall = 0;
    ball.grains.clear();
    ball.compactedVolume = 0;
    ++m_objectsRevision;
}

void SnowField::advanceBalls(float dt)
{
    if (m_balls.empty())
        return;
    if (m_rollingBall && (m_rollSeconds -= dt) <= 0)
        stopRolling();

    for (Ball &ball : m_balls) {
        if (ball.held || ball.rolling || ball.grains.empty())
            continue;
        if (ball.resting) {
            if (Ball *support = findBall(ball.supportBall); support && support->resting && !support->grains.empty()) {
                const float top = support->y - support->radius - ball.radius;
                if (ball.x != support->x || ball.y != top) {
                    ball.x = support->x;
                    ball.y = top;
                    ++m_objectsRevision;
                }
                continue;
            }
            if (const Bed *bed = findBed(ball.supportBed); bed &&
                ((bed == &m_floor && ball.x >= 0 && ball.x <= m_width)
                 || (ball.x >= bed->x && ball.x < bed->x + bed->width))) {
                const float top = shelfHeight(*bed, ball.x) - ball.radius;
                if (top - ball.y <= 6.0f) {
                    if (ball.y != top) {
                        ball.y = top;
                        ++m_objectsRevision;
                    }
                    continue;
                }
            }
            ball.resting = false;
            ball.supportBall = ball.supportBed = 0;
        }

        const float oldX = ball.x, oldY = ball.y;
        ball.vx *= 1.0f - 0.24f * dt;
        ball.vy = std::min(980.0f, ball.vy + 720.0f * dt);
        ball.x += ball.vx * dt;
        ball.y += ball.vy * dt;
        if (ball.x + ball.radius < 0 || ball.x - ball.radius > m_width || ball.y + ball.radius < 0
            || ball.y - ball.radius > m_height) {
            m_exited += ball.grains.size();
            ball.grains.clear();
            ++m_objectsRevision;
            continue;
        }

        const Bed *ground = ball.x >= 0 && ball.x <= m_width ? &m_floor : nullptr;
        float groundY = ground ? shelfHeight(*ground, ball.x) - ball.radius : std::numeric_limits<float>::infinity();
        const auto checkShelf = [&](const Bed &bed) {
            if (ball.x < bed.x || ball.x >= bed.x + bed.width)
                return;
            const float top = shelfHeight(bed, ball.x) - ball.radius;
            if (oldY <= top + 2.0f && ball.y >= top && top < groundY) {
                ground = &bed;
                groundY = top;
            }
        };
        if (ground && ball.vy >= 0) {
            checkShelf(m_bar);
            for (const Bed &bed : m_windows)
                checkShelf(bed);
        }

        Ball *stackOn = nullptr;
        float stackY = groundY;
        for (Ball &base : m_balls) {
            if (base.id == ball.id || base.id == m_tractor.ballId || base.id == m_helperTractor.ballId || base.held || base.grains.empty() || ball.y > base.y)
                continue;
            const float span = base.radius + ball.radius;
            const float offset = ball.x - base.x;
            if (std::abs(offset) >= span)
                continue;
            const float top = base.y - std::sqrt(span * span - offset * offset);
            if (oldY <= top + std::max(6.0f, ball.radius * 0.4f) && ball.y >= top && top < stackY
                && base.resting && std::abs(offset) < span * 0.47f && std::abs(ball.vx) < 100.0f
                && ball.vy >= 0 && ball.vy < 220.0f) {
                stackOn = &base;
                stackY = top;
            }
        }

        if (stackOn) {
            ball.x = stackOn->x;
            ball.y = stackOn->y - stackOn->radius - ball.radius;
            ball.vx = ball.vy = 0;
            ball.resting = true;
            ball.supportBall = stackOn->id;
        } else {
            // Other circle contacts deflect throws without changing either snowball's mass.
            for (const Ball &other : m_balls) {
                if (other.id == ball.id || other.id == m_tractor.ballId || other.id == m_helperTractor.ballId || other.held || other.grains.empty())
                    continue;
                const float span = other.radius + ball.radius;
                const float dx = ball.x - other.x, dy = ball.y - other.y;
                const float distance = std::hypot(dx, dy);
                if (distance >= span)
                    continue;
                const float nx = distance > 0.001f ? dx / distance : 0.0f;
                const float ny = distance > 0.001f ? dy / distance : -1.0f;
                ball.x = other.x + span * nx;
                ball.y = other.y + span * ny;
                const float approach = ball.vx * nx + ball.vy * ny;
                if (approach < 0) {
                    ball.vx -= approach * nx * 1.25f;
                    ball.vy -= approach * ny * 1.25f;
                }
            }
            if (ground && ball.y >= groundY && ball.vy >= 0) {
                ball.y = groundY;
                if (ground == &m_floor && ball.vy >= ballBreakSpeed) {
                    breakBall(ball, ball.vy);
                    continue;
                }
                ball.vy = ball.vy > 155.0f ? -ball.vy * 0.26f : 0.0f;
                ball.vx *= 1.0f - 5.7f * dt;
                if (ball.vy == 0 && std::abs(ball.vx) < 7.0f) {
                    ball.vx = 0;
                    ball.resting = true;
                    ball.supportBed = ground->id;
                }
            }
        }
        ball.angle = std::fmod(ball.angle + (ball.x - oldX) / std::max(1.0f, ball.radius), 6.2831853f);
        ++m_objectsRevision;
    }
    m_balls.erase(std::remove_if(m_balls.begin(), m_balls.end(), [](const Ball &ball) { return ball.grains.empty(); }),
                  m_balls.end());
}

int SnowField::brush(float x, float y, float oldX, float oldY, float seconds)
{
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(oldX) || !std::isfinite(oldY)
        || !std::isfinite(seconds))
        return 0;

    const float dx = x - oldX, dy = y - oldY;
    const Stroke stroke{oldX, oldY, dx, dy, dx * dx + dy * dy};
    const float vx = std::clamp(dx / std::max(0.016f, seconds), -480.0f, 480.0f);
    const float minX = std::min(oldX, x) - brushRadius;
    const float maxX = std::max(oldX, x) + brushRadius;
    const float minY = std::min(oldY, y) - brushRadius;
    const float maxY = std::max(oldY, y) + brushRadius;
    const auto direction = [dx](float offsetX) {
        return (std::abs(dx) > 1 ? dx : offsetX) >= 0 ? 1.0f : -1.0f;
    };

    for (Grain &grain : m_air) {
        if (grain.x < minX || grain.x > maxX || grain.y < minY || grain.y > maxY)
            continue;
        float offsetX = 0;
        const float force = stroke.strength(grain, offsetX);
        const float sideways = vx * 0.45f + direction(offsetX) * 52.0f;
        grain.vx += (sideways - grain.vx) * (0.7f * force);
        if (grain.y > m_height - 65)
            grain.vy += (-90.0f - grain.vy) * force;
        else
            grain.vy += std::clamp(dy * 0.8f, -30.0f, 30.0f) * force;
    }

    int moved = rollSnow(x, y, oldX, oldY, seconds);
    const auto sweep = [&](Bed &bed) {
        if (bed.count == 0 || maxX < bed.x || minX > bed.x + bed.width
            || minY > bed.y + 1 || maxY < bed.y - bed.layers * maximumPackingStep)
            return;
        const int end = int(bed.columns.size()) - 1;
        const int firstColumn = int(std::clamp((minX - bed.x) / bed.spacing, 0.0f, float(end)));
        const int lastColumn = int(std::clamp((maxX - bed.x) / bed.spacing, 0.0f, float(end)));
        const Stroke localStroke{oldX - bed.x, oldY - bed.y, dx, dy, stroke.lengthSquared};
        const float localMinY = minY - bed.y, localMaxY = maxY - bed.y;
        for (int column = firstColumn; column <= lastColumn; ++column) {
            auto &stack = bed.columns[column];
            const int size = int(stack.size());
            const auto first = std::lower_bound(stack.begin(), stack.end(), localMaxY,
                                                [](const Grain &grain, float edge) { return grain.y > edge; });
            const int firstLevel = int(first - stack.begin());
            int remaining = firstLevel;
            for (int level = firstLevel; level < size; ++level) {
                Grain &grain = stack[level];
                if (grain.y < localMinY && remaining == level) {
                    remaining = size;
                    break;
                }
                float offsetX = 0;
                const float force = grain.y >= localMinY ? localStroke.strength(grain, offsetX) : 0.0f;
                if (force > 0) {
                    ++moved;
                    const float spread = (sample() - 0.5f) * 22.0f;
                    launch(inViewport(grain, bed), vx * 0.09f + spread, 33.0f + sample() * 45.0f);
                    continue;
                }
                if (remaining != level) {
                    stack[remaining] = grain;
                    position(stack[remaining], bed, column, remaining);
                }
                ++remaining;
            }
            if (remaining < size) {
                const int removed = size - remaining;
                stack.resize(remaining);
                touch(bed, column, -removed);
            }
        }
    };
    sweep(m_bar);
    for (Bed &bed : m_windows)
        sweep(bed);
    return moved;
}

void SnowField::appendRects(std::vector<QRectF> &rects, const Bed &bed, int bins) const
{
    if (bed.count == 0)
        return;

    constexpr float margin = 3.0f;
    const int columns = int(bed.columns.size());
    for (int bin = 0; bin < bins; ++bin) {
        const int first = bin * columns / bins;
        const int last = (bin + 1) * columns / bins;
        float left = std::numeric_limits<float>::infinity();
        float right = -left;
        float top = left;
        float bottom = right;
        for (int column = first; column < last; ++column) {
            const auto &stack = bed.columns[column];
            if (stack.empty())
                continue;
            const float center = bed.x + (column + 0.5f) * bed.spacing;
            left = std::min(left, center - bed.spacing * 0.5f - margin);
            right = std::max(right, center + bed.spacing * 0.5f + margin);
            top = std::min(top, bed.y + stack.back().y - settledRadius - margin);
            bottom = std::max(bottom, bed.y + stack.front().y + settledRadius + margin);
        }
        if (left < right && top < bottom) {
            left = std::max(0.0f, left);
            right = std::min(m_width, right);
            top = std::max(0.0f, top);
            bottom = std::min(m_height, bottom);
            if (left >= right || top >= bottom)
                continue;
            // Whole-pixel regions avoid frame-to-frame mask churn below an input pixel.
            const float roundedLeft = std::floor(left);
            const float roundedTop = std::floor(top);
            rects.emplace_back(roundedLeft, roundedTop, std::ceil(right) - roundedLeft,
                               std::ceil(bottom) - roundedTop);
        }
    }
}

std::vector<QRectF> SnowField::inputRects() const
{
    std::vector<QRectF> rects;
    rects.reserve(96 + m_windows.size() * 16);
    appendRects(rects, m_bar, 48);
    appendRects(rects, m_floor, 48);
    for (const Bed &bed : m_windows)
        appendRects(rects, bed, 16);
    return rects;
}

bool SnowField::massValid() const
{
    std::uint64_t count = m_exited + m_air.size() + m_bar.count + m_floor.count;
    for (const Bed &bed : m_windows)
        count += bed.count;
    for (const Ball &ball : m_balls)
        count += ball.grains.size();
    return count == m_spawned;
}
