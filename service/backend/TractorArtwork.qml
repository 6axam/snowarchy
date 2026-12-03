pragma ComponentBehavior: Bound
import QtQuick

Item {
    id: root
    required property var vehicle
    property bool agitated: false
    property real garlandPhase: 0
    // Offline artwork source for the native atlas. Never instantiated live.
    property bool exporting: false
    property string renderPart: "all"
    property string exportLampColor: "#ffcc70"
    Timer {
        interval:200;repeat:true;running:root.visible && !root.exporting
        onTriggered:root.garlandPhase=(root.garlandPhase+.45)%(2*Math.PI)
    }
    visible: !!vehicle && vehicle.enabled === true && vehicle.hidden !== true

    Item {
        id: tractor
        width:104; height:58
        x: Number(root.vehicle.x || 0)-48
        y: Number(root.vehicle.y || 0)-58
        readonly property real lift: Math.max(Number(root.vehicle.lift || 0),root.agitated ? .3+.25*Math.sin(tractor.wheelAngle*6) : 0)
        readonly property real wheelAngle: Number(root.vehicle.wheelAngle || 0)
        transform: Scale { origin.x:48;origin.y:58;xScale:root.vehicle.direction === -1 ? -1 : 1 }

        component Bulb: Item {
            required property string lampColor
            property real phase:0
            readonly property real brightness:.2+.8*(.5+.5*Math.sin(root.garlandPhase+phase))
            width:6;height:6
            Rectangle {anchors.centerIn:parent;width:11;height:11;radius:width/2;color:parent.lampColor;opacity:.38*parent.brightness}
            Rectangle {anchors.centerIn:parent;width:3.8;height:4.2;radius:1.3;color:parent.lampColor;opacity:parent.brightness}
            Rectangle {anchors.centerIn:parent;width:1.5;height:1.8;radius:.5;color:"#fff7da";opacity:.9*parent.brightness}
            Rectangle {x:2.1;y:.2;width:1.8;height:1;color:"#355c45"}
        }
        Rectangle {
            visible:root.renderPart==="all" || root.renderPart==="headlight"
            x:69;y:30;width:4;height:4;radius:1
            color:root.vehicle.headlights===false ? "#55616a" : "#fff2be"
            z:2
        }
        Rectangle {
            visible:root.renderPart==="all" || root.renderPart==="beam"
            x:70;y:26;width:36;height:14;radius:8;color:"#ffe7a0"
            opacity:root.vehicle.headlights===false ? 0 : (root.vehicle.horn===true || root.agitated ? .6 : .13)
        }
        Text {
            x:48;y:-7;textFormat:Text.PlainText;text:"БИП!";color:"#ffcf70"
            font.bold:true;font.pixelSize:12;visible:(root.renderPart==="all" || root.renderPart==="horn") && (root.vehicle.horn===true || root.agitated)
            style:Text.Outline;styleColor:"#172a33"
        }
        // Tractor silhouette is static; moving wheels and bucket use scene-graph transforms.
        Canvas {
            visible:root.renderPart==="all" || root.renderPart==="body"
            anchors.fill:parent
            onPaint: {
                var c=getContext("2d");c.clearRect(0,0,width,height)
                c.lineJoin="round";c.lineCap="round"
                c.fillStyle="rgba(11,24,31,0.16)";c.beginPath();c.ellipse(14,52,60,5);c.fill()
                // Chassis and engine.
                c.fillStyle="#c5871e";c.strokeStyle="#694f2b";c.lineWidth=1
                c.beginPath();c.moveTo(17,38);c.lineTo(66,37);c.lineTo(72,45);c.lineTo(18,47);c.closePath();c.fill();c.stroke()
                c.fillStyle="#f0bb43";c.beginPath();c.moveTo(43,27);c.lineTo(65,27);c.quadraticCurveTo(69,27,70,32);c.lineTo(70,40);c.lineTo(44,40);c.closePath();c.fill();c.stroke()
                c.fillStyle="#5b6160";c.fillRect(65,31,5,9)
                c.strokeStyle="#8d6e30";c.lineWidth=1
                for(var i=0;i<3;i++){c.beginPath();c.moveTo(66+i,32);c.lineTo(66+i,38);c.stroke()}
                c.fillStyle="#fff0bb";c.fillRect(69,30,3,4)
                // Rear fender.
                c.fillStyle="#e7ac30";c.strokeStyle="#806033";c.beginPath();c.moveTo(14,39);c.quadraticCurveTo(28,25,43,37);c.lineTo(44,41);c.lineTo(15,43);c.closePath();c.fill();c.stroke()
                // Cab, glazing, roof and step.
                c.fillStyle="#d5a339";c.beginPath();c.moveTo(23,11);c.lineTo(45,11);c.lineTo(48,37);c.lineTo(22,37);c.closePath();c.fill();c.stroke()
                c.fillStyle="#a9d6de";c.beginPath();c.moveTo(27,14);c.lineTo(42,14);c.lineTo(44,31);c.lineTo(26,31);c.closePath();c.fill()
                c.fillStyle="#d9edf0";c.beginPath();c.moveTo(28,15);c.lineTo(32,15);c.lineTo(40,30);c.lineTo(35,30);c.closePath();c.fill()
                c.strokeStyle="#4a6267";c.lineWidth=2;c.beginPath();c.moveTo(36,14);c.lineTo(37,32);c.stroke()
                c.fillStyle="#55656a";c.fillRect(22,7,25,5);c.fillRect(43,42,8,3)
                c.fillStyle="#ffc95b";c.fillRect(29,4,5,3)
                // Exhaust and rear light.
                c.fillStyle="#4a5558";c.fillRect(55,14,3,14);c.fillRect(54,13,5,3)
                c.fillStyle="#c95d46";c.fillRect(17,35,3,4)
            }
        }
        Canvas {
            visible:root.renderPart==="all" || root.renderPart==="body"
            anchors.fill:parent
            onPaint: {
                var c=getContext("2d");c.strokeStyle="#315845";c.lineWidth=.8;c.lineCap="round"
                c.beginPath();c.moveTo(20,9);c.quadraticCurveTo(34,18,48,10);c.stroke()
                c.beginPath();c.moveTo(23,14);c.quadraticCurveTo(16,24,25,34);c.stroke()
                c.beginPath();c.moveTo(14,37);c.quadraticCurveTo(28,28,43,37);c.stroke()
                c.beginPath();c.moveTo(46,28);c.quadraticCurveTo(58,39,70,31);c.stroke()
            }
        }
        Repeater {
            model:(root.renderPart==="all" || root.renderPart==="body") ? [
                {x:21,y:10,c:"#ffcf70"},{x:27,y:13,c:"#ff7478"},{x:34,y:14,c:"#8ddae8"},{x:41,y:13,c:"#a9ed9d"},{x:47,y:10,c:"#ffcf70"},
                {x:20,y:20,c:"#a9ed9d"},{x:21,y:28,c:"#ffcf70"},{x:25,y:33,c:"#ff7478"},
                {x:15,y:36,c:"#8ddae8"},{x:22,y:33,c:"#ffcf70"},{x:30,y:33,c:"#ff7478"},{x:38,y:35,c:"#a9ed9d"},
                {x:47,y:29,c:"#ffcf70"},{x:53,y:32,c:"#a9ed9d"},{x:60,y:34,c:"#ff7478"},{x:67,y:32,c:"#8ddae8"}
            ] : []
            Bulb {
                required property var modelData
                required property int index
                x:modelData.x-3;y:modelData.y-3;lampColor:modelData.c;phase:index*.73
            }
        }
        // A small living fir is secured on the cab roof, with its own garland.
        Item {
            id: fir
            visible:root.renderPart==="all" || root.renderPart==="body"
            x:22;y:-25;width:30;height:33
            Canvas {
                anchors.fill:parent
                onPaint: {
                    var c=getContext("2d");c.lineJoin="round"
                    c.fillStyle="#78543a";c.fillRect(13,26,4,6)
                    c.fillStyle="#375949";c.fillRect(8,31,14,2)
                    c.strokeStyle="#174e3b";c.lineWidth=.7
                    c.fillStyle="#245e46";c.beginPath();c.moveTo(15,8);c.lineTo(2,27);c.quadraticCurveTo(15,30,28,27);c.closePath();c.fill();c.stroke()
                    c.fillStyle="#2b7852";c.beginPath();c.moveTo(15,7);c.lineTo(5,21);c.quadraticCurveTo(16,24,25,21);c.closePath();c.fill()
                    c.fillStyle="#36915f";c.beginPath();c.moveTo(15,6);c.lineTo(9,14);c.quadraticCurveTo(15,16,21,14);c.closePath();c.fill()
                    c.strokeStyle="#d6ebe0";c.lineWidth=1;c.lineCap="round"
                    c.beginPath();c.moveTo(10,14);c.quadraticCurveTo(15,16,20,14);c.moveTo(6,21);c.quadraticCurveTo(10,23,15,23);c.moveTo(3,27);c.quadraticCurveTo(8,29,13,28);c.stroke()
                    c.strokeStyle="#c4aa66";c.lineWidth=.7
                    c.beginPath();c.moveTo(12,8);c.bezierCurveTo(22,10,20,13,9,14);c.bezierCurveTo(4,17,20,19,23,21);c.bezierCurveTo(27,24,8,24,6,26);c.stroke()
                    c.fillStyle="#ffdf82";c.beginPath()
                    for(var i=0;i<10;i++) {
                        var a=-Math.PI/2+i*Math.PI/5,r=i%2?1.5:3.5
                        var x=15+Math.cos(a)*r,y=3.5+Math.sin(a)*r
                        if(i===0)c.moveTo(x,y);else c.lineTo(x,y)
                    }
                    c.closePath();c.fill()
                }
            }
            Repeater {
                model:[{x:13,y:9,c:"#ffcb64"},{x:19,y:11,c:"#ff737c"},{x:11,y:14,c:"#8edee9"},
                    {x:9,y:17,c:"#ff747d"},{x:17,y:19,c:"#ffcf70"},{x:22,y:21,c:"#97e6ed"},
                    {x:18,y:24,c:"#ff757c"},{x:8,y:26,c:"#ffdb86"}]
                Bulb {
                    required property var modelData
                    required property int index
                    x:modelData.x-3;y:modelData.y-3;lampColor:modelData.c;phase:index*.9+1
                }
            }
        }
        Canvas {
            id: arms
            visible:root.renderPart==="all" || root.renderPart==="arms"
            anchors.fill:parent
            property real elevation:tractor.lift
            onElevationChanged: requestPaint()
            onPaint: {
                var c=getContext("2d");c.clearRect(0,0,width,height)
                c.lineCap="round";c.lineJoin="round"
                var tip=44-tractor.lift*15
                c.strokeStyle="#7c633b";c.lineWidth=7
                c.beginPath();c.moveTo(49,34);c.lineTo(64,37);c.lineTo(70,tip);c.stroke()
                c.strokeStyle="#edb443";c.lineWidth=4.5
                c.beginPath();c.moveTo(49,34);c.lineTo(64,37);c.lineTo(70,tip);c.stroke()
                c.strokeStyle="#d8e0de";c.lineWidth=2
                c.beginPath();c.moveTo(51,39);c.lineTo(64,42);c.lineTo(68,tip+5);c.stroke()
                c.fillStyle="#6c6e61";c.beginPath();c.arc(50,34,2,0,Math.PI*2);c.fill()
            }
        }
        Bulb {visible:root.renderPart==="all";x:48;y:31;lampColor:"#ffcc6a";phase:1}
        Bulb {visible:root.renderPart==="all";x:57;y:34;lampColor:"#ff797c";phase:2}
        Bulb {visible:root.renderPart==="all";x:65;y:41-tractor.lift*15;lampColor:"#98e2ec";phase:3}
        component Tire: Item {
            required property real size
            width:size;height:size
            rotation:tractor.wheelAngle*180/Math.PI*(root.vehicle.direction || 1)*23/size
            Rectangle {anchors.fill:parent;radius:width/2;color:"#26323a";border.width:1;border.color:"#16262d"}
            Repeater {
                model:12
                Rectangle {
                    required property int index
                    x:parent.width/2+Math.cos(index*Math.PI/6)*parent.width*.43-width/2
                    y:parent.height/2+Math.sin(index*Math.PI/6)*parent.height*.43-height/2
                    width:Math.max(2,parent.width*.15);height:Math.max(1,parent.height*.07)
                    rotation:index*30;color:"#4b5559";radius:.7
                }
            }
            Rectangle {anchors.centerIn:parent;width:parent.width*.49;height:width;radius:width/2;color:"#b5bfc1";border.width:1;border.color:"#6c7b80"}
            Rectangle {anchors.centerIn:parent;width:parent.width*.25;height:width;radius:width/2;color:"#d8a139"}
            Rectangle {x:parent.width*.56;y:parent.height*.43;width:2;height:2;radius:1;color:"#67767b"}
        }
        Tire {visible:root.renderPart==="all" || root.renderPart==="rear";x:17;y:35;size:23}
        Tire {visible:root.renderPart==="all" || root.renderPart==="front";x:53;y:42;size:16}
        Item {
            id: bucket
            visible:root.renderPart==="all" || root.renderPart==="bucket"
            x:65;y:36-tractor.lift*15;width:26;height:22
            transformOrigin:Item.BottomLeft
            rotation:tractor.lift*38
            Canvas {
                anchors.fill:parent
                onPaint: {
                    var c=getContext("2d");c.lineJoin="round";c.lineWidth=1
                    c.fillStyle="#d9a135";c.strokeStyle="#80613d"
                    c.beginPath();c.moveTo(1,3);c.lineTo(5,15);c.lineTo(24,16);c.lineTo(25,20);c.lineTo(3,20);c.lineTo(0,7);c.closePath();c.fill();c.stroke()
                    c.fillStyle="#f5bf4b";c.beginPath();c.moveTo(2,6);c.lineTo(7,16);c.lineTo(23,17);c.lineTo(23,18);c.lineTo(4,18);c.closePath();c.fill()
                    c.fillStyle="#7c7463";c.fillRect(10,19,4,3);c.fillRect(18,19,4,3)
                }
            }
            Bulb {visible:root.renderPart==="all";x:3;y:13;lampColor:"#ffcc70";phase:2}
            Bulb {visible:root.renderPart==="all";x:11;y:15;lampColor:"#ff777e";phase:4}
            Bulb {visible:root.renderPart==="all";x:19;y:14;lampColor:"#a5eca2";phase:6}
        }
        Bulb {visible:root.renderPart==="lamp";x:4;y:-20;lampColor:root.exportLampColor;phase:0}
    }
}
