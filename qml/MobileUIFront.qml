import Firebird.Emu 1.0
import Firebird.UIComponents 1.0

import QtQuick 2.0
import QtQuick.Layouts 1.0

GridLayout {
    id: mobileui

    // For previewing just this component
    width: 600
    height: 800

    // Which keypad is shown, and the background color that goes with it
    property bool clickpad: Emu.clickpad()
    property color keypadColor: keypad.item ? keypad.item.color : "#222"

    columns: 2
    columnSpacing: 0
    rowSpacing: 0

    VerticalSwipeBar {
        id: swipeBar
        Layout.preferredHeight: screen.implicitHeight

        onClicked: listView.openDrawer()
    }

    EmuScreen {
        id: screen
        implicitHeight: (mobileui.width - swipeBar.implicitWidth) / 320 * 240
        Layout.fillWidth: true

        focus: true

        Timer {
            interval: 35
            running: true
            repeat: true
            onTriggered: screen.update()
        }
    }

    // Keypad and switch, scaled so that everything is visible at once
    Rectangle {
        id: controls

        Layout.fillHeight: true
        Layout.fillWidth: true
        Layout.columnSpan: 2
        color: mobileui.keypadColor
        clip: true

        property real keypadScale: keypad.width > 0 && keypad.height > 0
            ? Math.max(0, Math.min(width / keypad.width, (height - keypadSwitch.height - iosmargin.height) / keypad.height))
            : 1

        Loader {
            id: keypad
            source: mobileui.clickpad ? "Clickpad.qml" : "Keypad.qml"
            x: (controls.width - width * controls.keypadScale) / 2
            transform: Scale { xScale: controls.keypadScale; yScale: controls.keypadScale }
        }

        // Switch between Touchpad and Clickpad. The OS detects the keypad when it boots.
        Rectangle {
            id: keypadSwitch
            property bool confirm: false

            y: keypad.height*controls.keypadScale
            width: controls.width
            height: switchText.implicitHeight * 1.6
            color: "#223"

            Text {
                id: switchText
                anchors.centerIn: parent
                color: "white"
                text: keypadSwitch.confirm ? "Tap again: reset (unsaved work is lost)"
                                           : (mobileui.clickpad ? "Clickpad" : "Touchpad") + " (tap to switch)"
            }

            Timer { id: confirmTimeout; interval: 4000; onTriggered: keypadSwitch.confirm = false }

            MouseArea {
                anchors.fill: parent
                onClicked: {
                    if(Emu.isRunning && !keypadSwitch.confirm) {
                        keypadSwitch.confirm = true;
                        confirmTimeout.restart();
                        return;
                    }
                    keypadSwitch.confirm = false;
                    Emu.setClickpad(!mobileui.clickpad);
                    mobileui.clickpad = Emu.clickpad();
                    if(Emu.isRunning)
                        Emu.reset();
                }
            }
        }

        Rectangle {
            id: iosmargin
            color: mobileui.keypadColor

            anchors {
                left: parent.left
                right: parent.right
                bottom: parent.bottom
            }

            // This is needed to avoid opening the control center
            height: Qt.platform.os === "ios" ? 20 : 0
        }
    }

    states: [ State {
        name: "tabletMode"
        when: mobileui.width > mobileui.height

        PropertyChanges {
            target: mobileui
            columns: 3
            layoutDirection: Emu.leftHanded ? Qt.RightToLeft : Qt.LeftToRight
        }

        PropertyChanges {
            target: swipeBar
            visible: false
        }

        /* Keypad fills right side, as wide as needed */
        PropertyChanges {
            target: controls
            Layout.minimumWidth: Math.floor(Math.min(mobileui.width / 2, keypad.width/keypad.height * (mobileui.height - iosmargin.height - keypadSwitch.height)))
            Layout.maximumWidth: Layout.minimumWidth
            Layout.fillHeight: true
            Layout.columnSpan: 1
        }

        /* Screen centered on the remaining space on the left */
        PropertyChanges {
            target: screen
            Layout.fillHeight: true
            Layout.fillWidth: true
        }
    }]
}
