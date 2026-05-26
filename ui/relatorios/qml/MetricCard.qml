import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root

    property string title: ""
    property string value: ""
    property string caption: ""
    property string cardId: ""
    property bool selected: false
    property bool faded: false

    signal clicked()

    color: selected ? "#192b34" : "#12181b"
    border.color: selected ? "#8fc2d6" : "#38505c"
    border.width: selected ? 2 : 1
    radius: 8
    opacity: faded ? 0.35 : 1.0

    implicitHeight: 128
    Layout.fillWidth: true

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 6

        Item {
            Layout.fillHeight: true
        }

        Text {
            text: root.title
            color: "#f5f8fa"
            font.pixelSize: 15
            font.bold: true
            elide: Text.ElideRight
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
        }

        Text {
            text: root.value
            color: "#ffffff"
            font.pixelSize: 30
            font.bold: true
            elide: Text.ElideRight
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            minimumPixelSize: 18
            fontSizeMode: Text.Fit
        }

        Text {
            text: root.caption
            color: "#8fc2d6"
            font.pixelSize: 12
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
        }

        Item {
            Layout.fillHeight: true
        }
    }

    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: {
            root.clicked()
            if (typeof dashboardModel !== "undefined") {
                dashboardModel.selectCard(root.cardId)
            }
        }
    }
}
