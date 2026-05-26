import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

Item {
    id: root

    property var dashboardSnapshot: typeof dashboardModel !== "undefined" ? dashboardModel.snapshot : ({})
    property string selectionType: dashboardSnapshot.selectionType || ""
    property string selectionValue: dashboardSnapshot.selectionValue || ""

    anchors.fill: parent

    Rectangle {
        anchors.fill: parent
        color: "#101518"
    }

    Flickable {
        id: pageScroller
        anchors.fill: parent
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        contentWidth: width
        contentHeight: contentColumn.implicitHeight + 20

        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
        }

        ColumnLayout {
            id: contentColumn
            x: 10
            y: 10
            width: Math.max(pageScroller.width - 20, 0)
            spacing: 10

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 0
                    Layout.minimumWidth: 560
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 132
                        spacing: 10

                        MetricCard {
                            title: "Quantidade total de veiculos"
                            value: String(typeof dashboardModel !== "undefined" && dashboardModel.snapshot.totalVeiculos !== undefined ? dashboardModel.snapshot.totalVeiculos : 0)
                            caption: "Registros no recorte ativo"
                            cardId: "totalVeiculos"
                            selected: root.selectionType === "card" && root.selectionValue === "totalVeiculos"
                            faded: root.selectionType !== "" && !selected
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                        }

                        MetricCard {
                            title: "Entraram"
                            value: String(typeof dashboardModel !== "undefined" && dashboardModel.snapshot.totalEntradas !== undefined ? dashboardModel.snapshot.totalEntradas : 0)
                            caption: "Veiculos com entrada"
                            cardId: "totalEntradas"
                            selected: root.selectionType === "card" && root.selectionValue === "totalEntradas"
                            faded: root.selectionType !== "" && !selected
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                        }

                        MetricCard {
                            title: "Sairam"
                            value: String(typeof dashboardModel !== "undefined" && dashboardModel.snapshot.totalSaidas !== undefined ? dashboardModel.snapshot.totalSaidas : 0)
                            caption: "Veiculos com saida"
                            cardId: "totalSaidas"
                            selected: root.selectionType === "card" && root.selectionValue === "totalSaidas"
                            faded: root.selectionType !== "" && !selected
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                        }

                        MetricCard {
                            title: "Tempo medio de permanencia"
                            value: typeof dashboardModel !== "undefined" ? dashboardModel.snapshot.mediaPermanencia : "--"
                            caption: "Media com saidas validas"
                            cardId: "mediaPermanencia"
                            selected: root.selectionType === "card" && root.selectionValue === "mediaPermanencia"
                            faded: root.selectionType !== "" && !selected
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                        }
                    }

                    GeneralTable {
                        items: dashboardSnapshot.tabelaLinhas || []
                        selectionType: root.selectionType
                        selectionValue: root.selectionValue
                        marcas: dashboardSnapshot.marcasDisponiveis || []
                        selectedMarca: dashboardSnapshot.marcaSelecionada || ""
                        Layout.fillWidth: true
                        Layout.minimumHeight: 448
                    }
                }

                ColumnLayout {
                    Layout.preferredWidth: 150
                    Layout.minimumWidth: 130
                    spacing: 10

                    InteractiveDonutChart {
                        title: "Tipos de condutores"
                        items: dashboardSnapshot.condutores || []
                        selectionType: "condutor"
                        Layout.fillWidth: true
                        Layout.preferredHeight: 212
                    }

                    InteractiveDonutChart {
                        title: "Tipos de veiculos"
                        items: dashboardSnapshot.veiculos || []
                        selectionType: "veiculo"
                        Layout.fillWidth: true
                        Layout.preferredHeight: 212
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                InteractiveBarChart {
                    title: "Veiculos por " + (dashboardSnapshot.eixoTemporalLabel || "periodo")
                    xAxisLabel: dashboardSnapshot.eixoTemporalLabel || "Dia"
                    selectType: "veiculo"
                    items: dashboardSnapshot.barTiposVeiculo || []
                    selectionType: root.selectionType
                    selectionValue: root.selectionValue
                    Layout.fillWidth: true
                    Layout.minimumHeight: 330
                    Layout.preferredWidth: 0
                }

                ColumnLayout {
                    Layout.preferredWidth: 360
                    Layout.minimumWidth: 320
                    spacing: 10

                    InteractiveBarChart {
                        title: "Marcas por " + (dashboardSnapshot.eixoTemporalLabel || "periodo")
                        xAxisLabel: dashboardSnapshot.eixoTemporalLabel || "Dia"
                        selectType: "marca"
                        items: dashboardSnapshot.barMarcas || []
                        selectionType: dashboardSnapshot.marcaSelecionada ? "marca" : ""
                        selectionValue: dashboardSnapshot.marcaSelecionada || ""
                        Layout.fillWidth: true
                        Layout.preferredHeight: 232
                    }

                    InteractiveBarChart {
                        title: dashboardSnapshot.marcaSelecionada
                               ? "Modelos - " + dashboardSnapshot.marcaSelecionada
                               : "Modelos"
                        xAxisLabel: ""
                        selectType: ""
                        items: dashboardSnapshot.barModelos || []
                        selectionType: ""
                        selectionValue: ""
                        emptyText: dashboardSnapshot.marcaSelecionada
                                   ? "Sem modelos para a marca selecionada."
                                   : "Selecione uma marca para ver modelos."
                        Layout.fillWidth: true
                        Layout.preferredHeight: 232
                    }
                }
            }
        }
    }
}
