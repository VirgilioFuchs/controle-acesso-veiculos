import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

Rectangle {
    id: root

    property string title: ""
    property string xAxisLabel: "Dia"
    property string selectType: "veiculo"
    property string emptyText: "Sem dados para o recorte selecionado."
    property var items: []
    property string selectionType: ""
    property string selectionValue: ""

    color: "#12181b"
    border.color: "#38505c"
    border.width: 1
    radius: 8
    clip: true
    implicitHeight: 320
    Layout.fillWidth: true

    readonly property int axisWidth: 42
    readonly property int maxValueForScale: Math.max(1, Math.ceil(root.maxValue * 1.15))

    readonly property var eixoLabels: {
        var seen = {}
        var result = []
        for (var i = 0; i < items.length; ++i) {
            var lbl = (items[i].eixoLabel || items[i].eixo || items[i].label || "").toString()
            if (!seen[lbl]) {
                seen[lbl] = true
                result.push(lbl)
            }
        }
        return result
    }

    readonly property var categorias: {
        var seen = {}
        var result = []
        for (var i = 0; i < items.length; ++i) {
            var cat = (items[i].categoria || items[i].series || items[i].label || "").toString()
            if (!seen[cat]) {
                seen[cat] = true
                result.push(cat)
            }
        }
        return result
    }

    readonly property int maxValue: {
        var m = 1
        for (var i = 0; i < items.length; ++i) {
            m = Math.max(m, Number(items[i].quantidade !== undefined ? items[i].quantidade : items[i].value || 0))
        }
        return m
    }

    function getQtd(eixo, cat) {
        for (var i = 0; i < items.length; ++i) {
            var item = items[i]
            var itemEixo = (item.eixoLabel || item.eixo || item.label || "").toString()
            var itemCat = (item.categoria || item.series || item.label || "").toString()
            if (itemEixo === eixo && itemCat === cat) {
                return Number(item.quantidade !== undefined ? item.quantidade : item.value || 0)
            }
        }
        return 0
    }

    function categoryColor(cat) {
        var normalized = (cat || "").toString().toLowerCase()
        if (normalized === "carro") {
            return "#4f7cff"
        }
        if (normalized === "moto") {
            return "#ff8a4c"
        }
        if (normalized === "van") {
            return "#34c3b3"
        }

        var palette = ["#2d9cdb", "#27ae60", "#f2994a", "#bb6bd9", "#eb5757", "#6fcf97", "#f2c94c", "#56ccf2"]
        var hash = 0
        for (var i = 0; i < normalized.length; ++i) {
            hash = (hash * 31 + normalized.charCodeAt(i)) & 0xffff
        }
        return palette[Math.abs(hash) % palette.length]
    }

    function isFaded(cat) {
        if (root.selectionType === "" || root.selectionType !== root.selectType) {
            return false
        }
        return root.selectionValue !== "" && root.selectionValue !== cat
    }

    function selectCategory(cat) {
        if (typeof dashboardModel === "undefined") {
            return
        }

        if (root.selectType === "veiculo") {
            dashboardModel.selectVeiculo(cat)
        } else if (root.selectType === "marca") {
            dashboardModel.selectMarca(cat)
        } else if (root.selectType === "condutor") {
            dashboardModel.selectCondutor(cat)
        }
    }

    function barHeightFor(value, availableHeight) {
        if (root.maxValueForScale <= 0) {
            return 0
        }
        var paddedHeight = Math.max(0, availableHeight - 10)
        return Math.max(0, (Number(value || 0) / root.maxValueForScale) * paddedHeight)
    }

    function groupWidthFor(areaWidth) {
        return areaWidth / Math.max(1, root.eixoLabels.length)
    }

    function barWidthFor(groupWidth, categoryCount) {
        if (categoryCount <= 1) {
            return Math.max(8, Math.min(28, groupWidth * 0.32))
        }
        return Math.max(4, Math.min(18, (groupWidth - ((categoryCount + 1) * 4)) / categoryCount))
    }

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

        Item {
            id: chartArea
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 145

            Text {
                anchors.centerIn: parent
                visible: root.items.length === 0
                text: root.emptyText
                color: "#8fc2d6"
                font.pixelSize: 13
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                width: parent.width * 0.82
            }

            Item {
                id: plotArea
                anchors.left: parent.left
                anchors.leftMargin: root.axisWidth
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: xAxisRow.top
                anchors.bottomMargin: 6
                visible: root.items.length > 0
            }

            Item {
                id: measureLayer
                anchors.fill: plotArea
                visible: root.items.length > 0

                Repeater {
                    model: 5

                    Item {
                        required property int index
                        y: Math.round(measureLayer.height * index / 4)
                        width: measureLayer.width
                        height: 1

                        Rectangle {
                            anchors.left: parent.left
                            anchors.right: parent.right
                            height: 1
                            color: index === 4 ? "#41545f" : "#24343c"
                        }

                            Text {
                                anchors.right: parent.left
                                anchors.rightMargin: 8
                                anchors.verticalCenter: parent.verticalCenter
                                text: String(Math.round(root.maxValueForScale * (4 - index) / 4))
                                color: "#6e8792"
                                font.pixelSize: 10
                            }
                        }
                }
            }

            Row {
                id: groupRow
                anchors.fill: plotArea
                spacing: 2
                visible: root.items.length > 0

                Repeater {
                    model: root.eixoLabels

                    Item {
                        id: eixoGroup
                        required property var modelData
                        property string eixoLabel: String(modelData)
                        width: root.groupWidthFor(groupRow.width)
                        height: groupRow.height

                            Row {
                                anchors.horizontalCenter: parent.horizontalCenter
                                anchors.bottom: parent.bottom
                            spacing: 4

                            Repeater {
                                model: root.categorias

                                Item {
                                    required property var modelData
                                    property string categoria: String(modelData)
                                    property int qtd: root.getQtd(eixoLabel, categoria)
                                    width: root.barWidthFor(eixoGroup.width, root.categorias.length)
                                    height: groupRow.height

                                    Rectangle {
                                        anchors.left: parent.left
                                        anchors.right: parent.right
                                        anchors.bottom: parent.bottom
                                        height: root.barHeightFor(qtd, parent.height)
                                        radius: 3
                                        color: root.categoryColor(categoria)
                                        opacity: root.isFaded(categoria) ? 0.18 : 1.0
                                        border.color: root.selectionType === root.selectType && root.selectionValue === categoria ? "#e6f3f8" : "transparent"
                                        border.width: root.selectionType === root.selectType && root.selectionValue === categoria ? 1 : 0

                                        ToolTip.visible: barMouse.containsMouse
                                        ToolTip.text: categoria + ": " + qtd
                                        ToolTip.delay: 80
                                        ToolTip.timeout: 3000

                                        MouseArea {
                                            id: barMouse
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: root.selectCategory(categoria)
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            Row {
                id: xAxisRow
                anchors.left: plotArea.left
                anchors.right: plotArea.right
                anchors.rightMargin: root.items.length > 0 && root.xAxisLabel !== "" ? 34 : 0
                anchors.bottom: parent.bottom
                height: 30
                spacing: 2
                visible: root.items.length > 0

                Repeater {
                    model: root.eixoLabels

                    Item {
                        required property var modelData
                        required property int index
                        property int delegateIndex: index
                        width: root.groupWidthFor(plotArea.width)
                        height: 30

                        Text {
                            anchors.fill: parent
                            property int total: root.eixoLabels.length
                            visible: total <= 12 || parent.delegateIndex % Math.max(1, Math.ceil(total / 12)) === 0
                            text: String(modelData)
                            color: "#8fc2d6"
                            font.pixelSize: 10
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                        }
                    }
                }
            }

            Text {
                anchors.right: plotArea.right
                anchors.verticalCenter: xAxisRow.verticalCenter
                text: root.xAxisLabel
                color: "#6e8792"
                font.pixelSize: 10
                font.bold: true
                visible: root.items.length > 0 && root.xAxisLabel !== ""
            }
        }

        Flow {
            Layout.fillWidth: true
            spacing: 8

            Repeater {
                model: root.categorias

                Row {
                    required property var modelData
                    spacing: 4
                    opacity: root.isFaded(String(modelData)) ? 0.35 : 1.0

                    Rectangle {
                        width: 10
                        height: 10
                        radius: 2
                        color: root.categoryColor(modelData)
                        anchors.verticalCenter: parent.verticalCenter
                    }

                    Text {
                        text: String(modelData)
                        color: "#eef1f3"
                        font.pixelSize: 12
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
            }
        }
    }
}
