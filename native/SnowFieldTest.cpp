#include "SnowField.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <unordered_map>
#include <unordered_set>

namespace {
using Around = std::unordered_map<std::uint64_t, SnowField::Grain>;

void check(bool result, const char *message)
{
    if (!result) {
        std::cerr << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void advance(SnowField &field, float seconds, float rate = 0)
{
    for (int frame = 0; frame < int(seconds * 30); ++frame) {
        field.advance(1.0f / 30, rate);
        check(field.massValid(), "particle count must be conserved each step");
    }
}

Around grains(const SnowField::Bed &bed)
{
    Around result;
    for (const auto &column : bed.columns) {
        for (SnowField::Grain grain : column) {
            grain.x += bed.x;
            grain.y += bed.y;
            check(result.emplace(grain.id, grain).second, "bed contains a duplicate particle ID");
        }
    }
    check(int(result.size()) == bed.count, "bed count differs from occupied cells");
    return result;
}

Around airborne(const SnowField &field)
{
    Around result;
    for (const SnowField::Grain &grain : field.air())
        check(result.emplace(grain.id, grain).second, "air contains a duplicate particle ID");
    return result;
}

std::unordered_set<std::uint64_t> objectGrains(const std::vector<SnowField::Grain> &grains)
{
    std::unordered_set<std::uint64_t> ids;
    for (const SnowField::Grain &grain : grains)
        check(ids.insert(grain.id).second, "object contains a duplicate particle ID");
    return ids;
}

void validateAllIDs(const SnowField &field)
{
    std::unordered_set<std::uint64_t> ids;
    const auto record = [&](const Around &particles) {
        for (const auto &[id, grain] : particles) {
            check(id > 0 && id <= field.spawned() && id == grain.id, "unrecognized particle ID");
            check(ids.insert(id).second, "particle exists in multiple places");
        }
    };
    record(airborne(field));
    record(grains(field.bar()));
    record(grains(field.floor()));
    for (const SnowField::Bed &bed : field.windows())
        record(grains(bed));
    const auto recordObject = [&](const std::vector<SnowField::Grain> &grains) {
        for (const auto id : objectGrains(grains)) {
            check(id > 0 && id <= field.spawned(), "object contains an unrecognized particle ID");
            check(ids.insert(id).second, "object grain also exists elsewhere");
        }
    };
    for (const SnowField::Ball &ball : field.balls())
        recordObject(ball.grains);
    for (const SnowField::Smear &smear : field.smears())
        recordObject(smear.grains);
    check(ids.size() + field.exited() == field.spawned(), "particle IDs imply unmatched mass");
}

void checkMound(const SnowField::Bed &bed)
{
    float highest = 0, lowest = std::numeric_limits<float>::infinity(), previous = 0, steepest = 0;
    bool first = true;
    for (const auto &stack : bed.columns) {
        const float height = stack.empty() ? 0.0f : stack.back().radius - stack.back().y;
        highest = std::max(highest, height);
        lowest = std::min(lowest, height);
        if (!first)
            steepest = std::max(steepest, std::abs(height - previous));
        first = false;
        previous = height;
    }
    check(bed.unsettled.empty(), "local settling failed to converge");
    check(highest - lowest > 5.0f && steepest < 6.0f, "pile should have gradual changes in height without spikes");
}

void checkPixelPacking()
{
    SnowField field(1942);
    field.setViewport(640,360,34);
    advance(field,20,180);advance(field,7);
    for(const auto *bed:{&field.bar(),&field.floor()}) {
        check(bed->spacing==1.0f,"settled columns must be exactly one pixel wide");
        int pixels=0;
        for(int col=0;col<int(bed->columns.size());++col) {
            const auto &stack=bed->columns[col];
            for(int level=0;level<int(stack.size());++level) {
                const auto &g=stack[level];
                check(g.x==col+.5f && g.y==-level-.5f,"resting grain must occupy one pixel cell");
                ++pixels;
            }
        }
        check(pixels==bed->count,"settled pixel area must equal particle count");
    }
    validateAllIDs(field);
}

void checkWind()
{
    SnowField left(31843), right(31843);
    left.setViewport(1920, 1080, 0);
    right.setViewport(1920, 1080, 0);
    left.seedSky(110);
    right.seedSky(110);
    const auto initial = airborne(left);
    left.setWind(-80);
    right.setWind(80);
    advance(left, 1);
    advance(right, 1);
    const auto negative = airborne(left);
    const auto positive = airborne(right);
    int count = 0;
    for (const auto &[id, original] : initial) {
        if (original.x < 200 || original.x > 1720 || original.y > 650)
            continue;
        ++count;
        check(negative.at(id).x < original.x && positive.at(id).x > original.x
                  && positive.at(id).x - negative.at(id).x > 35.0f,
              "wind must steer existing flakes in its configured direction");
    }
    check(count > 50, "wind test had too few interior flakes");
}

void checkDensity()
{
    SnowField light(37481), heavy(37481);
    light.setViewport(1920, 1080, 34);
    heavy.setViewport(1920, 1080, 34);
    light.seedSky(80);
    heavy.seedSky(340);
    advance(light, 12, 80);
    advance(heavy, 12, 340);
    check(heavy.air().size() > 1000 && heavy.air().size() > 3 * light.air().size(),
          "dense emission did not produce a distinctly heavier snowfall");
}

void checkRollSampling()
{
    constexpr float start = 153.4f, end = 363.7f;
    const auto measure = [](int samples) {
        SnowField field(7331);
        field.setViewport(640, 360, 34);
        advance(field, 45, 180);
        advance(field, 6);
        const auto &bed = field.floor();
        const int firstColumn = int((start - bed.x) / bed.spacing);
        const int lastColumn = int((end - bed.x) / bed.spacing);
        std::unordered_set<std::uint64_t> expected;
        double expectedVolume = 0;
        constexpr double factor = 4.1887902047863905 / 0.70;
        for (int column = firstColumn; column <= lastColumn; ++column) {
            for (const SnowField::Grain &grain : bed.columns[column]) {
                expected.insert(grain.id);
                const double radius = grain.radius;
                expectedVolume += factor * radius * radius * radius;
            }
        }
        const int before = bed.count;
        float last = start;
        for (int i = 1; i <= samples; ++i) {
            const float x = start + (end - start) * i / samples;
            field.brush(x, 356, last, 356, 0.6f / samples);
            check(field.massValid(), "rolling lost particle mass");
            last = x;
        }
        check(field.balls().size() == 1 && expected.size() > 200, "continuous sweep should make one substantial ball");
        const auto &ball = field.balls()[0];
        check(objectGrains(ball.grains) == expected && before - bed.count == int(expected.size()),
              "swept track did not clear just the original grains in each touched column");
        for (int column = firstColumn; column <= lastColumn; ++column)
            check(bed.columns[column].empty(), "a swept column retained snow below its surface");
        check(std::abs(ball.compactedVolume - expectedVolume) < 1e-7,
              "packed volume differs from the sum of the individual spherical grain volumes");
        const double radius = ball.radius;
        check(std::abs(4.1887902047863905 * radius * radius * radius / expectedVolume - 1) < 1e-6,
              "ball radius must derive from the packed three-dimensional volume");
        validateAllIDs(field);
        return std::make_pair(objectGrains(ball.grains), ball.compactedVolume);
    };
    const auto coarse = measure(1), fine = measure(75);
    check(coarse.first == fine.first && std::abs(coarse.second - fine.second) < 1e-7,
          "subdividing the same path changed the exact IDs or volume collected");
}

void checkCubicGrowth()
{
    SnowField field(7331);
    field.setViewport(640, 360, 34);
    advance(field, 50, 180);
    advance(field, 6);
    const auto &bed = field.floor();
    const int first = 55, initialEnd = first + 5;
    const auto center = [&](int column) { return bed.x + (column + 0.5f) * bed.spacing; };
    check(field.brush(center(initialEnd), 355, center(first), 355, 0.06f) > 0, "initial volume fixture failed to roll");
    const double volume = field.balls()[0].compactedVolume;
    const float radius = field.balls()[0].radius;
    double total = volume;
    int target = initialEnd;
    while (target + 1 < int(bed.columns.size()) && total < volume * 8) {
        for (const auto &grain : bed.columns[++target]) {
            const double size = grain.radius;
            total += 4.1887902047863905 * size * size * size / 0.70;
        }
    }
    check(target > initialEnd && field.brush(center(target), 355, center(initialEnd), 355, 0.35f) > 0,
          "second volume fixture failed to grow the same ball");
    const auto &ball = field.balls()[0];
    check(ball.compactedVolume / volume >= 8 && ball.compactedVolume / volume < 8.45
              && ball.radius / radius >= 2 && ball.radius / radius < 2.04,
          "approximately eight times the packed volume must yield approximately twice the radius");
    validateAllIDs(field);
}

void checkUncappedGrowth()
{
    SnowField field(1298);
    field.setViewport(720, 540, 0);
    advance(field, 80, 2000);
    advance(field, 8);
    const int before = field.floor().count;
    const int collected = field.brush(720, 535, 0, 535, 0.60f);
    check(before > 19000 && before == collected && field.floor().count == 0
              && field.balls().size() == 1 && field.balls()[0].radius > 50,
          "a dense full-width sweep should collect every grain past the previous radius limit");
    validateAllIDs(field);
}

void checkNearBarWindow()
{
    SnowField field(29481);
    field.setViewport(640, 420, 34);
    field.setLedges({{QStringLiteral("separate"), 100, 50, 360}, {QStringLiteral("attached"), 80, 38, 400}});
    check(field.windows().size() == 1 && field.windows()[0].y == 50, "nearby but separate window shelf was filtered out");
    advance(field, 20, 180);
    advance(field, 6);
    check(field.bar().count > 50 && field.windows()[0].count > 50, "small separate window failed to accumulate snow");
    for (const QRectF &mask : field.inputRects())
        check(mask.isValid() && mask.left() >= 0 && mask.right() <= 640 && mask.bottom() <= 420,
              "near-bar window produced an invalid input mask");
    validateAllIDs(field);
}

void checkTractor()
{
    SnowField field(22172);
    constexpr float width = 640, height = 360;
    field.setViewport(width, height, 34);
    field.setLedges({{QStringLiteral("floating"), 245, 125, 130}});
    advance(field, 25, 180);
    advance(field, 8);
    check(!field.tractor().enabled && field.tractor().x < 0 && field.tractor().cargo.empty(),
          "disabled tractor moved or removed snow");
    check(field.brush(510, 355, 430, 355, 0.25f) > 20 && field.balls().size() == 1,
          "tractor test failed to make a snowball");
    advance(field, 1);
    const auto &windowBall = field.balls()[0];
    const float windowBallRadius = windowBall.radius;
    check(field.grabBall(windowBall.x, windowBall.y), "tractor test could not move a ball onto a shelf");
    field.dragBall(310, 110 - windowBallRadius, 0.15f);
    field.releaseBall(0, 0);
    advance(field, 1);
    check(field.balls()[0].supportBed == field.windows()[0].id, "tractor test ball did not land on a window");
    const auto ballMass = objectGrains(field.balls()[0].grains);
    const auto initialFloor = grains(field.floor());
    const auto barCount = field.bar().count;
    const auto windowCount = field.windows()[0].count;
    auto beforeExit = field.exited();

    field.setTractorEnabled(true);
    advance(field, 4);
    const auto &tractor = field.tractor();
    const auto ballById = [&](std::uint64_t id) -> const SnowField::Ball * {
        const auto found = std::find_if(field.balls().begin(), field.balls().end(),
                                        [id](const auto &ball) { return ball.id == id; });
        return found == field.balls().end() ? nullptr : &*found;
    };
    const auto pushed = [&]() -> const SnowField::Ball & {
        const auto *ball = ballById(tractor.ballId);
        check(ball, "tractor did not push a snowball");
        return *ball;
    };
    check(tractor.x > 130 && tractor.x < 160 && tractor.y == height && tractor.direction == 1
              && tractor.speed == 50 && tractor.wheelAngle != 0 && !tractor.dumping,
          "tractor did not drive along the floor at its configured speed");
    const auto &rightBall = pushed();
    check(rightBall.grains.size() > 80 && rightBall.grains.size() + field.floor().count == initialFloor.size()
              && tractor.cargo.empty() && field.exited() == beforeExit,
          "tractor did not transfer real floor snow to its visible snowball");
    check(rightBall.rolling && !rightBall.held && std::abs(rightBall.x - rightBall.radius - tractor.x - 38) < 0.001f
              && std::abs(rightBall.y + rightBall.radius - height) < 0.001f,
          "tractor snowball is not rolling just ahead of the bucket");
    double volume = 0;
    for (const auto &grain : rightBall.grains) {
        check(initialFloor.count(grain.id) == 1, "tractor snowball contains a grain that was not on the floor");
        const double radius = grain.radius;
        volume += 4.1887902047863905 * radius * radius * radius / 0.70;
    }
    check(std::abs(rightBall.compactedVolume - volume) < 1e-7
              && std::abs(rightBall.radius - std::cbrt(volume / 4.1887902047863905)) < 0.0001,
          "tractor and mouse snowballs did not use the same packed sphere volume");
    const auto &bed = field.floor();
    for (int column = 0; bed.x + (column + 1) * bed.spacing < tractor.x + 12; ++column)
        check(bed.columns[column].empty(), "tractor left snow deep in its trail");
    validateAllIDs(field);

    const float beforePause = tractor.x;
    const float beforeBallX = rightBall.x, beforeBallY = rightBall.y;
    const auto pauseBallId = rightBall.id;
    const auto pausedSnow = objectGrains(rightBall.grains);
    check(field.brush(tractor.x + 15, 355, tractor.x + 17, 355, 0.05f) == 0 && tractor.ballId == pauseBallId
              && objectGrains(pushed().grains) == pausedSnow, "mouse sweep commandeered the attached snowball");
    field.setTractorEnabled(false);
    advance(field, 1);
    check(tractor.x == beforePause && tractor.speed == 0 && pushed().id == pauseBallId && pushed().x == beforeBallX
              && pushed().y == beforeBallY && objectGrains(pushed().grains) == pausedSnow && field.exited() == beforeExit,
          "disabling the tractor should freeze both vehicle and attached snowball");
    field.setTractorEnabled(true);

    const auto finishTrip = [&](std::uint64_t trip, int direction) {
        const auto beforeDump = tractor.dumped;
        bool sawLift = false;
        for (int frame = 0; frame < 660 && tractor.trips < trip; ++frame) {
            const auto previousDump = tractor.dumped;
            const auto previousId = tractor.ballId;
            const auto *previousBall = ballById(previousId);
            const std::size_t previousMass = previousBall ? previousBall->grains.size() : 0;
            field.advance(1.0f / 30, 0);
            check(field.massValid(), "tractor updated the total snow mass incorrectly");
            if (tractor.dumping && tractor.lift > 0 && tractor.lift < 1)
                sawLift = true;
            if (tractor.dumped != previousDump) {
                const float bucket = tractor.x + direction * 38.0f;
                check(direction > 0 ? bucket > width : bucket < 0,
                      "tractor released its snowball before the bucket passed the edge");
                check(previousId != 0 && tractor.ballId == 0 && !ballById(previousId)
                          && tractor.dumped - previousDump == previousMass,
                      "released tractor snowball did not exit whole or left a stale attachment");
            }
            check(field.exited() - beforeExit == tractor.dumped - beforeDump, "released ball mass did not match snow exits");
        }
        check(tractor.trips == trip && tractor.direction == -direction && tractor.ballId == 0 && sawLift
                  && tractor.dumped > beforeDump, "tractor did not lift, release and reverse for another pass");
        validateAllIDs(field);
    };
    finishTrip(1, 1);
    check(tractor.dumped * 100 >= initialFloor.size() * 95 && field.bar().count == barCount
              && field.windows()[0].count == windowCount,
          "first pass failed to clear the floor or disturbed an upper surface");
    check(field.balls().size() == 1 && objectGrains(field.balls()[0].grains) == ballMass,
          "the bucket collected part of the snowball");

    field.setTractorEnabled(false);
    advance(field, 15, 180);
    advance(field, 8);
    check(field.air().empty() && field.floor().count > 200, "second tractor test pass lacked fresh snow");
    beforeExit = field.exited();
    field.setTractorEnabled(true);
    advance(field, 2.8f);
    const auto &leftBall = pushed();
    const auto stolenId = leftBall.id;
    const auto stolenMass = objectGrains(leftBall.grains);
    check(leftBall.x + leftBall.radius < tractor.x && field.grabBall(leftBall.x, leftBall.y)
              && tractor.ballId == 0 && ballById(stolenId)->held, "grabbing a pushed snowball did not detach it");
    field.dragBall(420, 190, 0.12f);
    advance(field, 1.4f);
    check(pushed().id != stolenId && objectGrains(ballById(stolenId)->grains) == stolenMass,
          "tractor did not start a fresh snowball after the previous one was taken");
    finishTrip(2, -1);
    check(field.balls().size() == 2 && objectGrains(field.balls()[0].grains) == ballMass
              && objectGrains(ballById(stolenId)->grains) == stolenMass,
          "return pass disturbed the snowball's grains");
}

void checkTractorMerging()
{
    SnowField field(7421);
    field.setViewport(640, 360, 0);
    advance(field, 55, 180);
    advance(field, 7);
    check(field.brush(190, 355, 0, 355, 0.4f) > 90, "could not roll the first loose ball and clear its approach");
    advance(field, 0.5f);
    const auto firstId = field.balls()[0].id;
    const float firstRadius = field.balls()[0].radius;
    const double firstVolume = field.balls()[0].compactedVolume;
    auto expected = objectGrains(field.balls()[0].grains);

    const auto &bed = field.floor();
    const int from = int((250 - bed.x) / bed.spacing);
    const auto center = [&](int column) { return bed.x + (column + 0.5f) * bed.spacing; };
    double volume = 0;
    int to = from - 1;
    while (to + 1 < int(bed.columns.size()) && volume < firstVolume) {
        for (const auto &grain : bed.columns[++to]) {
            const double radius = grain.radius;
            volume += 4.1887902047863905 * radius * radius * radius / 0.70;
        }
    }
    check(to > from && field.brush(center(to), 355, center(from), 355, 0.45f) > 90
              && field.balls().size() == 2, "could not roll a similarly sized second loose ball");
    advance(field, 0.5f);
    const auto &second = field.balls()[1];
    const auto secondId = second.id;
    const double secondVolume = second.compactedVolume;
    const float secondRadius = second.radius;
    for (const auto id : objectGrains(second.grains))
        check(expected.insert(id).second, "balls must start with disjoint grain IDs");

    check(field.grabBall(second.x, second.y), "could not position the second loose ball in the tractor lane");
    field.dragBall(102, 355 - secondRadius, 0.15f);
    field.releaseBall(0, 0);
    advance(field, 0.8f);
    check(field.balls()[1].resting && field.balls()[1].supportBed == bed.id, "second ball did not settle on the floor");

    check(field.brush(518, 355, 477, 355, 0.18f) > 15, "could not make a held-ball fixture");
    advance(field, 0.5f);
    check(field.balls().size() == 3 && field.brush(598, 355, 560, 355, 0.17f) > 15,
          "could not make a distant loose ball");
    advance(field, 0.5f);
    const auto distantId = field.balls()[3].id;
    const auto distantMass = objectGrains(field.balls()[3].grains);
    const auto heldId = field.balls()[2].id;
    const auto heldMass = objectGrains(field.balls()[2].grains);
    check(field.grabBall(field.balls()[2].x, field.balls()[2].y), "could not take hold of the adjacent third ball");
    field.dragBall(145, 355 - field.balls()[2].radius, 0.15f);

    const auto get = [&](std::uint64_t id) -> const SnowField::Ball * {
        const auto found = std::find_if(field.balls().begin(), field.balls().end(),
                                        [id](const auto &ball) { return ball.id == id; });
        return found == field.balls().end() ? nullptr : &*found;
    };
    field.setTractorEnabled(true);
    for (int frame = 0; frame < 150 && field.tractor().ballId == 0; ++frame)
        field.advance(1.0f / 30, 0);
    check(field.tractor().ballId == secondId, "empty tractor failed to take over a resting ball at the front blade");
    for (int frame = 0; frame < 130 && get(firstId); ++frame)
        field.advance(1.0f / 30, 0);
    check(!get(firstId) && field.tractor().ballId == secondId && get(secondId),
          "tractor failed to merge the second loose contact while keeping one snowball object");
    const auto &merged = *get(secondId);
    check(objectGrains(merged.grains) == expected && std::abs(merged.compactedVolume - (firstVolume + secondVolume)) < 1e-7,
          "merged snowball did not retain the exact original IDs and volumes of both balls");
    check(std::abs(merged.radius / firstRadius - std::cbrt(2.0)) < 0.015,
          "two similarly sized balls should merge by three-dimensional volume");
    check(get(heldId) && get(heldId)->held && objectGrains(get(heldId)->grains) == heldMass
              && get(distantId) && objectGrains(get(distantId)->grains) == distantMass,
          "tractor collected a held or distant ball without contact");
    validateAllIDs(field);
}
void checkBallBreak()
{
    SnowField field(8133);
    field.setViewport(640, 360, 0);
    advance(field, 40, 180);
    advance(field, 7);
    check(field.brush(240,355,120,355,.3f)>30, "failed to prepare a ball for the impact test");
    advance(field,.5f);
    const auto ball=field.balls().front();
    const auto originals=objectGrains(ball.grains);
    const auto spawned=field.spawned(), exited=field.exited();
    check(field.grabBall(ball.x,ball.y), "failed to grab the impact fixture");
    field.dragBall(320,100,.1f);
    field.releaseBall(0,0);
    for(int i=0;i<60 && !field.balls().empty();i++) {
        field.advance(1.0f/60,0);
        validateAllIDs(field);
    }
    check(field.balls().empty() && field.air().size()>ball.grains.size()/2,
          "falling ball did not burst into its original grains on floor impact");
    const auto air=airborne(field), floor=grains(field.floor());
    for(auto id:originals) check(air.count(id)||floor.count(id), "impact lost an original snow grain");
    check(field.spawned()==spawned && field.exited()==exited, "impact created or erased snow");
    advance(field,4);
    check(field.air().empty(), "impact fragments failed to settle");
    const auto settled=grains(field.floor());
    for(auto id:originals)check(settled.count(id)==1, "impact fragment failed to return to loose floor snow");
    validateAllIDs(field);

    check(field.brush(420,355,360,355,.2f)>10, "failed to prepare a gently placed snowball");
    advance(field,.5f);
    const auto gentle=field.balls().front();
    check(field.grabBall(gentle.x,gentle.y), "could not grab the gently placed snowball");
    field.dragBall(gentle.x,gentle.y-.5f,.1f);
    field.releaseBall(0,0);
    advance(field,1);
    check(field.balls().size()==1 && field.balls().front().resting
          && objectGrains(field.balls().front().grains)==objectGrains(gentle.grains),
          "careful placement must preserve a snowball for building a snowman");
    validateAllIDs(field);
}

}

void checkTractorPersonalityActions()
{
    SnowField field(83491);
    field.setViewport(640,360,34);
    advance(field,30,180);
    advance(field,8);
    field.setTractorEnabled(true);
    advance(field,4);
    check(field.tractor().ballId != 0,"personality fixture tractor failed to collect snow");
    const float x = field.tractor().x;
    field.setTractorAction("engineOff");
    advance(field,1);
    check(field.tractor().x == x && field.tractor().speed == 0,
        "stopped engine continued moving");
    field.setTractorAction("slow");
    advance(field,1);
    check(std::abs(field.tractor().x-x-25)<.01f && field.tractor().speed==25,
        "slow action must move and sweep at exactly half speed");
    const auto ballId=field.tractor().ballId;
    field.setTractorAction("dump");
    check(field.tractor().ballId==0 && !field.air().empty() && field.massValid(),
        "revenge dump must release original collected particles");
    for (const auto &ball:field.balls()) if(ball.id==ballId)
        check(ball.grains.empty(),"revenge dump left duplicated snow in old ball");
    field.setTractorAction("reinforcement");
    advance(field,4);
    check(field.helperTractor().enabled && field.helperTractor().x<640 && field.helperTractor().ballId,
        "reinforcement failed to arrive and independently collect actual snow");
    const auto helperId=field.helperTractor().ballId;
    auto found=std::find_if(field.balls().begin(),field.balls().end(),[&](const auto &b){return b.id==helperId;});
    check(found!=field.balls().end(),"helper snowball absent");
    const float hx=found->x,hy=found->y;
    check(field.grabBall(hx,hy) && field.tractorThefts()==1 && !field.helperTractor().ballId,
        "taking helper's collected snow must produce one theft");
    check(!field.grabBall(hx,hy) && field.tractorThefts()==1,
        "failed duplicate grab counted a theft");
    field.releaseBall(0,0);
    field.setTractorAction("work");
    advance(field,16);
    check(!field.helperTractor().enabled,"reinforcement did not depart after returning to normal work");
    // A weekend break must also take an active second tractor off screen.
    field.setTractorAction("reinforcement");
    advance(field,4);
    check(field.helperTractor().enabled,"second reinforcement did not arrive");
    field.setTractorAction("home");
    advance(field,20);
    check(!field.helperTractor().enabled,"weekend failed to send the second tractor home");
    check(field.tractor().x < -80 || field.tractor().x >720,"home action failed to leave the screen");
    field.setTractorAction("work");
    advance(field,1);
    check(field.tractor().y==360,"return from home did not restore floor work");
    field.setTractorPointer(200,100);
    field.setTractorAction("chase");
    advance(field,2);
    check(field.tractor().y<250,"cursor pursuit remained on the floor");
    field.setTractorAction("work");
    check(field.tractor().y==360 && field.massValid(),"conflicting movement action was not reset cleanly");
    validateAllIDs(field);
}

int main()
{
    checkPixelPacking();
    checkBallBreak();
    checkWind();
    checkDensity();
    checkRollSampling();
    checkCubicGrowth();
    checkUncappedGrowth();
    checkNearBarWindow();
    checkTractor();
    checkTractorPersonalityActions();
    checkTractorMerging();
    SnowField field(37704);
    field.setViewport(1920, 1080, 34);
    check(field.bar().x == 0 && field.floor().x == 0 && field.bar().width == 1920
              && field.floor().width == 1920 && field.floor().columns.size() == 1920,
          "screen snow shelves must reach both screen edges without side gutters");
    field.setLedges({{QStringLiteral("floating"), 580, 290, 660},
                     {QStringLiteral("attached"), 180, 38, 140}});
    check(field.windows().size() == 1, "a shelf near the bar must be ignored");
    advance(field, 6);
    check(field.inputRects().empty() && field.spawned() == 0, "empty space gained artificial snow or input regions");

    advance(field, 45, 180);
    advance(field, 14);
    check(field.air().empty(), "the test sky must be empty with emission disabled");
    check(field.bar().count > 800 && field.floor().count > 1000 && field.windows()[0].count > 500,
          "particles did not land on all three kinds of surface");
    check(field.inputRects().size() <= 256, "native input rects exceeded the QML region pool");
    for (const QRectF &mask : field.inputRects())
        check(mask.isValid() && mask.width() < 60 && mask.height() < 60, "input mask captured empty desktop space");
    validateAllIDs(field);
    checkMound(field.floor());

    const auto beforeBar = grains(field.bar());
    const auto spawned = field.spawned();
    const auto exited = field.exited();
    const int topMoved = field.brush(1150, 31, 750, 31, 1);
    const auto afterBar = grains(field.bar());
    const auto lofted = airborne(field);
    check(topMoved > 30 && beforeBar.size() - afterBar.size() == std::size_t(topMoved)
              && lofted.size() == std::size_t(topMoved), "bar stroke did not transfer settled grains to the air");
    for (const auto &[id, grain] : lofted)
        check(beforeBar.count(id) == 1 && grain.bypassShelves && grain.vy > 0,
              "bar stroke must release the original grain downward past floating shelves");
    advance(field, 6);
    const auto floorAfterBar = grains(field.floor());
    for (const auto &[id, grain] : lofted)
        check(floorAfterBar.count(id) == 1, "bar snow did not reach the floor through the floating window");
    check(field.spawned() == spawned && field.exited() == exited, "bar stroke unexpectedly spawned or drained snow");

    const auto beforeWindow = grains(field.windows()[0]);
    const auto beforeWindowGeometry = field.windows()[0].chunks;
    const auto windowId = field.windows()[0].id;
    field.setLedges({{QStringLiteral("floating"), 700, 330, 660}});
    check(field.windows()[0].id == windowId && field.air().empty()
              && field.windows()[0].count == int(beforeWindow.size()), "moving a window must preserve its settled pile");
    check(std::equal(beforeWindowGeometry.begin(), beforeWindowGeometry.end(), field.windows()[0].chunks.begin(),
                     [](const SnowField::Chunk &left, const SnowField::Chunk &right) {
                         return left.revision == right.revision && left.count == right.count;
                     }), "translation should reuse the same settled geometry");
    for (const auto &[id, grain] : grains(field.windows()[0])) {
        const auto &original = beforeWindow.at(id);
        check(std::abs(grain.x - original.x - 120) < 0.001f && std::abs(grain.y - original.y - 40) < 0.001f,
              "moving a window changed the relative position of a settled grain");
    }
    field.setLedges({{QStringLiteral("floating"), -140, 330, 660}});
    check(field.windows()[0].id == windowId && field.windows()[0].count == int(beforeWindow.size()),
          "moving partly offscreen clipped the underlying pile");
    field.setLedges({{QStringLiteral("floating"), 700, 330, 660}});
    advance(field, 6);
    const auto floorBeforeResize = grains(field.floor());
    for (const auto &[id, grain] : beforeWindow)
        check(floorBeforeResize.count(id) == 0, "a moved window lost a settled grain to the floor");

    const auto beforeResize = grains(field.windows()[0]);
    field.setLedges({{QStringLiteral("floating"), 760, 360, 340}});
    const auto retained = grains(field.windows()[0]);
    const auto cropped = airborne(field);
    check(!retained.empty() && !cropped.empty() && retained.size() + cropped.size() == beforeResize.size(),
          "resized window did not retain overlapping snow and release the cropped snow");
    for (const auto &[id, grain] : beforeResize) {
        if (grain.x >= 760 && grain.x < 1100) {
            check(retained.count(id) == 1 && std::abs(retained.at(id).x - grain.x) < 0.001f,
                  "resize shifted or dropped a grain on the shared portion of the shelf");
        } else {
            check(cropped.count(id) == 1 && cropped.at(id).bypassShelves && cropped.at(id).vy > 0,
                  "a cropped grain was replaced or failed to fall");
        }
    }
    field.setLedges({{QStringLiteral("floating"), 700, 330, 660}});
    check(field.windows()[0].count == int(retained.size()) && field.air().size() == cropped.size(),
          "expanding an existing window altered the retained grain count");
    advance(field, 6);
    const auto floorAfterWindow = grains(field.floor());
    for (const auto &[id, grain] : cropped)
        check(floorAfterWindow.count(id) == 1, "released resize grain failed to land below the window");
    validateAllIDs(field);

    check(field.brush(450, 1075, 450, 1075, 0.2f) == 0 && field.balls().empty(),
          "a stationary cursor must not create a snowball");
    check(field.brush(1250, 1075, 50, 1075, 0.016f) == 0 && field.balls().empty()
              && field.floor().count == int(floorAfterWindow.size()), "a pointer jump swept distant columns");
    check(field.brush(520, 710, 375, 710, 0.3f) == 0 && field.balls().empty()
              && field.floor().count == int(floorAfterWindow.size()), "a stroke high above the pile collected snow");
    const int rolled = field.brush(422, 1075, 375, 1075, 0.20f);
    check(rolled > 25 && field.balls().size() == 1 && field.air().empty(), "the floor sweep failed to collect a ball");
    const auto &rolledBall = field.balls()[0];
    const auto baseId = rolledBall.id;
    const float firstRadius = rolledBall.radius;
    check(rolledBall.rolling && rolledBall.x == 422 && int(rolledBall.grains.size()) == rolled
              && field.floor().count == int(floorAfterWindow.size()) - rolled,
          "the ball should follow the cursor and contain the mass removed from the floor");
    for (const auto id : objectGrains(rolledBall.grains))
        check(floorAfterWindow.count(id) == 1, "rolling did not pack the original floor grains");
    const int firstPass = field.brush(520, 1075, 422, 1075, 0.3f);
    const int secondPass = field.brush(470, 1075, 520, 1075, 0.18f);
    const int added = firstPass + secondPass;
    check(firstPass > 20 && secondPass == 0 && field.balls().size() == 1 && field.balls()[0].id == baseId
              && field.balls()[0].radius > firstRadius, "continued sweeping failed to grow the same ball");
    advance(field, 1);
    check(field.balls()[0].resting && !field.balls()[0].rolling, "ball did not stop when the cursor left");

    check(field.brush(1400, 1075, 1300, 1075, 0.3f) >= 8, "failed to roll the middle snowball");
    advance(field, 1);
    check(field.brush(1690, 1075, 1610, 1075, 0.3f) >= 5, "failed to roll the top snowball");
    advance(field, 1);
    check(field.balls().size() == 3, "independent floor sweeps should produce separate balls");
    const auto place = [&field](int upper, int lower) {
        const auto &ball = field.balls()[upper];
        const auto &support = field.balls()[lower];
        const auto revision = field.objectsRevision();
        check(field.grabBall(ball.x, ball.y), "could not grab a snowball");
        field.dragBall(support.x + 2, support.y - support.radius - ball.radius - 4.0f, 0.1f);
        check(field.balls()[upper].held && field.objectsRevision() > revision, "drag did not move the held ball");
        field.releaseBall(0, 0);
        advance(field, 0.8f);
        check(field.balls()[upper].resting && field.balls()[upper].supportBall == support.id,
              "a gently placed ball did not settle on the other ball");
    };
    place(1, 0);
    place(2, 1);
    advance(field, 2);
    check(field.balls()[0].resting && field.balls()[1].supportBall == baseId
              && field.balls()[2].supportBall == field.balls()[1].id && field.balls()[2].resting,
          "three independent snowballs did not remain stacked");
    check(field.balls()[2].y < field.balls()[1].y && field.balls()[1].y < field.balls()[0].y,
          "stack support links do not match actual positions");
    validateAllIDs(field);

    const auto throwOff = [&field](float x, float y, float vx, float vy) {
        const auto &ball = field.balls().back();
        const std::size_t before = field.balls().size(), mass = ball.grains.size();
        const auto beforeExit = field.exited();
        check(field.grabBall(ball.x, ball.y), "could not grab a ball from the stack");
        field.dragBall(x, y, 0.18f);
        field.releaseBall(vx, vy);
        advance(field, 1);
        check(field.balls().size() + 1 == before && field.smears().empty() && field.exited() == beforeExit + mass,
              "ball should leave through an open screen boundary with exactly its mass accounted as exit");
        return mass;
    };
    std::size_t thrown = throwOff(155, 355, -850, -30);
    thrown += throwOff(1835, 355, 140, 0);
    thrown += throwOff(980, 95, 0, -850);
    check(field.spawned() == spawned && field.exited() == exited + thrown, "snowball exits altered unrelated snowfall");
    validateAllIDs(field);

    // Window removal must preserve the same IDs, too.
    advance(field, 16, 110);
    advance(field, 14);
    const auto beforeRemoval = grains(field.windows()[0]);
    check(!beforeRemoval.empty(), "the moved window failed to accumulate later arrivals");
    field.setLedges({});
    check(field.windows().empty() && field.air().size() == beforeRemoval.size(), "window removal lost snow");
    for (const SnowField::Grain &grain : field.air())
        check(beforeRemoval.count(grain.id) == 1, "window removal replaced particles");
    advance(field, 6);
    validateAllIDs(field);
    std::cout << "Conserved " << field.spawned() << " unique particles, " << topMoved << " dropped from the bar, "
              << rolled + added << " rolled into one snowball, three balls stacked, " << thrown
              << " exited through open screen boundaries.\n";
}
