import QtQuick
import Quickshell

Region {
    id: mask
    required property var rects
    property var emptyRect: Qt.rect(0,0,0,0)
    Region {
        property var r: mask.rects.length > 0 ? mask.rects[0] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 1 ? mask.rects[1] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 2 ? mask.rects[2] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 3 ? mask.rects[3] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 4 ? mask.rects[4] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 5 ? mask.rects[5] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 6 ? mask.rects[6] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 7 ? mask.rects[7] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 8 ? mask.rects[8] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 9 ? mask.rects[9] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 10 ? mask.rects[10] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 11 ? mask.rects[11] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 12 ? mask.rects[12] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 13 ? mask.rects[13] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 14 ? mask.rects[14] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 15 ? mask.rects[15] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 16 ? mask.rects[16] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 17 ? mask.rects[17] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 18 ? mask.rects[18] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 19 ? mask.rects[19] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 20 ? mask.rects[20] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 21 ? mask.rects[21] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 22 ? mask.rects[22] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 23 ? mask.rects[23] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 24 ? mask.rects[24] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 25 ? mask.rects[25] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 26 ? mask.rects[26] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 27 ? mask.rects[27] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 28 ? mask.rects[28] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 29 ? mask.rects[29] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 30 ? mask.rects[30] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 31 ? mask.rects[31] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 32 ? mask.rects[32] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 33 ? mask.rects[33] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 34 ? mask.rects[34] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 35 ? mask.rects[35] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 36 ? mask.rects[36] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 37 ? mask.rects[37] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 38 ? mask.rects[38] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 39 ? mask.rects[39] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 40 ? mask.rects[40] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 41 ? mask.rects[41] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 42 ? mask.rects[42] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 43 ? mask.rects[43] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 44 ? mask.rects[44] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 45 ? mask.rects[45] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 46 ? mask.rects[46] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 47 ? mask.rects[47] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 48 ? mask.rects[48] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 49 ? mask.rects[49] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 50 ? mask.rects[50] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 51 ? mask.rects[51] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 52 ? mask.rects[52] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 53 ? mask.rects[53] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 54 ? mask.rects[54] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 55 ? mask.rects[55] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 56 ? mask.rects[56] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 57 ? mask.rects[57] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 58 ? mask.rects[58] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 59 ? mask.rects[59] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 60 ? mask.rects[60] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 61 ? mask.rects[61] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 62 ? mask.rects[62] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 63 ? mask.rects[63] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 64 ? mask.rects[64] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 65 ? mask.rects[65] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 66 ? mask.rects[66] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 67 ? mask.rects[67] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 68 ? mask.rects[68] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 69 ? mask.rects[69] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 70 ? mask.rects[70] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 71 ? mask.rects[71] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 72 ? mask.rects[72] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 73 ? mask.rects[73] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 74 ? mask.rects[74] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 75 ? mask.rects[75] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 76 ? mask.rects[76] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 77 ? mask.rects[77] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 78 ? mask.rects[78] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 79 ? mask.rects[79] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 80 ? mask.rects[80] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 81 ? mask.rects[81] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 82 ? mask.rects[82] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 83 ? mask.rects[83] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 84 ? mask.rects[84] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 85 ? mask.rects[85] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 86 ? mask.rects[86] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 87 ? mask.rects[87] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 88 ? mask.rects[88] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 89 ? mask.rects[89] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 90 ? mask.rects[90] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 91 ? mask.rects[91] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 92 ? mask.rects[92] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 93 ? mask.rects[93] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 94 ? mask.rects[94] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 95 ? mask.rects[95] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 96 ? mask.rects[96] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 97 ? mask.rects[97] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 98 ? mask.rects[98] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 99 ? mask.rects[99] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 100 ? mask.rects[100] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 101 ? mask.rects[101] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 102 ? mask.rects[102] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 103 ? mask.rects[103] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 104 ? mask.rects[104] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 105 ? mask.rects[105] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 106 ? mask.rects[106] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 107 ? mask.rects[107] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 108 ? mask.rects[108] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 109 ? mask.rects[109] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 110 ? mask.rects[110] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 111 ? mask.rects[111] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 112 ? mask.rects[112] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 113 ? mask.rects[113] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 114 ? mask.rects[114] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 115 ? mask.rects[115] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 116 ? mask.rects[116] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 117 ? mask.rects[117] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 118 ? mask.rects[118] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 119 ? mask.rects[119] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 120 ? mask.rects[120] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 121 ? mask.rects[121] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 122 ? mask.rects[122] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 123 ? mask.rects[123] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 124 ? mask.rects[124] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 125 ? mask.rects[125] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 126 ? mask.rects[126] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 127 ? mask.rects[127] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 128 ? mask.rects[128] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 129 ? mask.rects[129] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 130 ? mask.rects[130] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 131 ? mask.rects[131] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 132 ? mask.rects[132] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 133 ? mask.rects[133] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 134 ? mask.rects[134] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 135 ? mask.rects[135] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 136 ? mask.rects[136] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 137 ? mask.rects[137] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 138 ? mask.rects[138] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 139 ? mask.rects[139] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 140 ? mask.rects[140] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 141 ? mask.rects[141] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 142 ? mask.rects[142] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 143 ? mask.rects[143] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 144 ? mask.rects[144] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 145 ? mask.rects[145] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 146 ? mask.rects[146] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 147 ? mask.rects[147] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 148 ? mask.rects[148] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 149 ? mask.rects[149] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 150 ? mask.rects[150] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 151 ? mask.rects[151] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 152 ? mask.rects[152] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 153 ? mask.rects[153] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 154 ? mask.rects[154] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 155 ? mask.rects[155] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 156 ? mask.rects[156] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 157 ? mask.rects[157] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 158 ? mask.rects[158] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 159 ? mask.rects[159] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 160 ? mask.rects[160] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 161 ? mask.rects[161] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 162 ? mask.rects[162] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 163 ? mask.rects[163] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 164 ? mask.rects[164] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 165 ? mask.rects[165] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 166 ? mask.rects[166] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 167 ? mask.rects[167] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 168 ? mask.rects[168] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 169 ? mask.rects[169] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 170 ? mask.rects[170] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 171 ? mask.rects[171] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 172 ? mask.rects[172] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 173 ? mask.rects[173] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 174 ? mask.rects[174] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 175 ? mask.rects[175] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 176 ? mask.rects[176] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 177 ? mask.rects[177] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 178 ? mask.rects[178] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 179 ? mask.rects[179] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 180 ? mask.rects[180] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 181 ? mask.rects[181] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 182 ? mask.rects[182] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 183 ? mask.rects[183] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 184 ? mask.rects[184] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 185 ? mask.rects[185] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 186 ? mask.rects[186] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 187 ? mask.rects[187] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 188 ? mask.rects[188] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 189 ? mask.rects[189] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 190 ? mask.rects[190] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 191 ? mask.rects[191] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 192 ? mask.rects[192] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 193 ? mask.rects[193] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 194 ? mask.rects[194] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 195 ? mask.rects[195] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 196 ? mask.rects[196] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 197 ? mask.rects[197] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 198 ? mask.rects[198] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 199 ? mask.rects[199] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 200 ? mask.rects[200] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 201 ? mask.rects[201] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 202 ? mask.rects[202] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 203 ? mask.rects[203] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 204 ? mask.rects[204] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 205 ? mask.rects[205] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 206 ? mask.rects[206] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 207 ? mask.rects[207] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 208 ? mask.rects[208] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 209 ? mask.rects[209] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 210 ? mask.rects[210] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 211 ? mask.rects[211] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 212 ? mask.rects[212] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 213 ? mask.rects[213] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 214 ? mask.rects[214] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 215 ? mask.rects[215] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 216 ? mask.rects[216] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 217 ? mask.rects[217] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 218 ? mask.rects[218] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 219 ? mask.rects[219] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 220 ? mask.rects[220] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 221 ? mask.rects[221] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 222 ? mask.rects[222] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 223 ? mask.rects[223] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 224 ? mask.rects[224] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 225 ? mask.rects[225] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 226 ? mask.rects[226] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 227 ? mask.rects[227] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 228 ? mask.rects[228] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 229 ? mask.rects[229] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 230 ? mask.rects[230] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 231 ? mask.rects[231] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 232 ? mask.rects[232] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 233 ? mask.rects[233] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 234 ? mask.rects[234] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 235 ? mask.rects[235] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 236 ? mask.rects[236] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 237 ? mask.rects[237] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 238 ? mask.rects[238] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 239 ? mask.rects[239] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 240 ? mask.rects[240] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 241 ? mask.rects[241] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 242 ? mask.rects[242] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 243 ? mask.rects[243] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 244 ? mask.rects[244] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 245 ? mask.rects[245] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 246 ? mask.rects[246] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 247 ? mask.rects[247] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 248 ? mask.rects[248] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 249 ? mask.rects[249] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 250 ? mask.rects[250] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 251 ? mask.rects[251] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 252 ? mask.rects[252] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 253 ? mask.rects[253] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 254 ? mask.rects[254] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
    Region {
        property var r: mask.rects.length > 255 ? mask.rects[255] : mask.emptyRect
        x: Math.floor(r.x); y: Math.floor(r.y)
        width: Math.ceil(r.width); height: Math.ceil(r.height); radius: Math.min(width,height)/2
    }
}
