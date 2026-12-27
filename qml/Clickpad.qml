import QtQuick 2.3
import Firebird.Emu 1.0

// TI-Nspire Clickpad. Positions are x/y in a 265x370 area,
// pos is the key's place in the Clickpad matrix (row * 11 + column).
Rectangle {
    width: 265
    height: 350
    color: "#444"

    // Second functions (with ctrl), printed above the keys
    property var labels: ({64: "CAPS", 62: "sto→", 60: "[ ]", 58: "{ }", 56: "∞β°", 85: "clear", 53: "ⁿ√x", 51: "sin⁻¹", 49: "cos⁻¹", 47: "tan⁻¹", 42: "√", 31: "log", 20: "ln", 9: "off", 3: "ans", 1: "≈"})
    property var icons: ({73: "cp_undo", 75: "cp_switch", 69: "cp_wrench", 71: "context_menu", 45: "cp_frac", 34: "cp_tmpl", 23: "contrast_minus", 12: "contrast_plus"})

    // Navigation ring
    Rectangle { x: 85; y: 13; width: 96; height: 96; radius: 48; color: "#ddd" }
    Repeater {
        model: [["▲",77,119,15], ["▼",81,119,89], ["",83,82,52], ["",79,156,52], ["click",67,119,52]]
        NButton {
            x: modelData[2]; y: modelData[3]; width: 28; height: 18
            text: modelData[0]; keymap_id: 100 + modelData[1]
            Text {
                anchors.centerIn: parent
                visible: modelData[0] === ""
                text: "▲"
                rotation: modelData[1] === 79 ? 90 : -90
                color: "white"
                font.pixelSize: 11
            }
        }
    }

    // Page icons around the ring, grab above click
    Repeater {
        model: [["up",126,1], ["down",126,110], ["left",68,56], ["right",185,56], ["grab",126,39]]
        Image {
            x: modelData[1]; y: modelData[2]; width: 14; height: 11
            source: "qrc:/keyimages/resources/keyimages/cp_" + modelData[0] + ".png"
            fillMode: Image.PreserveAspectFit
            mipmap: true
        }
    }

    // Large keys: label, pos, x, y
    Repeater {
        model: [["esc",73,14,14], ["tab",75,14,48], ["⌂",69,218,14], ["menu",71,218,48],
                ["ctrl",86,14,122], ["del",85,218,122],
                ["shift",64,14,154], ["var",62,62,154], ["(",60,108,154], [")",58,155,154], ["cat",56,218,154],
                ["^",53,14,186], ["sin",51,62,186], ["cos",49,108,186], ["tan",47,155,186], ["÷",45,218,186],
                ["x²",42,14,218], ["7",40,62,218], ["8",38,108,218], ["9",36,155,218], ["×",34,218,218],
                ["10ˣ",31,14,250], ["4",29,62,250], ["5",27,108,250], ["6",25,155,250], ["−",23,218,250],
                ["eˣ",20,14,282], ["1",18,62,282], ["2",16,108,282], ["3",14,155,282], ["+",12,218,282],
                ["on",9,14,314], ["0",7,62,314], [".",5,108,314], ["(-)",3,155,314], ["enter",1,218,314]]
        NButton {
            x: modelData[2]; y: modelData[3]; width: 33; height: 19
            text: modelData[0]; keymap_id: 100 + modelData[1]
            color: modelData[1] === 86 ? "#68cce0" : (active ? active_color : back_color)

            Text {
                text: labels[modelData[1]] || ""
                anchors.bottom: parent.top
                anchors.horizontalCenter: parent.horizontalCenter
                color: "#68cce0"
                font.pixelSize: 9
                font.bold: true
            }
            Image {
                source: icons[modelData[1]] ? "qrc:/keyimages/resources/keyimages/" + icons[modelData[1]] + ".png" : ""
                height: 10
                anchors.bottom: parent.top
                anchors.horizontalCenter: parent.horizontalCenter
                fillMode: Image.PreserveAspectFit
                mipmap: true
            }
        }
    }

    // Small keys between the large ones
    Repeater {
        model: [["=",87,1,138], ["<",65,1,170], [">",54,1,202], ["i",43,1,234], ["EE",32,1,266], ["π",21,1,298], ["θ",10,1,330],
                ["|",74,47,138], ["A",72,93,138], ["B",70,140,138], ["C",68,190,138], ["⚑",66,249,138],
                ["D",63,47,170], ["E",61,93,170], ["F",59,140,170], ["G",57,190,170], ["'",55,249,170],
                ["H",52,47,202], ["I",50,93,202], ["J",48,140,202], ["K",46,190,202], ["\"",44,249,202],
                ["L",41,47,234], ["M",39,93,234], ["N",37,140,234], ["O",35,190,234], [":",33,249,234],
                ["P",30,47,266], ["Q",28,93,266], ["R",26,140,266], ["S",24,190,266], ["?",22,249,266],
                ["T",19,47,298], ["U",17,93,298], ["V",15,140,298], ["W",13,190,298], [",",11,249,298],
                ["X",8,47,330], ["Y",6,93,330], ["Z",4,140,330], ["␣",2,190,330], ["↵",0,249,330]]
        NButton {
            x: modelData[2]; y: modelData[3]; width: 15; height: 15; radius: 7
            text: modelData[0]; keymap_id: 100 + modelData[1]
            back_color: /^[A-Z]$/.test(modelData[0]) ? "#4a8f22" : "#223"
        }
    }
}
