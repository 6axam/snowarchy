import QtQuick
import Quickshell
import Quickshell.Io
import Quickshell.Hyprland
import Quickshell.Wayland
import HolidaySnow 1.0
import "WindowGeometry.js" as WindowGeometry

ShellRoot {
    id: root
    property real pointerX: -9999
    property real pointerY: -9999
    property double pointerTime: 0
    property int density: 1
    property real breeze: 0
    property bool tractorOn: true
    FileView {
        id: settings
        path: Quickshell.env("HOME") + "/.local/state/holiday-snow/weather.json"
        watchChanges: true
        onFileChanged: reload()
        onLoaded: {
            try {
                var v=JSON.parse(text())
                root.density=Math.max(0,Math.min(2,Number(v.density)||0))
                root.breeze=Math.max(-100,Math.min(100,Number(v.wind)||0))
                root.tractorOn=v.tractor !== false
            } catch (_) {}
        }
    }
    Process {
        command: ["python3", decodeURIComponent(Qt.resolvedUrl("pointer-observer.py").toString().replace(/^file:\/\//,""))]
        running: true
        stdout: SplitParser { onRead: data => {
            try {
                var p=JSON.parse(data)
                root.pointerX=p[0]; root.pointerY=p[1]; root.pointerTime=Date.now()
            } catch (_) {}
        } }
    }
    Variants {
        model: Quickshell.screens
        PanelWindow {
            id: snow
            required property var modelData
            screen: modelData
            color: "transparent"
            anchors { top: true; bottom: true; left: true; right: true }
            exclusionMode: ExclusionMode.Ignore
            WlrLayershell.layer: WlrLayer.Overlay
            WlrLayershell.keyboardFocus: WlrKeyboardFocus.None
            WlrLayershell.namespace: "holiday-snow"
            property var windowShelves: []
            property real lastX: 0
            property real lastY: 0
            property double lastMove: 0
            property bool dragging: false
            property real throwVX: 0
            property real throwVY: 0
            mask: InputMask { rects: simulation.ballRects }
            visible: !fullscreen
            property bool fullscreen: false
            property int barFloor: 34

            function refreshWindows() {
                var monitor = Hyprland.monitorFor(screen)
                if (!monitor || !monitor.activeWorkspace) return
                var reserved=monitor.lastIpcObject ? monitor.lastIpcObject.reserved : null
                barFloor=reserved && reserved[1]>0 ? reserved[1] : 34
                var clients=[]
                for(var t of Hyprland.toplevels.values) {
                    var d=t.lastIpcObject
                    if(!d)continue
                    clients.push(d)
                }
                var current=WindowGeometry.scene(clients,{x:screen.x,y:screen.y,width:width,height:height},monitor.activeWorkspace.id,barFloor)
                windowShelves=current.ledges
                fullscreen=current.fullscreen
            }
            function shovel(x, y) {
                if(dragging && x===lastX && y===lastY) return
                var now = Date.now(), dt = (now-lastMove)/1000
                if (!lastMove || dt > .4) { lastX=x; lastY=y; dt=.033 }
                if(dragging) {
                    throwVX=.5*throwVX+.5*(x-lastX)/Math.max(.008,dt)
                    throwVY=.5*throwVY+.5*(y-lastY)/Math.max(.008,dt)
                    simulation.drag(x,y,Math.max(.008,dt))
                } else simulation.brush(x,y,lastX,lastY,Math.max(.008,dt))
                lastX=x; lastY=y; lastMove=now
            }
            NativeSnow {
                id: simulation
                anchors.fill: parent
                topY: snow.barFloor
                running: !snow.fullscreen
                wind: root.breeze
                tractorEnabled: root.tractorOn
                ledges: snow.windowShelves
                emissionRate: [80,180,340][root.density]
            }
            TractorCharacter {
                id: tractorCharacter
                anchors.fill:parent
                engine:simulation
                screenName:snow.screen.name
                pointerX:root.pointerX-snow.screen.x
                pointerY:root.pointerY-snow.screen.y
                active:!snow.fullscreen && root.tractorOn
            }
            SnowObjects { anchors.fill: parent; engine: simulation }
            MouseArea {
                anchors.fill:parent
                acceptedButtons:Qt.LeftButton
                hoverEnabled:true
                cursorShape:snow.dragging ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                onPressed:event => {
                    snow.dragging=simulation.press(event.x,event.y)
                    if(!snow.dragging) {event.accepted=false;return}
                    snow.lastX=event.x;snow.lastY=event.y;snow.lastMove=Date.now()
                    snow.throwVX=0;snow.throwVY=0
                }
                onPositionChanged:event => {if(snow.dragging)snow.shovel(event.x,event.y)}
                onReleased:event => {
                    if(!snow.dragging)return
                    var still=Date.now()-snow.lastMove>130
                    simulation.release(still?0:snow.throwVX,still?0:snow.throwVY)
                    snow.dragging=false;snow.lastMove=0
                }
                onCanceled: {if(snow.dragging)simulation.release(0,0);snow.dragging=false;snow.lastMove=0}
            }
            Timer { interval: 100; repeat: true; running: true; triggeredOnStart: true; onTriggered: { Hyprland.refreshToplevels(); snow.refreshWindows() } }
            Connections {
                target: root
                function onPointerTimeChanged() {
                    if(snow.fullscreen) return
                    var x=root.pointerX-snow.screen.x, y=root.pointerY-snow.screen.y
                    if(x<0 || y<0 || x>=snow.width || y>=snow.height) {snow.lastMove=0;return}
                    snow.shovel(x,y)
                }
            }
            IpcHandler {
                target: "holidaySnow-" + snow.screen.name
                function stats(): string { return simulation.stats() }
                function masks(): string { return JSON.stringify(simulation.inputRects) }
                function shelves(): string { return JSON.stringify(snow.windowShelves) }
                function tractor(): string {return JSON.stringify(simulation.tractorState)}
                function character(): string {return tractorCharacter.snapshot()}
                function balls(): string { return JSON.stringify(simulation.ballStates) }
                function interaction(): string {return JSON.stringify({dragging:snow.dragging,x:snow.lastX,y:snow.lastY,vx:snow.throwVX,vy:snow.throwVY})}
                function smears(): string { return JSON.stringify(simulation.smearStates) }
                function press(x:real,y:real): bool {return simulation.press(x,y)}
                function drag(x:real,y:real,dt:real): void {simulation.drag(x,y,dt)}
                function release(vx:real,vy:real): void {simulation.release(vx,vy)}
            }
        }
    }
}
