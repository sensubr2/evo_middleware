import QtQuick 2.3
import com.cmaf.bluetooth.remote 1.0

Item {
    id : root
    width: 800
    height: 600

    Rectangle {
        id: mainRectangle
        visible: true
        width: parent.width
        height: parent.height
        Keys.enabled: true

        Text {
            width: 539
            height: 27
            color: "#dd0909"
            text: qsTr("Welcome to OMNI REMOTES - Easily configure/update your STB")
            font.underline: true
            verticalAlignment: Text.AlignVCenter
            anchors.verticalCenterOffset: -188
            anchors.horizontalCenterOffset: 1
            font.pointSize: 17
            font.family: "Times New Roman"
            anchors.centerIn: parent
        }

        Image {
            source:"simplesetup_1_main.jpg"
        }

        Component.onCompleted: {
            SSAction.updateSettings();
        }
    }
}
