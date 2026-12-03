#include "NativeSnowObjects.h"
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QImage>
#include <QJSValue>
#include <QQuickWindow>
#include <QSGGeometryNode>
#include <QSGTextureMaterial>
#include <QSGRendererInterface>
#include <QSGRenderNode>
#include <QHash>
#include <array>
#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <mutex>
#include <vector>

namespace {
constexpr int atlasWidth=512,atlasHeight=128,maxBalls=64,maxSprites=maxBalls*20;
QImage makeAtlas()
{
    QImage image(atlasWidth,atlasHeight,QImage::Format_ARGB32_Premultiplied);image.fill(Qt::transparent);
    QPainter painter(&image);painter.setRenderHint(QPainter::Antialiasing,true);painter.setPen(Qt::NoPen);
    QLinearGradient gradient(0,0,0,128);gradient.setColorAt(0,QColor("#ffffff"));
    gradient.setColorAt(.55,QColor("#f0f7fd"));gradient.setColorAt(1,QColor("#bfd6e5"));
    painter.setBrush(gradient);painter.drawEllipse(QRectF(0,0,128,128));
    painter.setBrush(QColor("#d2e5ef"));painter.drawEllipse(QRectF(128,0,128,128));
    painter.setBrush(QColor(38,60,75,31));painter.drawEllipse(QRectF(256,0,64,64));
    painter.setBrush(QColor(38,60,75,51));painter.drawEllipse(QRectF(320,0,64,64));
    painter.setBrush(QColor(255,255,255,102));painter.drawEllipse(QRectF(384,0,16,16));
    painter.setBrush(QColor("#26313c"));painter.drawEllipse(QRectF(400,0,16,16));
    painter.setBrush(QColor("#34414c"));painter.drawEllipse(QRectF(416,0,16,16));
    painter.setBrush(QColor("#e38a38"));QPainterPath nose;nose.moveTo(384,32);nose.lineTo(448,44.8);nose.lineTo(384,64);nose.closeSubpath();painter.drawPath(nose);
    return image;
}
struct Sprite{QRectF target,source;QPointF center;float angle=0;};
struct DrawList{
    std::vector<Sprite> sprites;QRectF bounds;
    void add(QRectF rect,QRectF source,QPointF center,float angle=0){if(sprites.size()<maxSprites)sprites.push_back({rect,source,center,angle});}
};
QVariantMap asMap(const QVariant &value){return value.metaType()==QMetaType::fromType<QJSValue>()?qvariant_cast<QJSValue>(value).toVariant().toMap():value.toMap();}
DrawList commands(const QVariantList &values)
{
    DrawList draw;draw.sprites.reserve(std::min(int(values.size()),maxBalls)*16);
    struct Ball{QString key,support;float x,y,r,angle;bool held;};
    std::vector<Ball> balls;balls.reserve(std::min(int(values.size()),maxBalls));QHash<QString,int> lookup;QHash<QString,bool> hasChild;
    for(const auto &value:values){
        if(balls.size()>=maxBalls)break;
        const auto v=asMap(value);Ball ball{v.value("key").toString(),v.value("support","0").toString(),v.value("x").toFloat(),v.value("y").toFloat(),v.value("radius").toFloat(),v.value("angle").toFloat(),v.value("held").toBool()};
        if(!std::isfinite(ball.x)||!std::isfinite(ball.y)||!std::isfinite(ball.r)||!std::isfinite(ball.angle)||ball.r<=0)continue;
        lookup[ball.key]=int(balls.size());if(ball.support!="0")hasChild[ball.support]=true;balls.push_back(std::move(ball));
    }
    for(const auto &ball:balls){
        const float r=ball.r,d=2*r;const QPointF center(ball.x,ball.y);
        draw.bounds=draw.bounds.united(QRectF(ball.x-r-2,ball.y-r-2,d+7,d+8));
        draw.add({-r+2,-r+3,d,d},{ball.held?320.0:256.0,0,64,64},center);
        // A separate outer disk keeps the border one screen pixel at every radius.
        draw.add({-r,-r,d,d},{128,0,128,128},center);
        if(d>2)draw.add({-r+1,-r+1,d-2,d-2},{0,0,128,128},center);
        for(int i=0;i<7;i++)draw.add({d*(.24+.09*(i%5))-r,d*(.24+.12*(i%4))-r,2,2},{384,0,16,16},center,ball.angle);
        int depth=0;QString support=ball.support;
        while(support!="0" && depth<32){++depth;auto it=lookup.find(support);if(it==lookup.end())break;support=balls[it.value()].support;}
        const bool buttons=hasChild.value(ball.key),head=depth>=2 && !buttons;
        if(head){
            const float eye=std::max(2.0f,d*.08f);
            draw.add({d*.32-r,d*.36-r,eye,eye},{400,0,16,16},center);
            draw.add({d*.59-r,d*.36-r,eye,eye},{400,0,16,16},center);
            draw.add({d*.47-r,d*.46-r,d*.34,d*.14},{384,32,64,32},center);
            for(int i=0;i<3;i++)draw.add({d*.39-r+i*(2+d*.035),d*.68-r,2,2},{416,0,16,16},center);
        }
        if(buttons){
            const float size=std::max(3.0f,r*.16f);
            for(int i=0;i<2;i++)draw.add({d*.46-r,d*.35-r+i*(size+d*.12),size,size},{416,0,16,16},center);
        }
    }
    return draw;
}
struct Atlas{QImage image;std::unique_ptr<QSGTexture> texture;};
std::shared_ptr<Atlas> atlasFor(QQuickWindow *window,bool software)
{
    static std::map<QQuickWindow *,std::weak_ptr<Atlas>> cache;static std::mutex mutex;std::lock_guard guard(mutex);
    if(auto atlas=cache[window].lock())return atlas;
    auto atlas=std::make_shared<Atlas>();auto image=makeAtlas();
    if(software)atlas->image=std::move(image);else atlas->texture.reset(window->createTextureFromImage(image));
    cache[window]=atlas;
    for(auto it=cache.begin();it!=cache.end();)if(it->second.expired())it=cache.erase(it);else ++it;
    return atlas;
}
class GpuObjects final:public QSGGeometryNode{
public:
    explicit GpuObjects(std::shared_ptr<Atlas> atlas):m_atlas(std::move(atlas)){
        auto *mesh=new QSGGeometry(QSGGeometry::defaultAttributes_TexturedPoint2D(),0,0,QSGGeometry::UnsignedShortType);
        mesh->setDrawingMode(QSGGeometry::DrawTriangles);mesh->setVertexDataPattern(QSGGeometry::DynamicPattern);mesh->setIndexDataPattern(QSGGeometry::StaticPattern);
        setGeometry(mesh);setFlag(OwnsGeometry);auto *material=new QSGTextureMaterial;
        material->setTexture(m_atlas->texture.get());material->setFiltering(QSGTexture::Linear);setMaterial(material);setFlag(OwnsMaterial);
    }
    void sync(const DrawList &draw){
        const int count=int(draw.sprites.size());auto *mesh=geometry();
        if(count>m_capacity){m_capacity=std::min(maxSprites,std::max(count,m_capacity+m_capacity/2+16));mesh->allocate(m_capacity*4,m_capacity*6);auto *indices=mesh->indexDataAsUShort();
            for(int i=0;i<m_capacity;i++){const int b=i*4;*indices++=b;*indices++=b+1;*indices++=b+2;*indices++=b+2;*indices++=b+1;*indices++=b+3;}}
        mesh->setVertexCount(count*4);mesh->setIndexCount(count*6);auto *out=mesh->vertexDataAsTexturedPoint2D();
        for(const auto &sprite:draw.sprites){const auto &r=sprite.target;const auto &uv=sprite.source;const float c=sprite.angle==0?1:std::cos(sprite.angle),s=sprite.angle==0?0:std::sin(sprite.angle);
            const auto vertex=[&](float x,float y,float u,float v){(out++)->set(sprite.center.x()+c*x-s*y,sprite.center.y()+s*x+c*y,u/atlasWidth,v/atlasHeight);};
            vertex(r.left(),r.top(),uv.left(),uv.top());vertex(r.left(),r.bottom(),uv.left(),uv.bottom());vertex(r.right(),r.top(),uv.right(),uv.top());vertex(r.right(),r.bottom(),uv.right(),uv.bottom());}
        mesh->markVertexDataDirty();markDirty(DirtyGeometry);
    }
private:std::shared_ptr<Atlas> m_atlas;int m_capacity=0;
};
class RasterObjects final:public QSGRenderNode{
public:
    RasterObjects(QQuickWindow *window,std::shared_ptr<Atlas> atlas):m_window(window),m_atlas(std::move(atlas)){}
    RenderingFlags flags()const override{return BoundedRectRendering;}QRectF rect()const override{return m_draw.bounds;}
    void sync(DrawList draw){m_draw=std::move(draw);markDirty(DirtyGeometry|DirtyMaterial);}
    void render(const RenderState *state)override{
        auto *p=static_cast<QPainter *>(m_window->rendererInterface()->getResource(m_window,QSGRendererInterface::PainterResource));if(!p)return;
        p->save();if(const auto *clip=state->clipRegion())p->setClipRegion(*clip,Qt::ReplaceClip);p->setTransform(matrix()->toTransform());p->setOpacity(inheritedOpacity());p->setRenderHint(QPainter::SmoothPixmapTransform,true);
        for(const auto &sprite:m_draw.sprites){p->save();p->translate(sprite.center);p->rotate(sprite.angle*180/3.14159265358979323846);p->drawImage(sprite.target,m_atlas->image,sprite.source);p->restore();}p->restore();
    }
private:QQuickWindow *m_window;std::shared_ptr<Atlas>m_atlas;DrawList m_draw;
};
class ObjectScene final:public QSGNode{
public:
    explicit ObjectScene(QQuickWindow *window){const bool software=window->rendererInterface()->graphicsApi()==QSGRendererInterface::Software;auto atlas=atlasFor(window,software);if(software){raster=new RasterObjects(window,atlas);appendChildNode(raster);}else if(atlas->texture){gpu=new GpuObjects(atlas);appendChildNode(gpu);}}
    void sync(DrawList draw){if(gpu)gpu->sync(draw);if(raster)raster->sync(std::move(draw));}
private:GpuObjects *gpu=nullptr;RasterObjects *raster=nullptr;
};
}
NativeSnowObjects::NativeSnowObjects(QQuickItem *parent):QQuickItem(parent){setFlag(ItemHasContents);}
void NativeSnowObjects::setBallStates(const QVariantList &values){if(m_balls==values)return;m_balls=values;update();emit ballStatesChanged();}
QSGNode *NativeSnowObjects::updatePaintNode(QSGNode *oldNode,UpdatePaintNodeData *){auto *scene=static_cast<ObjectScene *>(oldNode);if(!scene)scene=new ObjectScene(window());scene->sync(commands(m_balls));return scene;}
