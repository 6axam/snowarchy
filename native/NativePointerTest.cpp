#include "NativePointer.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QDir>
#include <QLocalServer>
#include <QEventLoop>
#include <QTimer>
#include <iostream>
#include <cstdlib>
#include <QElapsedTimer>
#include <functional>

static void check(bool ok,const char *message) {if(!ok){std::cerr<<message<<'\n';std::exit(1);}}
static void wait(int ms) {QEventLoop loop;QTimer::singleShot(ms,&loop,&QEventLoop::quit);loop.exec();}
static void until(const std::function<bool()> &done) {
    QElapsedTimer elapsed;elapsed.start();
    while(!done() && elapsed.elapsed()<3000)wait(10);
}
int main(int argc,char **argv)
{
    QCoreApplication app(argc,argv);
    QTemporaryDir temp;
    qputenv("XDG_RUNTIME_DIR",temp.path().toUtf8());
    qputenv("HYPRLAND_INSTANCE_SIGNATURE","snowarchy-test");
    QDir().mkpath(temp.path()+"/hypr/snowarchy-test");
    QLocalServer server;
    check(server.listen(temp.path()+"/hypr/snowarchy-test/.socket.sock"),"fake socket failed");
    QByteArray response="{\"x\":123,\"y\":45}";
    int requests=0,changes=0;
    QObject::connect(&server,&QLocalServer::newConnection,&server,[&] {
        while(auto *peer=server.nextPendingConnection()) {
            QObject::connect(peer,&QLocalSocket::readyRead,peer,[&,peer] {
                check(peer->readAll()=="j/cursorpos","observer sent unexpected request");
                ++requests;
                const QByteArray payload=response;
                peer->write(payload.left(payload.size()/2));
                QTimer::singleShot(2,peer,[peer,payload] {
                    peer->write(payload.mid(payload.size()/2));peer->disconnectFromServer();
                });
            });
            QObject::connect(peer,&QLocalSocket::disconnected,peer,&QObject::deleteLater);
        }
    });
    NativePointer pointer;
    QObject::connect(&pointer,&NativePointer::positionChanged,&pointer,[&]{++changes;});
    pointer.setEnabled(true);until([&]{return changes>=1;});wait(100);
    check(changes==1 && pointer.globalX()==123 && pointer.globalY()==45,"fragmented reply or duplicate suppression failed");
    response="{\"x\":-40,\"y\":256}";until([&]{return pointer.globalX()==-40;});
    check(changes==2 && pointer.globalX()==-40,"negative multi-monitor coordinates failed");
    response="not JSON";wait(80);check(changes==2,"malformed reply changed coordinates");
    response=QByteArray(5000,' ')+"{\"x\":1,\"y\":2}";wait(80);check(changes==2,"oversize reply accepted");
    pointer.setEnabled(false);const int stopped=requests;wait(100);check(requests==stopped,"disabled observer kept polling");
    response="{\"x\":90,\"y\":18}";pointer.setEnabled(true);until([&]{return pointer.globalX()==90;});
    check(changes==3 && pointer.globalX()==90,"observer did not recover after bad replies");
    pointer.setEnabled(false);
    std::cout<<"PASS: local IPC fragmentation, duplicate suppression, negative coordinates, input bound and disable/recovery\n";
}
