import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

Rectangle {
    id: root

    property string title: ""
    property var items: []
    property string selectionType: ""

    color: "#12181b"
    border.color: "#38505c"
    border.width: 1
    radius: 8
    implicitHeight: 220
    Layout.fillWidth: true

    function chartTotal() {
        var total = 0
        for (var i = 0; i < items.length; ++i) {
            total += Number(items[i].value || 0)
        }
        return total
    }

    function itemOpacity(item) {
        if (item.selected) {
            return 1.0
        }
        if (item.faded) {
            return 0.24
        }
        return 1.0
    }

    function selectLabel(label) {
        if (typeof dashboardModel === "undefined") {
            return
        }

        if (selectionType === "condutor") {
            dashboardModel.selectCondutor(label)
        } else if (selectionType === "veiculo") {
            dashboardModel.selectVeiculo(label)
        }
    }

    onItemsChanged: chartCanvas.requestPaint()

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        Text {
            text: root.title
            color: "#f5f8fa"
            font.pixelSize: 15
            font.bold: true
            elide: Text.ElideRight
            Layout.fillWidth: true
        }

        RowLayout {
            spacing: 12
            Layout.fillWidth: true
            Layout.fillHeight: true

            Item {
                Layout.preferredWidth: 152
                Layout.fillHeight: true

                Canvas {
                    id: chartCanvas
                    anchors.centerIn: parent
                    width: Math.min(parent.width, parent.height, 142)
                    height: width
                    visible: items.length > 0

                    onPaint: {
                        var ctx = getContext("2d")
                        ctx.clearRect(0, 0, width, height)

                        var total = root.chartTotal()
                        if (total <= 0) {
                            return
                        }

                        var cx = width / 2
                        var cy = height / 2
                        var radius = width * 0.44
                        var innerRadius = width * 0.23
                        var start = -Math.PI / 2

                        for (var i = 0; i < items.length; ++i) {
                            var item = items[i]
                            var value = Number(item.value || 0)
                            if (value <= 0) {
                                continue
                            }

                            var sweep = (value / total) * Math.PI * 2
                            ctx.beginPath()
                            ctx.moveTo(cx, cy)
                            ctx.arc(cx, cy, radius, start, start + sweep, false)
                            ctx.closePath()
                            ctx.globalAlpha = root.itemOpacity(item)
                            ctx.fillStyle = item.color || "#8fc2d6"
                            ctx.fill()
                            ctx.globalAlpha = 1
                            ctx.strokeStyle = "#111416"
                            ctx.lineWidth = 2
                            ctx.stroke()
                            start += sweep
                        }

                        ctx.globalAlpha = 1
                        ctx.beginPath()
                        ctx.arc(cx, cy, innerRadius, 0, Math.PI * 2, false)
                        ctx.fillStyle = "#12181b"
                        ctx.fill()
                    }

                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor

                        ToolTip {
                            id: pieToolTip
                            visible: false
                            text: ""
                            delay: 50
                            timeout: 5000
                        }

                        onExited: pieToolTip.visible = false

                        onPositionChanged: function(mouse) {
                            var total = root.chartTotal()
                            if (total <= 0) {
                                pieToolTip.visible = false
                                return
                            }

                            var dx = mouse.x - chartCanvas.width / 2
                            var dy = mouse.y - chartCanvas.height / 2
                            var distance = Math.sqrt(dx * dx + dy * dy)
                            var outer = chartCanvas.width * 0.44
                            var inner = chartCanvas.width * 0.23
                            if (distance < inner || distance > outer) {
                                pieToolTip.visible = false
                                return
                            }

                            var angle = Math.atan2(dy, dx) + Math.PI / 2
                            if (angle < 0) {
                                angle += Math.PI * 2
                            }

                            var cursor = 0
                            for (var i = 0; i < items.length; ++i) {
                                var item = items[i]
                                var value = Number(item.value || 0)
                                var sweep = (value / total) * Math.PI * 2
                                if (angle >= cursor && angle <= cursor + sweep) {
                                    var pct = (value / total * 100).toFixed(1).replace('.', ',')
                                    pieToolTip.text = value + " (" + pct + "%)"
                                    pieToolTip.x = mouse.x + 10
                                    pieToolTip.y = mouse.y + 10
                                    pieToolTip.visible = true
                                    return
                                }
                                cursor += sweep
                            }
                            pieToolTip.visible = false
                        }

                        onClicked: function(mouse) {
                            var total = root.chartTotal()
                            if (total <= 0) {
                                pieToolTip.visible = false
                                return
                            }

                            var dx = mouse.x - chartCanvas.width / 2
                            var dy = mouse.y - chartCanvas.height / 2
                            var distance = Math.sqrt(dx * dx + dy * dy)
                            var outer = chartCanvas.width * 0.44
                            var inner = chartCanvas.width * 0.23
                            if (distance < inner || distance > outer) {
                                return
                            }

                            var angle = Math.atan2(dy, dx) + Math.PI / 2
                            if (angle < 0) {
                                angle += Math.PI * 2
                            }

                            var cursor = 0
                            for (var i = 0; i < items.length; ++i) {
                                var item = items[i]
                                var value = Number(item.value || 0)
                                var sweep = (value / total) * Math.PI * 2
                                if (angle >= cursor && angle <= cursor + sweep) {
                                    root.selectLabel(item.label)
                                    return
                                }
                                cursor += sweep
                            }
                        }
                    }
                }

                Text {
                    anchors.centerIn: parent
                    visible: items.length === 0
                    text: "Sem dados"
                    color: "#8fc2d6"
                    font.pixelSize: 13
                }
            }

            ColumnLayout {
                spacing: 6
                Layout.fillWidth: true
                Layout.fillHeight: true

                Repeater {
                    model: root.items

                    Rectangle {
                        id: legendRow
                        required property var modelData

                        color: modelData.selected ? "#1b2d35" : "transparent"
                        border.color: modelData.selected ? "#8fc2d6" : "transparent"
                        border.width: modelData.selected ? 1 : 0
                        radius: 8
                        height: 28
                        Layout.fillWidth: true
                        opacity: root.itemOpacity(modelData)

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            anchors.rightMargin: 8
                            spacing: 7

                            Rectangle {
                                width: 10
                                height: 10
                                radius: 2
                                color: modelData.color || "#8fc2d6"
                            }

                            Text {
                                text: modelData.label + " (" + modelData.value + ")"
                                color: "#eef1f3"
                                font.pixelSize: 12
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.selectLabel(modelData.label)
                        }
                    }
                }
            }
        }
    }
}
