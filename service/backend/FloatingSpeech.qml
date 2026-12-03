pragma ComponentBehavior: Bound
import QtQuick

Item {
    id: root
    property string message: ""
    property real originX: 0
    property real originY: 0
    property real driftX: 0
    property real driftY: -100
    property real tilt: 0
    property real progress: 1
    property int duration: 4500
    property string textColor: "#f5f7fa"
    FontLoader { id: minecraft; source: "Monocraft.ttf" }

    function showMessage(value, cx, cy) {
        message=String(value || "")
        // Pick a fresh trajectory and text rotation for every line, for either tractor.
        var angle=(25+Math.random()*130)*Math.PI/180
        var distance=100+Math.random()*90
        driftX=Math.cos(angle)*distance
        driftY=-Math.sin(angle)*distance
        tilt=-14+Math.random()*28
        originX=Math.max(words.width/2+12,Math.min(width-words.width/2-12,cx))
        originY=Math.max(100,Math.min(height-100,cy))
        motion.restart()
    }
    Item {
        id: words
        visible:root.message.length>0 && root.progress<1
        x:Math.round(root.originX-width/2+root.driftX*root.progress)
        y:Math.round(root.originY+root.driftY*root.progress)
        width:Math.min(Math.max(80,root.width-24),360,foreground.implicitWidth)
        height:foreground.implicitHeight
        rotation:root.tilt
        opacity:Math.min(1,(1-root.progress)*2.8)
        Text {
            x:2;y:2;width:parent.width
            text:root.message;textFormat:Text.PlainText
            font.family:minecraft.name;font.pixelSize:16
            color:"#202020";wrapMode:Text.WordWrap;horizontalAlignment:Text.AlignHCenter
            antialiasing:false;renderType:Text.NativeRendering
        }
        Text {
            id:foreground
            width:parent.width
            text:root.message;textFormat:Text.PlainText
            font.family:minecraft.name;font.pixelSize:16
            color:root.textColor;wrapMode:Text.WordWrap;horizontalAlignment:Text.AlignHCenter
            antialiasing:false;renderType:Text.NativeRendering
        }
    }
    NumberAnimation {
        id:motion;target:root;property:"progress";from:0;to:1
        duration:root.duration;easing.type:Easing.OutCubic
    }
}
