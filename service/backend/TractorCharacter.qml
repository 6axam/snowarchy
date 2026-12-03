pragma ComponentBehavior: Bound
import QtQuick
import Quickshell
import Quickshell.Io
import "TractorMind.js" as Mind

Item {
    id: root
    required property var engine
    required property string screenName
    property real pointerX: -9999
    property real pointerY: -9999
    property bool active: true
    property var config: null
    property var saved: null
    property bool memoryLoaded: false
    property var mind: null
    property int revision: 0
    property real irritation: { var r=revision; return mind ? mind.irritation : 0 }
    property int stage: { var r=revision; return mind ? mind.stage : 1 }
    property string action: { var r=revision; return mind ? mind.action : "work" }
    property double reactionUntil: 0
    property double lastHorn: 0
    property bool wasNear: false
    property bool dirty: false
    property string lastSaved: ""
    property string speech: ""
    property real speechX: 0
    property real speechY: 0
    property real speechProgress: 1
    property double lastTick: 0
    property string memoryPath: Quickshell.env("HOME")+"/.local/state/holiday-snow/tractor-"+screenName.replace(/[^A-Za-z0-9_-]/g,"_")+".json"
    property string helperSpeech: ""
    property double helperSpeechUntil: 0
    readonly property var vehicle: engine.tractorState
    readonly property bool shown: vehicle.enabled === true && vehicle.hidden !== true
    readonly property bool reacting: pulse.running && lastTick < reactionUntil
    // The visual character never adds input regions: all clicks still pass to apps.
    function initialize() {
        if(mind || !config || !memoryLoaded) return
        mind=Mind.create(config,saved)
        revision++
        engine.setTractorAction(mind.action)
        lastTick=Date.now()
    }
    function snapshot() {
        return mind ? JSON.stringify({version:1, character:Mind.snapshot(mind)}) : "{}"
    }
    function saveMemory() {
        if(!mind || !memoryLoaded || !dirty) return
        var value=snapshot()
        if(value!==lastSaved) {memory.setText(value+"\n");lastSaved=value}
        dirty=false
    }
    function say(text) {
        if(!text || !shown) return
        speech=String(text)
        speechX=Math.max(130,Math.min(width-130,Number(vehicle.x)))
        speechY=Math.max(100,Math.min(height-105,Number(vehicle.y)-155))
        speechMotion.restart()
    }
    function honk() {
        var now=Date.now()
        if(config && config.sound === false) return
        if(now-lastHorn<1600 || horn.running) return
        lastHorn=now
        horn.running=true
    }
    function apply(event) {
        revision++
        dirty=true
        if(!event) return
        if(event.action) {
            engine.setTractorAction(event.action)
            if(event.action==="reinforcement") {
                var replies=config.actions.reinforcement.helper || ["Братан, я за тебя."]
                helperSpeech=replies[Math.floor(Math.random()*replies.length)]
                helperSpeechUntil=Date.now()+5000
            } else if(event.action==="work" && helperSpeechUntil>0) {
                var farewells=config.actions.reinforcement.return || ["Всё, братан, дальше сам."]
                helperSpeech=farewells[Math.floor(Math.random()*farewells.length)]
                helperSpeechUntil=Date.now()+5000
            }
        }
        if(event.speech) say(event.speech)
        if(event.threat || event.action) saveMemory()
        if(stage>=3 && event.speech) {reactionUntil=Date.now()+1800;honk()}
    }
    FileView {
        id: personality
        path: decodeURIComponent(Qt.resolvedUrl("tractor-personality.json").toString().replace(/^file:\/\//,""))
        watchChanges:true
        onFileChanged: reload()
        onLoaded: {
            try {
                var value=JSON.parse(text())
                if(root.mind) {root.saved=Mind.snapshot(root.mind);root.mind=null}
                root.config=value
                root.initialize()
            } catch(e) {console.warn("Snowarchy personality: "+e)}
        }
    }
    FileView {
        id: memory
        path: root.memoryPath
        atomicWrites:true
        printErrors:false
        onLoaded: {
            if(root.memoryLoaded) return
            try {var value=JSON.parse(text());root.saved=value.character || value} catch(_) {}
            root.memoryLoaded=true;root.initialize()
        }
        onLoadFailed: {root.memoryLoaded=true;root.initialize()}
    }
    Process {
        id: horn
        command:["pw-play",decodeURIComponent(Qt.resolvedUrl("horn.wav").toString().replace(/^file:\/\//,""))]
    }
    Connections {
        target:root.engine
        function onTractorSnowStolen() {
            if(!root.mind) return
            root.apply(Mind.steal(root.mind,Date.now()/1000))
            root.saveMemory()
        }
    }
    Timer {
        id:pulse
        interval:100;repeat:true;running:root.active && root.vehicle.enabled === true && root.mind !== null
        onRunningChanged: root.lastTick=Date.now()
        onTriggered: {
            var now=Date.now(),dt=Math.max(0,Math.min(.5,(now-root.lastTick)/1000))
            root.lastTick=now
            root.engine.setTractorPointer(root.pointerX,root.pointerY)
            root.apply(Mind.tick(root.mind,dt,now/1000))
            var near=Math.hypot(root.pointerX-Number(root.vehicle.x),root.pointerY-Number(root.vehicle.y)+25)<115
            if(near && !root.wasNear) root.apply(Mind.approached(root.mind,now/1000))
            root.wasNear=near
            if(root.vehicle.horn === true) root.honk()
        }
    }
    Timer {interval:5000;repeat:true;running:root.mind !== null;onTriggered:root.saveMemory()}
    Component.onDestruction: saveMemory()

    SnowTractor {
        anchors.fill:parent
        vehicle:root.vehicle
        agitated:root.stage>=3 && root.reacting
    }
    SnowTractor { anchors.fill:parent;vehicle:root.engine.helperTractorState }
    // State labels and irritation stay legible regardless of tractor facing.
    Item {
        x:Math.max(12,Math.min(root.width-92,Number(root.vehicle.x)-40))
        y:Math.max(10,Number(root.vehicle.y)-96)
        visible:root.shown
        width:80;height:8
        Rectangle {anchors.fill:parent;radius:3;color:"#cc15232e";border.color:"#66788793";border.width:1}
        Rectangle {x:2;y:2;width:76*root.irritation/100;height:4;radius:2;color:root.stage<=2 ? "#b8dc9d" : root.stage===3 ? "#f2c467" : "#f07d72"}
        Text {
            y:-17;anchors.horizontalCenter:parent.horizontalCenter
            textFormat:Text.PlainText
            font.pixelSize:10;color:"#ecf1f4";style:Text.Outline;styleColor:"#182730"
            text:Math.round(root.irritation)+"%"+(root.action!=="work" ? " · "+root.label(root.action) : "")
        }
    }
    function label(mode) {
        var names={engineOff:"мотор выключен",home:"домой",strike:"ЗАБАСТОВКА",chase:"стой!",dump:"возвращаю снег",pile:"сугроб",lunch:"обед",reinforcement:"подкрепление",slow:"не спешу",avoid:"обиделся",breakdown:"ремонт",patrol:"разъезжаю",horn:"БИП-БИП!",complaint:"жалоба",sick:"больничный"}
        return names[mode] || mode
    }
    Rectangle {
        visible:root.shown && ["strike","lunch","complaint","sick","engineOff"].indexOf(root.action)>=0
        x:Math.max(5,Math.min(root.width-width-5,Number(root.vehicle.x)-width/2))
        y:Math.max(15,Number(root.vehicle.y)-139)
        width:sign.implicitWidth+18;height:25;radius:4
        color:root.action==="strike" ? "#f4cf74" : "#e5edf0";border.color:"#4b5d68"
        Text {id:sign;anchors.centerIn:parent;textFormat:Text.PlainText;text:root.action==="lunch" ? "☕ ОБЕД" : root.action==="complaint" ? "▤ ЖАЛОБА" : root.action==="sick" ? "+ БОЛЬНИЧНЫЙ" : root.action==="engineOff" ? "МОТОР ВЫКЛ." : "ЗАБАСТОВКА";color:"#293642";font.pixelSize:11;font.bold:true}
    }
    // A bounded puff effect: six reusable particles, no unbounded emitter.
    Repeater {
        model:root.shown && root.action==="breakdown" ? 6 : 0
        Rectangle {
            required property int index
            property real progress
            x:Number(root.vehicle.x)+7+Math.sin(index*2.1+progress*4)*12
            y:Number(root.vehicle.y)-57-progress*54
            width:8+progress*18;height:width;radius:width/2
            color:"#8a969c";opacity:.5*(1-progress)
            SequentialAnimation on progress {
                loops:Animation.Infinite
                PauseAnimation {duration:index*160}
                NumberAnimation {from:0;to:1;duration:1300}
            }
        }
    }
    Rectangle {
        visible:root.speech.length>0 && root.speechProgress<1
        x:Math.max(6,Math.min(root.width-width-6,root.speechX-width/2))
        y:root.speechY-root.speechProgress*45
        width:Math.min(330,speechText.implicitWidth+24)
        height:speechText.implicitHeight+18
        radius:8;color:"#ed182731";border.color:root.stage>=4 ? "#e9a275" : "#93adba"
        opacity:Math.min(1,(1-root.speechProgress)*2.6)
        Text {
            id:speechText
            anchors.centerIn:parent;width:Math.min(306,implicitWidth)
            textFormat:Text.PlainText
            text:root.speech;color:"#f2f5f7";font.pixelSize:13;wrapMode:Text.WordWrap
        }
    }
    NumberAnimation {id:speechMotion;target:root;property:"speechProgress";from:0;to:1;duration:root.config && root.config.speechDuration ? root.config.speechDuration*1000 : 4500;easing.type:Easing.OutCubic}
    Rectangle {
        visible:root.engine.helperTractorState.enabled===true && root.lastTick<root.helperSpeechUntil
        x:Math.max(5,Math.min(root.width-width-5,Number(root.engine.helperTractorState.x)-width/2))
        y:Math.max(12,Number(root.engine.helperTractorState.y)-115)
        width:helperText.implicitWidth+18;height:28;radius:6;color:"#e51c3341";border.color:"#82b4c2"
        Text {id:helperText;anchors.centerIn:parent;textFormat:Text.PlainText;text:root.helperSpeech;color:"#edf5f8";font.pixelSize:12}
    }
}
