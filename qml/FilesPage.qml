import QtQuick 2.3
import QtQuick.Controls 1.2
import QtQuick.Dialogs 1.2
import QtQuick.Layouts 1.0
import Firebird.Emu 1.0

// File transfer and Script Editor, shown over the mobile interface
Rectangle {
    id: page
    color: "white"

    signal closed
    property bool editing: false
    property string confirmDelete: ""
    property bool confirmClear: false

    function join(name) { return Docs.folder + "/" + name; }
    function back() {
        if(editing) editing = false;
        else closed();
    }

    Component.onCompleted: if(Emu.isRunning) Docs.list(Docs.folder)

    // Do not let touches through to the calculator
    MouseArea { anchors.fill: parent }

    Connections {
        target: Docs
        onScriptOpened: {
            editor.text = code;
            editorTitle.text = path;
            page.editing = true;
        }
    }

    FileDialog {
        id: luaDialog
        title: "Lua file"
        onAccepted: {
            var code = Docs.readLua(fileUrl);
            if(code !== "") editor.text = code;
        }
    }
    FileDialog {
        id: sendDialog
        nameFilters: ["TNS (*.tns)"]
        onAccepted: Docs.send(fileUrl)
    }
    FileDialog {
        id: saveDialog
        property string source
        selectExisting: false
        nameFilters: ["TNS (*.tns)"]
        onAccepted: Docs.download(source, fileUrl)
    }
    MessageDialog {
        id: replaceDialog
        title: "Script Editor"
        text: "This page is not empty. Inserting a script replaces its first application. Continue?"
        standardButtons: StandardButton.Yes | StandardButton.No
        onYes: Docs.setScript(editor.text, true)
    }

    // File list
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 6
        visible: !page.editing

        RowLayout {
            Button { text: "Close"; onClicked: page.closed() }
            Button { text: "Refresh"; enabled: Emu.isRunning && !Docs.busy; onClicked: Docs.list(Docs.folder) }
            Button { text: "Send file"; enabled: Emu.isRunning && !Docs.busy; onClicked: sendDialog.open() }
        }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.WrapAtWordBoundaryOrAnywhere
            font.bold: true
            text: "My Documents" + Docs.folder
        }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: Emu.isRunning ? Docs.status : "Start or resume the calculator first."
        }
        Button {
            visible: Docs.folder !== ""
            text: "⬆ Up"
            enabled: !Docs.busy
            onClicked: Docs.list(Docs.folder.substring(0, Docs.folder.lastIndexOf("/")))
        }
        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 4
            model: Docs.files
            delegate: Rectangle {
                width: parent.width
                height: column.height + 12
                color: "#eee"
                Column {
                    id: column
                    x: 6; y: 6
                    width: parent.width - 12
                    spacing: 4
                    Text {
                        width: parent.width
                        elide: Text.ElideMiddle
                        font.pointSize: 14
                        text: (modelData.isDir ? "📁 " : "📄 ") + modelData.name
                    }
                    Row {
                        spacing: 4
                        Button {
                            text: "Open"
                            visible: modelData.isDir
                            enabled: !Docs.busy
                            onClicked: Docs.list(page.join(modelData.name))
                        }
                        Button {
                            text: "Script Editor"
                            visible: !modelData.isDir && /\.tns$/i.test(modelData.name)
                            enabled: !Docs.busy
                            onClicked: Docs.openScript(page.join(modelData.name))
                        }
                        Button {
                            text: "Download"
                            visible: !modelData.isDir
                            enabled: !Docs.busy
                            onClicked: { saveDialog.source = page.join(modelData.name); saveDialog.open(); }
                        }
                        Button {
                            text: page.confirmDelete === modelData.name ? "Sure?" : "Delete"
                            enabled: !Docs.busy
                            onClicked: {
                                if(page.confirmDelete !== modelData.name) {
                                    page.confirmDelete = modelData.name;
                                    return;
                                }
                                page.confirmDelete = "";
                                Docs.remove(page.join(modelData.name), modelData.isDir);
                            }
                        }
                    }
                }
            }
        }
    }

    // Script Editor
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 6
        visible: page.editing

        Text { id: editorTitle; Layout.fillWidth: true; elide: Text.ElideMiddle; font.bold: true }
        Flow {
            Layout.fillWidth: true
            spacing: 4
            Button { text: "Back"; onClicked: page.editing = false }
            Button {
                text: "Set Script"
                enabled: !Docs.busy
                onClicked: if(!Docs.setScript(editor.text, false)) replaceDialog.open()
            }
            Button { text: "Lua file"; onClicked: luaDialog.open() }
            Button { text: "Check Syntax"; onClicked: Docs.checkSyntax(editor.text) }
            Button {
                text: page.confirmClear ? "Sure?" : "Delete syntax"
                onClicked: {
                    if(page.confirmClear) editor.text = "";
                    page.confirmClear = !page.confirmClear;
                }
            }
        }
        TextArea {
            id: editor
            Layout.fillWidth: true
            Layout.fillHeight: true
            font.family: "monospace"
            font.pointSize: 11
            wrapMode: TextEdit.NoWrap
            textFormat: TextEdit.PlainText
            inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
        }
        Text { Layout.fillWidth: true; wrapMode: Text.Wrap; text: Docs.status }
    }
}
