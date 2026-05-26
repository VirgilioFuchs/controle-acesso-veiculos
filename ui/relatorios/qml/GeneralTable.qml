import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

Rectangle {
    id: root

    property var items: []
    property string selectionType: ""
    property string selectionValue: ""
    property var marcas: []
    property string brandFilter: ""
    property string selectedMarca: ""
    property bool syncingBrandCombo: false

    color: "#12181b"
    border.color: "#38505c"
    border.width: 1
    radius: 8
    clip: true
    implicitHeight: 320
    Layout.fillWidth: true

    readonly property var filteredItems: {
        var src = root.items || []
        var activeBrand = root.selectedMarca !== "" ? root.selectedMarca : root.brandFilter
        if (activeBrand === "" || activeBrand === "Todas") {
            return src
        }

        var target = activeBrand.toString().toLowerCase()
        return src.filter(function(row) {
            var brand = (row.marca || row.brand || "").toString().toLowerCase()
            return brand === target
        })
    }

    readonly property var visibleRows: {
        return root.filteredItems.filter(function(row) {
            return root.rowVisible(row)
        })
    }

    function normalizeCondutorType(label) {
        var value = (label || "").toString().toLowerCase()
        if (value === "funcionário" || value === "funcionario") {
            return "funcionario"
        }
        if (value === "fornecedor") {
            return "fornecedor"
        }
        return "responsavel"
    }

    function rowVisible(row) {
        if (!row) {
            return true
        }

        if (root.selectionType === "") {
            return true
        }

        var selection = (root.selectionValue || "").toString().toLowerCase()

        if (root.selectionType === "condutor") {
            var condutorCategoria = (row.condutorCategoria || row.condutor_categoria || "").toString().toLowerCase()
            return condutorCategoria === selection || condutorCategoria === root.normalizeCondutorType(root.selectionValue)
        }

        if (root.selectionType === "veiculo") {
            var veiculoCategoria = (row.veiculoCategoria || row.veiculo_categoria || "").toString().toLowerCase()
            return veiculoCategoria === selection
        }

        if (root.selectionType === "marca") {
            if (root.brandFilter !== "" && root.brandFilter.toString().toLowerCase() !== selection) {
                return true
            }
            var brand = (row.marca || row.brand || "").toString().toLowerCase()
            return brand === selection
        }

        return true
    }

    function displayText(value) {
        return value === undefined || value === null || value === "" ? "—" : String(value)
    }

    function rowOpacity(row) {
        if (root.selectionType === "") {
            return 1.0
        }
        return root.rowVisible(row) ? 1.0 : 0.22
    }

    function rowSelected(row) {
        return root.rowVisible(row) && root.selectionType !== ""
    }

    function syncBrandCombo() {
        var target = root.selectedMarca || root.brandFilter
        if (target === "" || target === "Todas") {
            if (brandCombo.currentIndex !== 0) {
                root.syncingBrandCombo = true
                brandCombo.currentIndex = 0
                root.syncingBrandCombo = false
            }
            return
        }

        var targetLower = target.toString().toLowerCase()
        var model = brandCombo.model || []
        for (var i = 0; i < model.length; ++i) {
            if (String(model[i]).toLowerCase() === targetLower) {
                if (brandCombo.currentIndex !== i) {
                    root.syncingBrandCombo = true
                    brandCombo.currentIndex = i
                    root.syncingBrandCombo = false
                }
                return
            }
        }
    }

    function headerCellWidth(baseWidth, fillWidth) {
        return fillWidth ? undefined : baseWidth
    }

    onSelectedMarcaChanged: syncBrandCombo()

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "Tabela Geral"
                color: "#f5f8fa"
                font.pixelSize: 15
                font.bold: true
                Layout.fillWidth: true
                elide: Text.ElideRight
            }

            Text {
                text: "Marca:"
                color: "#a7b6bf"
                font.pixelSize: 12
                verticalAlignment: Text.AlignVCenter
            }

            ComboBox {
                id: brandCombo
                objectName: "tabelaMarcaCombo"
                Layout.preferredWidth: 160
                Layout.preferredHeight: 34
                model: ["Todas"].concat(root.marcas || [])

                Component.onCompleted: root.syncBrandCombo()

                onCurrentTextChanged: {
                    if (root.syncingBrandCombo) {
                        return
                    }
                    root.brandFilter = currentText === "Todas" ? "" : currentText
                    if (typeof dashboardModel !== "undefined") {
                        dashboardModel.setMarcaSelecionada(currentText === "Todas" ? "" : currentText)
                    }
                }

                contentItem: Text {
                    leftPadding: 8
                    rightPadding: 8
                    text: brandCombo.displayText
                    color: "#eef1f3"
                    font.pixelSize: 12
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }

                background: Rectangle {
                    color: "#0f1417"
                    border.color: "#41545f"
                    border.width: 1
                    radius: 6
                }

                popup: Popup {
                    y: brandCombo.height
                    width: brandCombo.width
                    padding: 0

                    contentItem: ListView {
                        clip: true
                        implicitHeight: Math.min(contentHeight, 200)
                        model: brandCombo.delegateModel
                        currentIndex: brandCombo.highlightedIndex
                        ScrollIndicator.vertical: ScrollIndicator {}
                    }

                    background: Rectangle {
                        color: "#1a2530"
                        border.color: "#41545f"
                        border.width: 1
                        radius: 6
                    }
                }

                delegate: ItemDelegate {
                    width: brandCombo.width
                    contentItem: Text {
                        text: modelData
                        color: "#eef1f3"
                        font.pixelSize: 12
                        leftPadding: 8
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                    }
                    background: Rectangle {
                        color: hovered ? "#21313a" : "transparent"
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 32
            color: "#1c2d36"
            radius: 6

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                spacing: 10

                Text {
                    text: "Tipo"
                    font.pixelSize: 12
                    font.bold: true
                    color: "#8fc2d6"
                    Layout.preferredWidth: 82
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }

                Rectangle {
                    Layout.preferredWidth: 1
                    Layout.fillHeight: true
                    color: "#2b3f48"
                }

                Text {
                    text: "Condutor"
                    font.pixelSize: 12
                    font.bold: true
                    color: "#8fc2d6"
                    Layout.preferredWidth: 150
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }

                Rectangle {
                    Layout.preferredWidth: 1
                    Layout.fillHeight: true
                    color: "#2b3f48"
                }

                Text {
                    text: "Permanência"
                    font.pixelSize: 12
                    font.bold: true
                    color: "#8fc2d6"
                    Layout.preferredWidth: 96
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }

                Rectangle {
                    Layout.preferredWidth: 1
                    Layout.fillHeight: true
                    color: "#2b3f48"
                }

                Text {
                    text: "Entrada"
                    font.pixelSize: 12
                    font.bold: true
                    color: "#8fc2d6"
                    Layout.preferredWidth: 92
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }

                Rectangle {
                    Layout.preferredWidth: 1
                    Layout.fillHeight: true
                    color: "#2b3f48"
                }

                Text {
                    text: "Saída"
                    font.pixelSize: 12
                    font.bold: true
                    color: "#8fc2d6"
                    Layout.preferredWidth: 92
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }

                Rectangle {
                    Layout.preferredWidth: 1
                    Layout.fillHeight: true
                    color: "#2b3f48"
                }

                Text {
                    text: "Status"
                    font.pixelSize: 12
                    font.bold: true
                    color: "#8fc2d6"
                    Layout.preferredWidth: 76
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }

                Rectangle {
                    Layout.preferredWidth: 1
                    Layout.fillHeight: true
                    color: "#2b3f48"
                }

                Text {
                    text: "Veículo"
                    font.pixelSize: 12
                    font.bold: true
                    color: "#8fc2d6"
                    Layout.preferredWidth: 82
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }

                Rectangle {
                    Layout.preferredWidth: 1
                    Layout.fillHeight: true
                    color: "#2b3f48"
                }

                Text {
                    text: "Marca"
                    font.pixelSize: 12
                    font.bold: true
                    color: "#8fc2d6"
                    Layout.preferredWidth: 110
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }

                Rectangle {
                    Layout.preferredWidth: 1
                    Layout.fillHeight: true
                    color: "#2b3f48"
                }

                Text {
                    text: "Modelo"
                    font.pixelSize: 12
                    font.bold: true
                    color: "#8fc2d6"
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ListView {
                id: tableList
                anchors.fill: parent
                clip: true
                model: root.visibleRows
                spacing: 4

                ScrollBar.vertical: ScrollBar {
                    policy: ScrollBar.AsNeeded
                }

                delegate: Rectangle {
                    id: rowRect
                    required property var modelData
                    required property int index

                    width: tableList.width
                    height: 34
                    radius: 5
                    color: index % 2 === 0 ? "#101518" : "#13191d"
                    border.color: root.rowSelected(modelData) ? "#8fc2d6" : "transparent"
                    border.width: root.rowSelected(modelData) ? 1 : 0
                    opacity: root.rowOpacity(modelData)

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        anchors.rightMargin: 8
                        spacing: 10

                        Text {
                            text: root.displayText(modelData.tipoLabel || modelData.tipo || modelData.vehiculoTipo)
                            font.pixelSize: 12
                            color: "#eef1f3"
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                            Layout.preferredWidth: 82
                        }

                        Rectangle {
                            Layout.preferredWidth: 1
                            Layout.fillHeight: true
                            color: "#22323a"
                        }

                        Text {
                            text: root.displayText(modelData.condutor || modelData.condutorNome || modelData.condutorDescricao)
                            font.pixelSize: 12
                            color: "#eef1f3"
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                            Layout.preferredWidth: 150
                        }

                        Rectangle {
                            Layout.preferredWidth: 1
                            Layout.fillHeight: true
                            color: "#22323a"
                        }

                        Text {
                            text: root.displayText(modelData.mediaPermanencia || modelData.permanencia || modelData.tempoPermanencia)
                            font.pixelSize: 12
                            color: "#eef1f3"
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                            Layout.preferredWidth: 96
                        }

                        Rectangle {
                            Layout.preferredWidth: 1
                            Layout.fillHeight: true
                            color: "#22323a"
                        }

                        Text {
                            text: root.displayText(modelData.entradaDataLabel)
                            font.pixelSize: 12
                            color: "#eef1f3"
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                            Layout.preferredWidth: 92
                        }

                        Rectangle {
                            Layout.preferredWidth: 1
                            Layout.fillHeight: true
                            color: "#22323a"
                        }

                        Text {
                            text: root.displayText(modelData.saidaDataLabel)
                            font.pixelSize: 12
                            color: "#eef1f3"
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                            Layout.preferredWidth: 92
                        }

                        Rectangle {
                            Layout.preferredWidth: 1
                            Layout.fillHeight: true
                            color: "#22323a"
                        }

                        Text {
                            text: root.displayText(modelData.statusLabel)
                            font.pixelSize: 12
                            color: "#eef1f3"
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                            Layout.preferredWidth: 76
                        }

                        Rectangle {
                            Layout.preferredWidth: 1
                            Layout.fillHeight: true
                            color: "#22323a"
                        }

                        Text {
                            text: root.displayText(modelData.veiculoLabel)
                            font.pixelSize: 12
                            color: "#eef1f3"
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                            Layout.preferredWidth: 82
                        }

                        Rectangle {
                            Layout.preferredWidth: 1
                            Layout.fillHeight: true
                            color: "#22323a"
                        }

                        Text {
                            text: root.displayText(modelData.marca || modelData.brand)
                            font.pixelSize: 12
                            color: "#eef1f3"
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                            Layout.preferredWidth: 110
                        }

                        Rectangle {
                            Layout.preferredWidth: 1
                            Layout.fillHeight: true
                            color: "#22323a"
                        }

                        Text {
                            text: root.displayText(modelData.modelo || modelData.model)
                            font.pixelSize: 12
                            color: "#eef1f3"
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                    }
                }

                footer: Item {
                    width: tableList.width
                    height: 8
                }
            }

            Text {
                anchors.centerIn: parent
                visible: root.visibleRows.length === 0
                text: root.selectionType !== "" || root.brandFilter !== ""
                      ? "Nenhum registro corresponde à seleção ativa."
                      : "Sem dados para o recorte selecionado."
                color: "#8fc2d6"
                font.pixelSize: 13
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                wrapMode: Text.WordWrap
                width: parent.width * 0.8
            }
        }
    }
}
