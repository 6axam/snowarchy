#include "NativeInputMask.h"
#include <QQmlContext>
#include <QQmlListReference>
#include <QRectF>
#include <QDebug>
#include <cmath>
#include <algorithm>

NativeInputMask::~NativeInputMask(){clear();}
void NativeInputMask::clear()
{
    if(m_target) {
        QQmlListReference list(m_target,"regions");
        if(list.isValid() && list.canClear())list.clear();
    }
    for(auto &region:m_regions)if(region)delete region;
    const bool had=!m_regions.empty();
    m_regions.clear();
    if(had)emit regionCountChanged();
}
void NativeInputMask::setTarget(QObject *value)
{
    if(m_target==value)return;
    clear();m_target=value;emit targetChanged();sync();
}
void NativeInputMask::setFactory(QQmlComponent *value)
{
    if(m_factory==value)return;
    clear();m_factory=value;emit factoryChanged();sync();
}
void NativeInputMask::setRects(const QVariantList &value)
{
    if(m_rects==value)return;
    m_rects=value;emit rectsChanged();sync();
}
void NativeInputMask::sync()
{
    if(!m_target || !m_factory || !m_factory->isReady())return;
    QQmlListReference list(m_target,"regions");
    if(!list.isValid() || !list.canAppend() || !list.canClear())return;
    std::vector<QRect> bounds;
    bounds.reserve(std::min(qsizetype(33),m_rects.size()));
    for(const auto &value:m_rects) {
        const QRectF r=value.toRectF();
        if(!std::isfinite(r.x()) || !std::isfinite(r.y()) || !std::isfinite(r.width()) || !std::isfinite(r.height())
            || r.width()<=0 || r.height()<=0)continue;
        bounds.emplace_back(int(std::floor(r.x())),int(std::floor(r.y())),int(std::ceil(r.width())),int(std::ceil(r.height())));
        if(bounds.size()==33)break; // Same maximum as SnowField's ball count.
    }
    const bool resize=bounds.size()!=m_regions.size();
    if(resize) {
        // Remove references before destroying an excess region. Existing region
        // objects survive count changes; normal movement never reallocates them.
        list.clear();
        while(m_regions.size()>bounds.size()) {
            if(m_regions.back())delete m_regions.back();
            m_regions.pop_back();
        }
        while(m_regions.size()<bounds.size()) {
            QObject *region=m_factory->create(qmlContext(m_target));
            if(!region){qWarning()<<"Snowarchy input region:"<<m_factory->errors();break;}
            region->setParent(m_target);
            m_regions.push_back(region);
        }
    }
    for(std::size_t i=0;i<m_regions.size();++i) {
        QObject *region=m_regions[i];if(!region)continue;
        const QRect &r=bounds[i];
        const auto set=[region](const char *name,int value) {
            if(region->property(name).toInt()!=value)region->setProperty(name,value);
        };
        set("x",r.x());set("y",r.y());set("width",r.width());set("height",r.height());
        set("radius",std::min(r.width(),r.height())/2);
        if(resize)list.append(region);
    }
    if(resize)emit regionCountChanged();
}
