#include "NativeSnow.h"
#include "NativePointer.h"
#include "NativeInputMask.h"
#include "NativeTractor.h"
#include "NativeSnowObjects.h"

#include <QQmlExtensionPlugin>
#include <qqml.h>

class SnowPlugin : public QQmlExtensionPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QQmlExtensionInterface_iid)

public:
    void registerTypes(const char *uri) override
    {
        qmlRegisterType<NativeSnow>(uri, 1, 0, "NativeSnow");
        qmlRegisterType<NativePointer>(uri, 1, 0, "NativePointer");
        qmlRegisterType<NativeInputMask>(uri, 1, 0, "NativeInputMask");
        qmlRegisterType<NativeTractor>(uri, 1, 0, "NativeTractor");
        qmlRegisterType<NativeSnowObjects>(uri, 1, 0, "NativeSnowObjects");
    }
};

#include "SnowPlugin.moc"
