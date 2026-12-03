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
    property bool weekend: false
    onWeekendChanged: syncWeekend(true)
    property var config: null
    property var saved: null
    property bool memoryLoaded: false
    property var mind: null
    property int revision: 0
    property int stage: { var r=revision; return mind ? mind.stage : 1 }
    property string action: { var r=revision; return mind ? mind.action : "work" }
    property double reactionUntil: 0
    property double lastHorn: 0
    property bool wasNear: false
    property bool dirty: false
    property string lastSaved: ""
    property double lastTick: 0
    property string memoryPath: Quickshell.env("HOME")+"/.local/state/holiday-snow/tractor-"+screenName.replace(/[^A-Za-z0-9_-]/g,"_")+".json"
    readonly property var vehicle: engine.tractorState
    readonly property bool shown: vehicle.enabled === true && vehicle.hidden !== true
    readonly property bool reacting: pulse.running && lastTick < reactionUntil
    // The visual character never adds input regions: all clicks still pass to apps.
    function initialize() {
        if(mind || !config || !memoryLoaded) return
        mind=Mind.create(config,saved)
        // A weekend may have been switched off while the backend was stopped.
        if(saved && saved.weekend === true && !weekend) {
            mind.action="work"
            mind.actionRemaining=0
            mind.reconciledAt=Date.now()/1000
            mind.lastActionAt=mind.reconciledAt
            dirty=true
        }
        revision++
        engine.setTractorAction(weekend ? "home" : mind.action)
        lastTick=Date.now()
    }
    function syncWeekend(announce) {
        if(!mind) return
        reactionUntil=0
        wasNear=false
        if(weekend) {
            // This is an external indefinite break, not a timed punishment.
            // Native "home" drives both vehicles away without gathering new snow.
            engine.setTractorAction("home")
            dirty=true
            saveMemory()
            if(announce) say("Всё, я на выходные. Снег не трогать!")
        } else {
            // Return to actual work, retaining memories and promised obligations.
            mind.action="work"
            mind.actionRemaining=0
            mind.reconciledAt=Date.now()/1000
            mind.lastActionAt=mind.reconciledAt
            engine.setTractorAction("work")
            if(announce) say("Выходные закончились. Ну шо, работаем?")
            revision++
            dirty=true
            saveMemory()
        }
        lastTick=Date.now()
    }
    function snapshot() {
        if(!mind) return "{}"
        var state=Mind.snapshot(mind)
        state.weekend=weekend
        return JSON.stringify({version:1, character:state})
    }
    function saveMemory() {
        if(!mind || !memoryLoaded || !dirty) return
        var value=snapshot()
        if(value!==lastSaved) {memory.setText(value+"\n");lastSaved=value}
        dirty=false
    }
    function say(text) {
        if(!text || !shown) return
        mainWords.showMessage(text,Number(vehicle.x),Number(vehicle.y)-110)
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
            var previousAction=engine.tractorState.action
            engine.setTractorAction(event.action)
            if(event.action==="reinforcement") {
                var replies=config.actions.reinforcement.helper || ["Братан, я за тебя."]
                helperWords.showMessage(replies[Math.floor(Math.random()*replies.length)],Number(engine.helperTractorState.x),Number(engine.helperTractorState.y)-110)
            } else if(event.action==="work" && previousAction==="reinforcement") {
                var farewells=config.actions.reinforcement.return || ["Всё, братан, дальше сам."]
                helperWords.showMessage(farewells[Math.floor(Math.random()*farewells.length)],Number(engine.helperTractorState.x),Number(engine.helperTractorState.y)-110)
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
            if(!root.mind || root.weekend) return
            root.apply(Mind.steal(root.mind,Date.now()/1000))
            root.saveMemory()
        }
    }
    Timer {
        id:pulse
        interval:100;repeat:true;running:root.active && !root.weekend && root.vehicle.enabled === true && root.mind !== null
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
    Loader {
        anchors.fill:parent
        active:root.engine.helperTractorState.enabled === true
        sourceComponent: Component {
            SnowTractor {vehicle:root.engine.helperTractorState}
        }
    }
    Rectangle {
        visible:root.shown && !root.weekend && ["strike","lunch","complaint","sick","engineOff"].indexOf(root.action)>=0
        x:Math.max(5,Math.min(root.width-width-5,Number(root.vehicle.x)-width/2))
        y:Math.max(15,Number(root.vehicle.y)-139)
        width:sign.implicitWidth+18;height:25;radius:4
        color:root.action==="strike" ? "#f4cf74" : "#e5edf0";border.color:"#4b5d68"
        Text {id:sign;anchors.centerIn:parent;textFormat:Text.PlainText;text:root.action==="lunch" ? "☕ ОБЕД" : root.action==="complaint" ? "▤ ЖАЛОБА" : root.action==="sick" ? "+ БОЛЬНИЧНЫЙ" : root.action==="engineOff" ? "МОТОР ВЫКЛ." : "ЗАБАСТОВКА";color:"#293642";font.pixelSize:11;font.bold:true}
    }
    // A bounded puff effect: six reusable particles, no unbounded emitter.
    Repeater {
        model:root.shown && !root.weekend && root.action==="breakdown" ? 6 : 0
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
    FloatingSpeech {
        id:mainWords
        anchors.fill:parent
        duration:root.config && root.config.speechDuration ? root.config.speechDuration*1000 : 4500
    }
    FloatingSpeech {id:helperWords;anchors.fill:parent}
}
