import QtQuick
import HolidaySnow 1.0

NativeTractor {
    id: root
    atlasSource: Qt.resolvedUrl("tractor-atlas.png")
    visible: !!vehicle && vehicle.enabled === true && vehicle.hidden !== true
    Timer {
        interval:200;repeat:true;running:root.visible
        onTriggered:root.garlandPhase=(root.garlandPhase+.45)%(2*Math.PI)
    }
}
