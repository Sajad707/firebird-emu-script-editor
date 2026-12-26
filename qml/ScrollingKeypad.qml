import QtQuick 2.0
import QtQuick.Controls 1.0
import Firebird.Emu 1.0

Item {
    id: root
    property bool clickpad: Emu.clickpad()

    // Switch between the two keypads
    NButton {
        id: toggle
        width: parent.width
        height: 20
        text: root.clickpad ? "Clickpad (restart calculator after change)" : "Touchpad (restart calculator after change)"
        keymap_id: -1
        onClicked: {
            Emu.setClickpad(!root.clickpad);
            root.clickpad = Emu.clickpad();
        }
    }

    ScrollView {
        id: controls
        anchors.top: toggle.bottom
        anchors.bottom: parent.bottom
        width: parent.width
        horizontalScrollBarPolicy: Qt.ScrollBarAlwaysOff
        verticalScrollBarPolicy: Qt.ScrollBarAlwaysOff

        Flickable {
            flickableDirection: Flickable.VerticalFlick

            contentWidth: parent.width
            contentHeight: keypad.item.height*controls.width/keypad.item.width

            Loader {
                id: keypad
                source: root.clickpad ? "Clickpad.qml" : "Keypad.qml"
                transform: Scale { origin.x: 0; origin.y: 0; xScale: controls.width/keypad.width; yScale: controls.width/keypad.width }
            }
        }
    }
}
