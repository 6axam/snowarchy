// Rebuild the native atlas from the original Qt Quick artwork, without a desktop.
// g++ tests/export-tractor.cpp -o /tmp/export-tractor $(pkg-config --cflags --libs Qt6Quick Qt6Gui)
// QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software /tmp/export-tractor service/backend/TractorArtwork.qml service/backend/tractor-atlas.png
#include <QGuiApplication>
#include <QQuickView>
#include <QQuickItem>
#include <QImage>
#include <QPainter>
#include <QElapsedTimer>
#include <QThread>
#include <QVariantMap>
#include <QUrl>
#include <cmath>
#include <iostream>

int main(int argc,char **argv)
{
    QGuiApplication app(argc,argv);
    if(argc!=3)return 1;
    QQuickView view;
    QVariantMap vehicle{{"x",52},{"y",88},{"enabled",true},{"direction",1},{"lift",0.0},
        {"wheelAngle",0.0},{"headlights",true},{"horn",false}};
    view.setInitialProperties({{"vehicle",vehicle},{"exporting",true},{"width",112},{"height",96}});
    view.setColor(Qt::transparent);
    view.setSource(QUrl::fromLocalFile(argv[1]));
    if(view.status()==QQuickView::Error)return 2;
    view.show();
    auto *root=view.rootObject();
    auto render=[&](const char *part,double lift=0.0,double phase=0.0,bool headlights=true,bool horn=false) {
        vehicle["lift"]=lift;vehicle["headlights"]=headlights;vehicle["horn"]=horn;
        root->setProperty("vehicle",vehicle);
        root->setProperty("garlandPhase",phase);
        root->setProperty("renderPart",part);
        QElapsedTimer wait;wait.start();
        do{app.processEvents();QThread::msleep(1);}while(wait.elapsed()<24);
        return view.grabWindow();
    };
    QImage atlas(1024,512,QImage::Format_ARGB32_Premultiplied);atlas.fill(Qt::transparent);
    QPainter target(&atlas);
    for(int phase=0;phase<16;phase++) {
        const auto frame=render("body",0,phase*2*M_PI/16);
        target.drawImage((phase%8)*112,(phase/8)*96,frame);
    }
    for(int lift=0;lift<32;lift++) {
        const QRect crop(48,42,56,56); // Tractor-local x44,y12, same origin as native quads.
        target.drawImage((lift%16)*56,192+(lift/16)*56,render("arms",lift/31.0).copy(crop));
        target.drawImage((lift%16)*56,304+(lift/16)*56,render("bucket",lift/31.0).copy(crop));
    }
    target.drawImage(900,0,render("rear").copy(19,63,27,27));
    target.drawImage(936,0,render("front").copy(55,70,20,20));
    target.drawImage(900,40,render("beam").copy(72,54,40,18));
    target.drawImage(944,40,render("beam",0,0,true,true).copy(72,54,40,18));
    target.drawImage(900,65,render("headlight").copy(71,58,8,8));
    target.drawImage(912,65,render("headlight",0,0,false).copy(71,58,8,8));
    target.drawImage(900,80,render("horn",0,0,true,true).copy(50,21,48,22));
    const char *colors[]={"#ffcc6a","#ff797c","#98e2ec","#ffcc70","#ff777e","#a5eca2"};
    for(int color=0;color<6;color++) {
        root->setProperty("exportLampColor",colors[color]);
        for(int phase=0;phase<16;phase++)
            target.drawImage(phase*16,416+color*16,render("lamp",0,phase*2*M_PI/16).copy(3,5,16,16));
    }
    target.end();
    if(!atlas.save(argv[2]))return 3;
    std::cout<<"Saved "<<atlas.width()<<'x'<<atlas.height()<<" tractor atlas; decoded RGBA bytes "<<atlas.sizeInBytes()<<'\n';
}
