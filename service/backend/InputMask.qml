import QtQuick
import Quickshell
import HolidaySnow 1.0

Region {
    id: mask
    required property var rects
    property Component regionFactory: Component { Region {} }
    property NativeInputMask updater: NativeInputMask {
        target: mask
        factory: mask.regionFactory
        rects: mask.rects
    }
}
