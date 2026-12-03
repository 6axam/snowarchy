#pragma once

#include <QRectF>
#include <QString>

#include <cstdint>
#include <deque>
#include <random>
#include <vector>

class SnowField
{
public:
    static constexpr float cellSize = 1.0f;
    static constexpr float settledRadius = 0.5f;
    static constexpr int columnsPerChunk = 64;
    static constexpr int maxWindowShelves = 8;

    struct Grain {
        std::uint64_t id = 0;
        std::uint32_t lastFlowStep = 0;
        float x = 0, y = 0, vx = 0, vy = 0;
        float radius = 0, fallSpeed = 0, phase = 0;
        float jitterX = 0, jitterY = 0;
        std::uint8_t tone = 0, bounces = 0;
        bool catchesBar = false, bypassShelves = false, kicked = false;
    };

    struct Ledge {
        QString key;
        float x, y, width;
    };

    struct Chunk {
        int count = 0;
        std::uint64_t revision = 0;
    };

    struct Flow {
        float momentum = 0, credit = 0;
        bool queued = false;
    };

    struct Bed {
        std::uint64_t id = 0;
        float x = 0, y = 0, width = 0, spacing = cellSize;
        int layers = 0, count = 0;
        // Packed grain coordinates are relative to the shelf, so the whole pile can move with it.
        std::vector<std::vector<Grain>> columns;
        std::vector<Chunk> chunks;
        // A face sits between two neighboring columns. The two outer faces lead to gutters.
        std::deque<int> unsettled;
        std::vector<Flow> faces;
    };

    struct Ball {
        std::uint64_t id = 0, supportBall = 0, supportBed = 0;
        float x = 0, y = 0, vx = 0, vy = 0, radius = 0, angle = 0;
        double compactedVolume = 0;
        bool held = false, resting = false, rolling = false;
        std::vector<Grain> grains;
    };

    struct Tractor {
        float x = -55, y = 0, speed = 0, wheelAngle = 0, lift = 0;
        int direction = 1;
        bool dumping = false, enabled = false;
        std::vector<Grain> cargo;
        std::uint64_t dumped = 0, trips = 0, ballId = 0;
    };

    struct Smear {
        std::uint64_t id = 0;
        float x = 0, y = 0, rx = 0, ry = 0;
        std::vector<Grain> grains;
    };

    explicit SnowField(std::uint32_t seed = std::random_device{}());

    void setViewport(float width, float height, float topY);
    void setLedges(const std::vector<Ledge> &ledges);
    void setWind(float wind);
    void setTractorEnabled(bool enabled);
    void setTractorAction(const QString &action);
    void setTractorPointer(float x, float y);
    const QString &tractorAction() const { return m_tractorAction; }
    float tractorActionElapsed() const { return m_actionElapsed; }
    const Tractor &helperTractor() const { return m_helperTractor; }
    std::uint64_t tractorThefts() const { return m_tractorThefts; }
    void seedSky(float emissionRate);
    void advance(float seconds, float emissionRate);
    int brush(float x, float y, float oldX, float oldY, float seconds);
    bool grabBall(float x, float y);
    void dragBall(float x, float y, float seconds);
    void releaseBall(float vx, float vy);
    std::vector<QRectF> inputRects() const;

    const std::vector<Grain> &air() const { return m_air; }
    const Bed &bar() const { return m_bar; }
    const Bed &floor() const { return m_floor; }
    const std::vector<Bed> &windows() const { return m_windows; }
    const std::vector<Ball> &balls() const { return m_balls; }
    const Tractor &tractor() const { return m_tractor; }
    const std::vector<Smear> &smears() const
    {
        static const std::vector<Smear> empty;
        return empty;
    }
    std::uint64_t spawned() const { return m_spawned; }
    std::uint64_t exited() const { return m_exited; }
    std::uint64_t bedRevision() const { return m_bedRevision; }
    std::uint64_t objectsRevision() const { return m_objectsRevision; }
    bool massValid() const;

private:
    enum class TractorPhase { Driving, Lifting, Dumping, Lowering };

    Bed makeBed(float x, float y, float width, float depth);
    void transferResize(const Bed &before, Bed &after);
    float sample();
    void spawn(float x, float y, bool seeded);
    void emitSnow(float seconds, float emissionRate);
    void step(float seconds);
    bool land(Grain &grain, Bed &bed, float oldY, bool floor);
    void touch(Bed &bed, int column, int difference);
    void enqueue(Bed &bed, int face);
    void flow(Bed &bed, float seconds, bool drains);
    void put(Bed &bed, int column, Grain grain);
    float surface(const Bed &bed, int column) const;
    void position(Grain &grain, const Bed &bed, int column, int level) const;
    void launch(Grain grain, float vx, float vy);
    void release(Bed &bed, bool bottom = false);
    void appendRects(std::vector<QRectF> &rects, const Bed &bed, int bins) const;
    int rollSnow(float x, float y, float oldX, float oldY, float seconds);
    int packColumn(Bed &bed, int column, Ball &ball);
    void stopRolling();
    void advanceBalls(float seconds);
    void breakBall(Ball &ball, float impactSpeed);
    void advanceTractor(float seconds);
    void advanceHelperTractor(float seconds);
    void advanceTractorDriving(float seconds);
    void collectTractor(float from, float to);
    void mergeTractorBalls(float from, float to);
    void positionTractorBall(float displacement);
    void releaseTractorBall();
    Ball *findBall(std::uint64_t id);
    const Bed *findBed(std::uint64_t id) const;
    float shelfHeight(const Bed &bed, float x) const;

    std::mt19937 m_random;
    float m_width = 0, m_height = 0, m_topY = 0, m_time = 0, m_wind = 0;
    float m_emissionCredit = 0, m_clusterX = 0;
    int m_clusterRemaining = 0;
    std::uint32_t m_flowStep = 0;
    bool m_seeded = false;
    std::uint64_t m_spawned = 0, m_exited = 0, m_bedRevision = 0, m_nextBed = 1;
    std::uint64_t m_nextObject = 1, m_objectsRevision = 0, m_heldBall = 0, m_rollingBall = 0;
    float m_rollSeconds = 0, m_grabX = 0, m_grabY = 0;
    Bed m_bar, m_floor;
    std::vector<QString> m_windowKeys;
    std::vector<Bed> m_windows;
    std::vector<Grain> m_air;
    std::vector<Ball> m_balls;
    Tractor m_tractor, m_helperTractor;
    QString m_tractorAction = QStringLiteral("work");
    float m_pointerX = -9999, m_pointerY = -9999, m_actionElapsed = 0;
    bool m_helperLeaving = false;
    std::uint64_t m_tractorThefts = 0;
    TractorPhase m_helperPhase = TractorPhase::Driving;
    float m_helperPhaseElapsed = 0;
    TractorPhase m_tractorPhase = TractorPhase::Driving;
    float m_tractorPhaseElapsed = 0;
};
