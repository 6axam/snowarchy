import QtQuick

Item {
    id: root
    required property var engine
    ListModel { id: balls }
    ListModel { id: smears }
    function reconcile(model, entries) {
        var ids={}
        for(var v of entries) ids[v.key]=true
        for(var i=model.count-1;i>=0;--i) if(!ids[model.get(i).key]) model.remove(i)
        for(var entry of entries) {
            var found=-1
            for(var j=0;j<model.count;j++) if(model.get(j).key===entry.key) {found=j;break}
            if(found<0) model.append(entry)
            else model.set(found,entry)
        }
    }
    function sync() {
        var values=engine.ballStates, lookup={}, hasChild={}, rows=[]
        for(var b of values) {lookup[b.key]=b;if(b.support!=="0") hasChild[b.support]=true}
        for(var v of values) {
            var depth=0, parent=v
            while(parent && parent.support!=="0" && depth<32) {depth++;parent=lookup[parent.support]}
            rows.push({key:v.key,bx:v.x,by:v.y,br:v.radius,ba:v.angle,bheld:v.held,
                head:depth>=2 && !hasChild[v.key],buttons:!!hasChild[v.key]})
        }
        reconcile(balls,rows)
        var patches=[]
        for(var p of engine.smearStates) patches.push({key:p.key,mx:p.x,my:p.y,rx:p.rx,ry:p.ry})
        reconcile(smears,patches)
    }
    Component.onCompleted: sync()
    Connections { target: root.engine; function onObjectsChanged() {root.sync()} }
    Repeater {
        model: smears
        delegate: Canvas {
            required property string key
            required property real mx
            required property real my
            required property real rx
            required property real ry
            x: mx-rx-4; y:my-ry-4
            width:rx*2+8; height:ry*2+8
            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()
            onPaint: {
                var c=getContext("2d");c.clearRect(0,0,width,height)
                c.fillStyle="#e9f3fb";c.beginPath()
                c.ellipse(4,4,rx*2,ry*2);c.fill()
                var seed=Number(key)||1
                for(var i=0;i<9;i++) {
                    var a=i*2.399+seed, spread=.72+(i%3)*.12
                    var cx=rx+4+Math.cos(a)*rx*spread,cy=ry+4+Math.sin(a)*ry*spread
                    var r=2+(i%4)*1.6
                    c.beginPath();c.arc(cx,cy,r,0,Math.PI*2);c.fill()
                }
            }
        }
    }
    Repeater {
        model: balls
        delegate: Item {
            id: ballVisual
            required property real bx
            required property real by
            required property real br
            required property real ba
            required property bool bheld
            required property bool head
            required property bool buttons
            x:bx-br; y:by-br; width:br*2; height:br*2
            Rectangle {x:2;y:3;width:parent.width;height:parent.height;radius:width/2;color:"#263c4b";opacity:parent.bheld?.2:.12}
            Rectangle {
                anchors.fill:parent;radius:width/2
                gradient: Gradient {GradientStop {position:0;color:"#ffffff"} GradientStop {position:.55;color:"#f0f7fd"} GradientStop {position:1;color:"#bfd6e5"}}
                border.width:1;border.color:"#d2e5ef"
            }
            Item {
                anchors.fill:parent;rotation:parent.ba*180/Math.PI
                Repeater {model:7
                    Rectangle {required property int index;x:parent.width*(.24+.09*(index%5));y:parent.height*(.24+.12*(index%4));width:2;height:2;radius:1;color:"white";opacity:.4}
                }
            }
            Item {
                anchors.fill:parent;visible:parent.head
                Rectangle {x:parent.width*.32;y:parent.height*.36;width:Math.max(2,parent.width*.08);height:width;radius:width/2;color:"#26313c"}
                Rectangle {x:parent.width*.59;y:parent.height*.36;width:Math.max(2,parent.width*.08);height:width;radius:width/2;color:"#26313c"}
                Canvas {
                    x:parent.width*.47;y:parent.height*.46;width:parent.width*.34;height:parent.height*.14
                    onPaint:{var c=getContext("2d");c.fillStyle="#e38a38";c.beginPath();c.moveTo(0,0);c.lineTo(width,height*.4);c.lineTo(0,height);c.closePath();c.fill()}
                }
                Row {x:parent.width*.39;y:parent.height*.68;spacing:parent.width*.035
                    Repeater {model:3;Rectangle {width:2;height:2;radius:1;color:"#34414c"}}
                }
            }
            Column {
                visible:parent.buttons;x:parent.width*.46;y:parent.height*.35;spacing:parent.height*.12
                Repeater {model:2;Rectangle {width:Math.max(3,ballVisual.br*.16);height:width;radius:width/2;color:"#34414c"}}
            }
        }
    }
}
