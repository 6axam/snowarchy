#include "NativeTractor.h"
#include <QImage>
#include <QPainter>
#include <QQuickWindow>
#include <QSGGeometryNode>
#include <QSGTextureMaterial>
#include <QSGRendererInterface>
#include <QSGRenderNode>
#include <array>
#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <mutex>

namespace {
constexpr float pi=3.14159265358979323846f;
constexpr int atlasWidth=1024,atlasHeight=512,maxQuads=16;
struct Sprite {QRectF target,source;QPointF center;float angle=0;};
struct DrawList {
    std::array<Sprite,maxQuads> sprites;
    int count=0,direction=1;
    float x=0,y=0;
    void add(QRectF target,QRectF source,QPointF center={},float angle=0) {
        if(count<maxQuads)sprites[count++]={target,source,center,angle};
    }
    QRectF bounds() const {return QRectF(x-70,y-100,160,120);}
};
int phaseFrame(float phase) {
    phase=std::fmod(phase,2*pi);
    if(phase<0)phase+=2*pi;
    return int(std::lround(phase*(16/(2*pi))))%16;
}
DrawList commands(const QVariantMap &vehicle,bool agitated,float phase)
{
    DrawList list;
    if(!vehicle.value("enabled").toBool() || vehicle.value("hidden").toBool())return list;
    list.x=vehicle.value("x").toFloat();list.y=vehicle.value("y").toFloat();
    list.direction=vehicle.value("direction",1).toInt()<0?-1:1;
    const float wheel=vehicle.value("wheelAngle").toFloat();
    const float lift=std::clamp(std::max(vehicle.value("lift").toFloat(),
        agitated ? .3f+.25f*std::sin(wheel*6) : 0.0f),0.0f,1.0f);
    const int pose=std::clamp(int(std::lround(lift*31)),0,31);
    const float poseLift=float(pose)/31;
    const bool horn=vehicle.value("horn").toBool() || agitated;
    if(vehicle.value("headlights",true).toBool())
        list.add({20,-34,40,18},{horn?944.0:900.0,40,40,18});
    const int frame=phaseFrame(phase);
    list.add({-52,-88,112,96},{double((frame%8)*112),double((frame/8)*96),112,96});
    list.add({-4,-46,56,56},{double((pose%16)*56),double(192+(pose/16)*56),56,56});
    const auto lamp=[&](int color,float offset,QPointF center,float angle=0) {
        list.add({-8,-8,16,16},{double(phaseFrame(phase+offset)*16),double(416+color*16),16,16},center,angle);
    };
    lamp(0,1,{3,-24});lamp(1,2,{12,-21});lamp(2,3,{20,-14-poseLift*15});
    // The same continuous rotation as the original Tire component, including direction.
    list.add({-13.5,-13.5,27,27},{900,0,27,27},{-19.5,-11.5},wheel*list.direction);
    list.add({-10,-10,20,20},{936,0,20,20},{13,-8},wheel*list.direction*(23.0f/16));
    list.add({-4,-46,56,56},{double((pose%16)*56),double(304+(pose/16)*56),56,56});
    const float angle=poseLift*38*pi/180,c=std::cos(angle),s=std::sin(angle);
    const auto bucketLamp=[&](int color,float offset,float x,float y) {
        const float dy=y-22;
        lamp(color,offset,{17+c*x-s*dy,-poseLift*15+s*x+c*dy},angle);
    };
    bucketLamp(3,2,6,16);bucketLamp(4,4,14,18);bucketLamp(5,6,22,17);
    list.add({19,-30,8,8},{vehicle.value("headlights",true).toBool()?900.0:912.0,65,8,8});
    if(horn)list.add({-2,-67,48,22},{900,80,48,22});
    return list;
}
struct Atlas {
    QImage image;
    std::unique_ptr<QSGTexture> texture;
};
std::shared_ptr<Atlas> atlasFor(QQuickWindow *window,const QString &path,bool software)
{
    // A helper shares the main tractor's texture. The weak cache never keeps a
    // dead scene graph/context alive; actual resources die on the render thread.
    using Key=std::pair<QQuickWindow *,QString>;
    static std::map<Key,std::weak_ptr<Atlas>> cache;
    static std::mutex mutex;
    std::lock_guard lock(mutex);
    const Key key{window,path};
    if(auto atlas=cache[key].lock())return atlas;
    auto atlas=std::make_shared<Atlas>();
    QImage image(path);
    if(image.size()!=QSize(atlasWidth,atlasHeight)) {
        qWarning("Snowarchy: tractor atlas is missing or has an invalid size");
    } else if(software)atlas->image=std::move(image);
    else atlas->texture.reset(window->createTextureFromImage(image));
    cache[key]=atlas;
    // Purge stale path/window keys after asset reloads and screen changes.
    for(auto it=cache.begin();it!=cache.end();) {
        if(it->second.expired())it=cache.erase(it);else ++it;
    }
    return atlas;
}
class GpuTractor final : public QSGGeometryNode {
public:
    explicit GpuTractor(std::shared_ptr<Atlas> atlas):m_atlas(std::move(atlas)) {
        auto *geometry=new QSGGeometry(QSGGeometry::defaultAttributes_TexturedPoint2D(),4*maxQuads,6*maxQuads,QSGGeometry::UnsignedShortType);
        geometry->setDrawingMode(QSGGeometry::DrawTriangles);
        geometry->setVertexDataPattern(QSGGeometry::DynamicPattern);
        geometry->setIndexDataPattern(QSGGeometry::StaticPattern);
        auto *indices=geometry->indexDataAsUShort();
        for(int i=0;i<maxQuads;++i){const int b=i*4;*indices++=b;*indices++=b+1;*indices++=b+2;*indices++=b+2;*indices++=b+1;*indices++=b+3;}
        setGeometry(geometry);setFlag(OwnsGeometry);
        auto *material=new QSGTextureMaterial;
        material->setTexture(m_atlas->texture.get());material->setFiltering(QSGTexture::Linear);
        setMaterial(material);setFlag(OwnsMaterial);
    }
    void sync(const DrawList &list) {
        auto *mesh=geometry();mesh->setVertexCount(list.count*4);mesh->setIndexCount(list.count*6);
        auto *out=mesh->vertexDataAsTexturedPoint2D();
        for(int i=0;i<list.count;i++) {
            const auto &sprite=list.sprites[i];const auto &r=sprite.target;const auto &uv=sprite.source;
            const float c=std::cos(sprite.angle),s=std::sin(sprite.angle);
            const auto vertex=[&](float x,float y,float u,float v) {
                const float localX=sprite.center.x()+c*x-s*y,localY=sprite.center.y()+s*x+c*y;
                (out++)->set(list.x+list.direction*localX,list.y+localY,u/atlasWidth,v/atlasHeight);
            };
            vertex(r.left(),r.top(),uv.left(),uv.top());vertex(r.left(),r.bottom(),uv.left(),uv.bottom());
            vertex(r.right(),r.top(),uv.right(),uv.top());vertex(r.right(),r.bottom(),uv.right(),uv.bottom());
        }
        mesh->markVertexDataDirty();markDirty(DirtyGeometry);
    }
private:
    std::shared_ptr<Atlas> m_atlas;
};
class RasterTractor final : public QSGRenderNode {
public:
    RasterTractor(QQuickWindow *window,std::shared_ptr<Atlas> atlas):m_window(window),m_atlas(std::move(atlas)){}
    RenderingFlags flags() const override{return BoundedRectRendering;}
    QRectF rect() const override{return m_commands.bounds();}
    void sync(const DrawList &list){m_commands=list;markDirty(DirtyGeometry|DirtyMaterial);}
    void render(const RenderState *state) override {
        auto *p=static_cast<QPainter *>(m_window->rendererInterface()->getResource(m_window,QSGRendererInterface::PainterResource));
        if(!p)return;
        p->save();
        if(const auto *clip=state->clipRegion())p->setClipRegion(*clip,Qt::ReplaceClip);
        p->setTransform(matrix()->toTransform());p->setOpacity(inheritedOpacity());
        p->translate(m_commands.x,m_commands.y);p->scale(m_commands.direction,1);
        p->setRenderHint(QPainter::SmoothPixmapTransform,true);
        for(int i=0;i<m_commands.count;i++){
            const auto &sprite=m_commands.sprites[i];p->save();p->translate(sprite.center);
            p->rotate(sprite.angle*180/pi);p->drawImage(sprite.target,m_atlas->image,sprite.source);p->restore();
        }
        p->restore();
    }
private:
    QQuickWindow *m_window;
    std::shared_ptr<Atlas> m_atlas;
    DrawList m_commands;
};
class TractorScene final : public QSGNode {
public:
    TractorScene(QQuickWindow *window,QString path):source(std::move(path)) {
        const bool software=window->rendererInterface()->graphicsApi()==QSGRendererInterface::Software;
        auto atlas=atlasFor(window,source,software);
        if(software && !atlas->image.isNull()){raster=new RasterTractor(window,atlas);appendChildNode(raster);}
        else if(atlas->texture){gpu=new GpuTractor(atlas);appendChildNode(gpu);}
    }
    void sync(const DrawList &list){if(gpu)gpu->sync(list);if(raster)raster->sync(list);}
    QString source;
private:
    GpuTractor *gpu=nullptr;RasterTractor *raster=nullptr;
};
}
NativeTractor::NativeTractor(QQuickItem *parent):QQuickItem(parent){setFlag(ItemHasContents);}
void NativeTractor::setVehicle(const QVariantMap &value){if(m_vehicle==value)return;m_vehicle=value;update();emit vehicleChanged();}
void NativeTractor::setAgitated(bool value){if(m_agitated==value)return;m_agitated=value;update();emit agitatedChanged();}
void NativeTractor::setGarlandPhase(qreal value){if(!std::isfinite(value)||m_phase==value)return;m_phase=value;update();emit garlandPhaseChanged();}
void NativeTractor::setAtlasSource(const QUrl &value){if(m_source==value)return;m_source=value;update();emit atlasSourceChanged();}
QSGNode *NativeTractor::updatePaintNode(QSGNode *oldNode,UpdatePaintNodeData *) {
    const QString path=m_source.isLocalFile()?m_source.toLocalFile():m_source.toString();
    auto *scene=static_cast<TractorScene *>(oldNode);
    if(scene && scene->source!=path){delete scene;scene=nullptr;}
    if(!scene)scene=new TractorScene(window(),path);
    scene->sync(commands(m_vehicle,m_agitated,float(m_phase)));
    return scene;
}
