import QtQuick 2.0
import QtQuick.Controls 1.0
import Firebird.Emu 1.0

Item {
    id: root
    property bool clickpad: Emu.clickpad()

    property bool confirm: false

    Timer { id: timeout; interval: 4000; onTriggered: root.confirm = false }

    // Switch between the two keypads. The OS only detects the keypad when it boots,
    // so a running calculator is reset after a second, confirming click.
    NButton {
        id: toggle
        width: parent.width
        height: 20
        text: root.confirm ? "Click again: reset (unsaved work is lost)"
                           : (root.clickpad ? "Clickpad" : "Touchpad") + " (click to switch)"
        keymap_id: -1
        onClicked: {
            if(Emu.isRunning && !root.confirm) {
                root.confirm = true;
                timeout.restart();
                return;
            }
            root.confirm = false;
            Emu.setClickpad(!root.clickpad);
            root.clickpad = Emu.clickpad();
            if(Emu.isRunning)
                Emu.reset();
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
