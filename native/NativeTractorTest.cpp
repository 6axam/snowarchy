#include "NativeTractor.h"
#include <QGuiApplication>
#include <QQuickView>
#include <QImage>
#include <QEventLoop>
#include <QTimer>
#include <iostream>
#include <cstdlib>

static void check(bool ok,const char *message){if(!ok){std::cerr<<message<<'\n';std::exit(1);}}
static void settle(){QEventLoop loop;QTimer::singleShot(120,&loop,&QEventLoop::quit);loop.exec();}
static int changed(const QImage &image,const QRect &area=QRect()) {
    const QRect scan=area.isValid()?area.intersected(image.rect()):image.rect();
    int count=0;
    for(int y=scan.top();y<=scan.bottom();++y)for(int x=scan.left();x<=scan.right();++x)
        count+=image.pixelColor(x,y).rgb()!=qRgb(17,34,51);
    return count;
}
int main(int argc,char **argv)
{
    QGuiApplication app(argc,argv);check(argc==2,"atlas path missing");
    QImage atlas(argv[1]);check(atlas.size()==QSize(1024,512),"atlas size/asset missing");
    QQuickView view;view.resize(480,320);view.setColor(QColor(17,34,51));
    NativeTractor tractor(view.contentItem());tractor.setWidth(480);tractor.setHeight(320);
    tractor.setAtlasSource(QUrl::fromLocalFile(argv[1]));
    QVariantMap state{{"x",200},{"y",240},{"enabled",true},{"direction",1},{"wheelAngle",0.0},{"lift",0.0},{"headlights",true},{"horn",false}};
    tractor.setVehicle(state);view.show();settle();
    const auto normal=view.grabWindow();
    check(!normal.isNull() && changed(normal)>1000,"native tractor did not paint into actual scene graph");
    check(changed(normal)==changed(normal,QRect(130,140,160,125)),"tractor drew outside its small sprite area");
    state["wheelAngle"]=.8;tractor.setVehicle(state);settle();
    check(view.grabWindow()!=normal,"continuous wheel rotation disappeared");
    state["lift"]=1.0;state["direction"]=-1;state["horn"]=true;tractor.setVehicle(state);settle();
    const auto lifted=view.grabWindow();
    check(changed(lifted)>1000 && lifted!=normal,"lifted/mirrored/honking tractor did not change");
    tractor.setGarlandPhase(3.14);settle();check(view.grabWindow()!=lifted,"garlands did not change brightness");
    state["hidden"]=true;tractor.setVehicle(state);settle();check(changed(view.grabWindow())==0,"hidden tractor left sprites");
    state["hidden"]=false;state["enabled"]=false;tractor.setVehicle(state);settle();check(changed(view.grabWindow())==0,"disabled tractor left sprites");
    check(tractor.childItems().empty(),"live tractor recreated a QML artwork tree");
    std::cout<<"PASS: actual scene-graph tractor, atlas, bounded drawing, continuous wheels, lift/facing, garlands and hiding\n";
}
