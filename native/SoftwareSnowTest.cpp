#include "SoftwareSnowNode.h"

#include <QGuiApplication>
#include <cstdlib>
#include <iostream>

namespace {
void check(bool okay, const char *message)
{
    if (!okay) { std::cerr << message << '\n'; std::exit(EXIT_FAILURE); }
}
QImage render(const SoftwareSnowNode &node)
{
    QImage image(384, 240, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    node.paint(painter);
    painter.end();
    return image;
}
void grainOn(SnowField::Bed &bed, int column, std::uint8_t tone)
{
    SnowField::Grain grain;
    grain.x = (column+.5f)*bed.spacing;
    grain.y = -.5f;
    grain.radius = 1.7f;
    grain.tone = tone;
    bed.columns[column].push_back(grain);
    bed.count = 1;
    bed.chunks[column/SnowField::columnsPerChunk].count = 1;
    bed.chunks[column/SnowField::columnsPerChunk].revision++;
}
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    SnowField field(123);
    field.setViewport(384, 240, 34);
    QImage atlas(160, 20, QImage::Format_ARGB32_Premultiplied);
    atlas.fill(Qt::white);
    SoftwareSnowNode node(nullptr, atlas);
    node.sync(field, QSizeF(384,240));
    auto image = render(node);
    for (int y=0;y<image.height();++y)
        for (int x=0;x<image.width();++x)
            check(qAlpha(image.pixel(x,y))==0,"empty software scene must remain transparent");

    auto &floor = const_cast<SnowField::Bed &>(field.floor());
    grainOn(floor,100,3);
    auto &air = const_cast<std::vector<SnowField::Grain> &>(field.air());
    SnowField::Grain airborne;
    airborne.x = 200; airborne.y = 50; airborne.radius = 1.7f;
    air.push_back(airborne);
    // Add a ledge to publish a bed revision, exactly as a real scene update does.
    field.setLedges({{QStringLiteral("window"),80,140,180}});
    grainOn(const_cast<SnowField::Bed &>(field.windows()[0]),50,3);
    node.sync(field, QSizeF(384,240));
    image = render(node);
    check(qAlpha(image.pixel(int(floor.x)+100,239))==255,"settled floor grain must cover its 1px cell");
    check(qAlpha(image.pixel(130,139))==255,"window grain must render relative to ledge position");
    check(qAlpha(image.pixel(200,50))>0,"airborne sprite disappeared in software renderer");
    check(qAlpha(image.pixel(205,50))==0,"air sprite exceeded its physical bounds");
    check(qAlpha(image.pixel(50,200))==0,"software renderer painted an empty region");

    // Rendering must not read live simulation vectors after synchronization.
    air.clear();
    floor.columns[100].clear();
    const auto snapshot = render(node);
    check(snapshot==image,"software render snapshot depended on mutable physics storage");
    std::cout << "PASS: transparent raster, airborne sprites, 1px floor/window grains and isolated snapshot.\n";
}
