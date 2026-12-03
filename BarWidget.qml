import QtQuick
import Quickshell
import Quickshell.Io
import qs.Ui
import qs.Commons as Commons

BarWidget {
    id: root
    moduleName: "maks.holiday-snow"
    readonly property string control: decodeURIComponent(Qt.resolvedUrl("service/control").toString().replace(/^file:\/\//, ""))
    property bool snowRunning: false
    property bool known: false
    property bool failed: false
    property int density: 1
    property real wind: 0
    property bool tractorWeekend: false
    implicitWidth: button.implicitWidth
    implicitHeight: button.implicitHeight
    Commons.Translations { id: strings; directory: Qt.resolvedUrl("i18n") }
    function refresh() { if (!status.running && !change.running) status.running = true }
    function action(command) {
        if (change.running) return
        change.command=[control, command]
        change.running=true
    }
    function toggle() { action("toggle") }
    Component.onCompleted: { change.command=[control,"restore"]; change.running=true }
    Component.onDestruction: Quickshell.execDetached([control, "unload"])
    Timer { interval: 2000; running: true; repeat: true; onTriggered: root.refresh() }
    IpcHandler { target: "maks.holiday-snow"; function toggle(): void { root.toggle() } }
    Process {
        id: status
        command: [root.control, "status"]
        stdout: SplitParser { onRead: data => {
            try { var s=JSON.parse(data); root.snowRunning=s.running; root.density=s.density; root.wind=s.wind; root.tractorWeekend=s.weekend===true; root.known=true } catch (_) {}
        } }
    }
    Process {
        id: change
        onExited: exitCode => { root.failed=exitCode!==0; Qt.callLater(root.refresh) }
    }
    BarIconButton {
        id: button
        anchors.fill: parent
        bar: root.bar
        text: "󰼶"
        active: root.snowRunning
        tooltipText: (!root.known ? strings.t("loading") : root.failed ? strings.t("error") : root.snowRunning ? strings.t("on") : strings.t("off")) + "\n" + strings.t("density" + root.density) + " · " + strings.t("wind").arg(root.wind) + "\n" + strings.t(root.tractorWeekend ? "weekendOn" : "weekendOff") + "\n" + strings.t("controls")
        interactive: !change.running
        onPressed: button => {
            if (button===Qt.LeftButton) root.toggle()
            else if(button===Qt.RightButton) root.action("density")
            else if(button===Qt.MiddleButton) root.action("weekend")
        }
        onWheelMoved: delta => root.action(delta>0 ? "wind-right" : "wind-left")
    }
}
