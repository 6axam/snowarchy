// Visible top-edge segments, in logical desktop coordinates. No window contents.
function scene(clients, screen, workspaceId, barFloor) {
    var windows=[], fullscreen=false;
    for(var i=0;i<clients.length;i++) {
        var d=clients[i];
        if(!d || d.hidden || d.minimized || d.mapped===false || !d.at || !d.size) continue;
        var workspace=d.workspace ? d.workspace.id : d.workspaceId;
        if(workspace!==workspaceId && !d.pinned) continue;
        var x=Number(d.at[0])-screen.x,y=Number(d.at[1])-screen.y;
        var w=Number(d.size[0]),h=Number(d.size[1]);
        if(!isFinite(x+y+w+h) || w<12 || h<12 || x>=screen.width || x+w<=0 || y>=screen.height || y+h<=0) continue;
        if(d.fullscreen>=2) {fullscreen=true;continue;}
        windows.push({key:String(d.address||('window-'+i)),x:x,y:y,w:w,h:h,
            rank:d.floating?0:1,focus:d.focusHistoryID>=0?d.focusHistoryID:10000+i});
    }
    windows.sort(function(a,b){return a.rank-b.rank || a.focus-b.focus;});
    var ledges=[];
    for(var index=0;index<windows.length;index++) {
        var win=windows[index];
        // Attached windows share the bar's shelf. A small floating gap is sufficient.
        if(win.y<barFloor+6 || win.y>screen.height-16) continue;
        var segments=[[win.x+5,win.x+win.w-5]];
        for(var above=0;above<index;above++) {
            var front=windows[above];
            if(front.y>win.y+1 || front.y+front.h<=win.y) continue;
            var next=[];
            for(var segment of segments) {
                if(front.x>=segment[1] || front.x+front.w<=segment[0]) {next.push(segment);continue;}
                if(front.x>segment[0]) next.push([segment[0],front.x]);
                if(front.x+front.w<segment[1]) next.push([front.x+front.w,segment[1]]);
            }
            segments=next;
        }
        for(var part=0;part<segments.length;part++) {
            var left=segments[part][0],right=segments[part][1];
            if(right-left<12) continue;
            ledges.push({key:win.key+':edge-'+part,x:left,y:win.y,w:right-left});
            if(ledges.length===8) return {fullscreen:fullscreen,ledges:ledges};
        }
    }
    return {fullscreen:fullscreen,ledges:ledges};
}
