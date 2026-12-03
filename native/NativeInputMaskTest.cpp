#include "NativeInputMask.h"
#include <QCoreApplication>
#include <QQmlEngine>
#include <QQmlListProperty>
#include <QRectF>
#include <iostream>
#include <cstdlib>

class RegionRoot : public QObject {
    Q_OBJECT
    Q_PROPERTY(QQmlListProperty<QObject> regions READ regions)
public:
    QQmlListProperty<QObject> regions(){return {this,&items};}
    QList<QObject*> items;
};
static void check(bool ok,const char *message){if(!ok){std::cerr<<message<<'\n';std::exit(1);}}
int main(int argc,char **argv)
{
    QCoreApplication app(argc,argv);
    QQmlEngine engine;
    QQmlComponent factory(&engine);
    factory.setData("import QtQml\nQtObject { property int x:0; property int y:0; property int width:0; property int height:0; property int radius:0; property int moves:0; onXChanged:moves++ }",QUrl());
    check(factory.isReady(),"test region factory not ready");
    RegionRoot target;
    NativeInputMask mask;
    mask.setTarget(&target);mask.setFactory(&factory);
    check(target.items.empty(),"empty mask captured clicks");
    mask.setRects({QRectF(10.2,20.4,40,40)});
    check(target.items.size()==1 && mask.regionCount()==1,"mask did not create one circle");
    auto *first=target.items[0];
    check(first->property("x")==10 && first->property("y")==20 && first->property("radius")==20,"circle bounds changed");
    const int moves=first->property("moves").toInt();
    mask.setRects({QRectF(10.8,20.7,40,40)});
    check(first->property("moves").toInt()==moves,"subpixel movement invalidated integer click mask");
    mask.setRects({QRectF(12.1,22,40,40),QRectF(100,80,30,30)});
    check(target.items.size()==2 && target.items[0]==first && first->property("x")==12,"growing/moving mask rebuilt survivor");
    mask.setRects({QRectF(13,24,40,40)});
    check(target.items.size()==1 && target.items[0]==first,"shrinking mask destroyed survivor");
    mask.setRects({QRectF(5,5,-10,10),QRectF(5,5,0,0)});
    check(target.items.empty(),"invalid rectangle captured clicks");
    QVariantList many;for(int i=0;i<40;++i)many.push_back(QRectF(i*2,10,5,5));
    mask.setRects(many);check(mask.regionCount()==33,"mask did not respect ball count bound");
    mask.setRects({});check(target.items.empty() && mask.regionCount()==0,"clear left click-blocking regions");
    auto *temporary=new RegionRoot;
    mask.setTarget(temporary);mask.setRects({QRectF(5,5,20,20)});
    delete temporary;
    mask.setRects({}); // A QML window may disappear before its updater.
    std::cout<<"PASS: native click masks, pixel bounds, no-op update, reuse, removal, cap and target destruction\n";
}
#include "NativeInputMaskTest.moc"
