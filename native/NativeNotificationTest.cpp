#include "NativeSnow.h"
#include <QGuiApplication>
#include <QMetaProperty>
#include <QJsonDocument>
#include <QJsonObject>
#include <QEventLoop>
#include <QTimer>
#include <cstdlib>
#include <utility>
#include <iostream>

namespace {
void check(bool ok,const char *message) {if(!ok){std::cerr<<message<<'\n';std::exit(1);}}
class Scene : public NativeSnow {
public:
    void complete() { componentComplete(); }
};
}

int main(int argc,char **argv)
{
    QGuiApplication app(argc,argv);
    Scene scene;
    scene.setRunning(false);
    scene.setWidth(640);scene.setHeight(360);scene.complete();
    int tractors=0,helpers=0,balls=0,smears=0,rects=0,all=0;
    QObject::connect(&scene,&NativeSnow::tractorStateChanged,&scene,[&]{++tractors;});
    QObject::connect(&scene,&NativeSnow::helperTractorStateChanged,&scene,[&]{++helpers;});
    QObject::connect(&scene,&NativeSnow::ballStatesChanged,&scene,[&]{++balls;});
    QObject::connect(&scene,&NativeSnow::smearStatesChanged,&scene,[&]{++smears;});
    QObject::connect(&scene,&NativeSnow::ballRectsChanged,&scene,[&]{++rects;});
    QObject::connect(&scene,&NativeSnow::objectsChanged,&scene,[&]{++all;});
    scene.setTractorAction("engineOff");
    scene.setTractorAction("slow");
    scene.setTractorAction("work");
    check(tractors==3 && all==3,"tractor updates did not notify focused and compatibility observers");
    check(helpers==0 && balls==0 && smears==0 && rects==0,"tractor-only changes invalidated unrelated properties");
    scene.setTractorAction("work");
    check(tractors==3 && all==3,"unchanged snapshot emitted notifications");
    scene.setTractorEnabled(false);
    check(tractors==4 && all==4 && helpers==0,"disabling tractor invalidated unchanged helper state");
    const auto *meta=scene.metaObject();
    for (const auto &entry : {std::pair<const char *,const char *>{"tractorState","tractorStateChanged"},
             {"helperTractorState","helperTractorStateChanged"},{"ballStates","ballStatesChanged"},
             {"smearStates","smearStatesChanged"},{"ballRects","ballRectsChanged"}}) {
        const auto property=meta->property(meta->indexOfProperty(entry.first));
        check(property.notifySignal().name()==entry.second,"QML property is wired to a broad notification");
    }
    const auto stats=QJsonDocument::fromJson(scene.stats().toUtf8()).object();
    check(stats.contains("nativeTickUsPerFrame") && stats["tickProfileSamples"].toInt()==0,
        "profiling stats absent or included a frame that never ran");
    std::cout<<"PASS: focused scene notifications, unchanged values, compatibility signal and profiling schema\n";
}
