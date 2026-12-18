import QtQuick
import com.wouldymods.blobset 1.0

// The games' flat Lua data (the V4 games, Rugby League Live 3 / 4 and Don Bradman Cricket 17; flatluadata.blob.dat +
// flatluadata.init.blob.luadata: the script-config tables the
// game reads without running Lua) in the Lua editor. Double clicking either file opens it; FlatLuaManager decompiles
// the tables into Lua, and Save to Mods compiles them back into the three flatluadata files in the mods folder.
Item {
    id: flatLuaRoot
    anchors.fill: parent

    Rectangle {
        anchors.fill: parent
        color: BtDarkStyle.bgDarkest
        z: -1
    }

    FlatLuaManager {
        id: flatLua
    }

    LuaEditor {
        id: editor
        anchors.fill: parent
        manager: flatLua
        closeTip: "Back to the files (Esc)"
        saveTip: "Compile the tables and write flatluadata.blob.dat, flatluadata.init.blob.luadata and its .debug into the mods folder (Ctrl+S)"
        savingMessage: "Compiled - writing the flatluadata files into the mods folder..."
        checkOkMessage: "No errors: the tables compile."
        unsavedInfo: "Save compiles the tables into the flatluadata files in the mods folder."
        onClosed: appOrchestrator.viewChanged("qrc:/qt/qml/com/wouldymods/blobset/qml/views/MainForm.qml")
    }

    Component.onCompleted: editor.request(0, "flatluadata.blob.dat")
}
