#include "tabentradadesign.h"

#include "../../../repositories/acessosrepository.h"

#include <QFrame>
#include <QGridLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

TabEntradaDesign::TabEntradaDesign(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *layoutEntrada = new QVBoxLayout(this);
    layoutEntrada->setContentsMargins(0, 0, 0, 0);
    layoutEntrada->setSpacing(18);

    QWidget *tableContainer = new QWidget(this);
    QGridLayout *tableLayout = new QGridLayout(tableContainer);
    tableLayout->setContentsMargins(0, 0, 0, 0);

    tvEntrada = new QTableView(this);
    tvEntrada->setObjectName("tvEntrada");
    tvEntrada->setSelectionBehavior(QAbstractItemView::SelectRows);
    tvEntrada->setSelectionMode(QAbstractItemView::SingleSelection);
    tvEntrada->setAlternatingRowColors(true);
    tvEntrada->horizontalHeader()->setStretchLastSection(false);
    tvEntrada->verticalHeader()->setVisible(false);

    lblNenhumVeiculoEncontrado = new QLabel("Nenhum veiculo encontrado", this);
    lblNenhumVeiculoEncontrado->setAlignment(Qt::AlignCenter);
    lblNenhumVeiculoEncontrado->setStyleSheet(
        "color: #cfcfcf; font-size: 16px; font-weight: 600; background: transparent;");
    lblNenhumVeiculoEncontrado->hide();

    tableLayout->addWidget(tvEntrada, 0, 0);
    tableLayout->addWidget(lblNenhumVeiculoEncontrado, 0, 0, Qt::AlignCenter);

    QWidget *buttonPanel = new QWidget(this);
    QGridLayout *botoesLayout = new QGridLayout(buttonPanel);
    botoesLayout->setContentsMargins(0, 0, 0, 0);
    botoesLayout->setHorizontalSpacing(12);
    botoesLayout->setVerticalSpacing(12);

    const QString buttonStyle =
        "QPushButton {"
        " min-height: 50px;"
        " min-width: 166px;"
        " padding: 10px 18px;"
        " font-size: 15px;"
        " font-weight: 600;"
        " border-radius: 8px;"
        " border: 1px solid #4c4c4c;"
        " background-color: #2b2b2b;"
        " color: #f2f2f2;"
        "}"
        "QPushButton:hover { background-color: #343434; }"
        "QPushButton:pressed { background-color: #232323; }"
        "QPushButton:disabled {"
        " background-color: #1d1d1d;"
        " color: #7b7b7b;"
        " border-color: #343434;"
        "}";

    btnInserir = new QPushButton("Inserir", this);
    btnInserir->setObjectName("btnInserir");
    btnInserir->setStyleSheet(buttonStyle);

    btnAlterar = new QPushButton("Alterar", this);
    btnAlterar->setObjectName("btnAlterar");
    btnAlterar->setStyleSheet(buttonStyle);

    btnExcluir = new QPushButton("Excluir", this);
    btnExcluir->setObjectName("btnExcluir");
    btnExcluir->setStyleSheet(buttonStyle);

    btnConcluirSaida = new QPushButton("Concluir Saida", this);
    btnConcluirSaida->setObjectName("btnConcluirSaida");
    btnConcluirSaida->setStyleSheet(buttonStyle);

    btnAlterar->setEnabled(false);
    btnExcluir->setEnabled(false);
    btnConcluirSaida->setEnabled(false);

    botoesLayout->addWidget(btnInserir, 0, 0);
    botoesLayout->addWidget(btnAlterar, 0, 1);
    botoesLayout->addWidget(btnExcluir, 1, 0);
    botoesLayout->addWidget(btnConcluirSaida, 1, 1);

    const QString legendBaseStyle =
        "QFrame { border-radius: 10px; padding: 4px; }"
        "QLabel { color: #ededed; }";

    QFrame *fieldsLegendFrame = new QFrame(this);
    fieldsLegendFrame->setObjectName("fieldsLegendFrame");
    fieldsLegendFrame->setStyleSheet(
        legendBaseStyle +
        "QFrame#fieldsLegendFrame { background-color: #203329; border: 1px solid #4f7a60; }");
    QVBoxLayout *fieldsLegendLayout = new QVBoxLayout(fieldsLegendFrame);
    fieldsLegendLayout->setContentsMargins(14, 12, 14, 12);
    fieldsLegendLayout->addWidget(new QLabel("<b>Preencha rapido</b>", fieldsLegendFrame));
    fieldsLegendLayout->addWidget(new QLabel("Placa, modelo e condutor.", fieldsLegendFrame));
    fieldsLegendLayout->addWidget(new QLabel("Digite condutor para ver sugestoes.", fieldsLegendFrame));

    QFrame *buttonsLegendFrame = new QFrame(this);
    buttonsLegendFrame->setObjectName("buttonsLegendFrame");
    buttonsLegendFrame->setStyleSheet(
        legendBaseStyle +
        "QFrame#buttonsLegendFrame { background-color: #3a2d18; border: 1px solid #8f7042; }");
    QVBoxLayout *buttonsLegendLayout = new QVBoxLayout(buttonsLegendFrame);
    buttonsLegendLayout->setContentsMargins(14, 12, 14, 12);
    buttonsLegendLayout->addWidget(new QLabel("<b>Atalhos</b>", buttonsLegendFrame));
    buttonsLegendLayout->addWidget(new QLabel("Ctrl+N novo | F2 alterar", buttonsLegendFrame));
    buttonsLegendLayout->addWidget(new QLabel("Del excluir | Ctrl+Enter saida", buttonsLegendFrame));
    buttonsLegendLayout->addWidget(new QLabel("Ctrl+1/2/3 troca abas", buttonsLegendFrame));

    QFrame *parkingCardFrame = new QFrame(this);
    parkingCardFrame->setObjectName("parkingAvailabilityCard");
    parkingCardFrame->setStyleSheet(
        legendBaseStyle +
        "QFrame#parkingAvailabilityCard { background-color: #171c1f; border: 1px solid #314048; }"
        "QLabel#parkingAvailabilityTitle { color: #eef1f3; font-size: 14px; font-weight: 700; }"
        "QLabel#parkingAvailabilityValue { color: #ffffff; font-size: 26px; font-weight: 800; }"
        "QLabel#parkingAvailabilityCaption { color: #8fc2d6; }"
        "QFrame#parkingAvailabilityCard QLabel[parkingMetricLabel=\"true\"] { color: #d7e1e6; }"
        "QFrame#parkingAvailabilityCard QLabel[parkingMetricValue=\"true\"] { color: #ffffff; font-weight: 700; }");
    QVBoxLayout *parkingCardLayout = new QVBoxLayout(parkingCardFrame);
    parkingCardLayout->setContentsMargins(14, 12, 14, 12);
    parkingCardLayout->setSpacing(8);
    auto *parkingTitle = new QLabel("Vagas disponiveis", parkingCardFrame);
    parkingTitle->setObjectName("parkingAvailabilityTitle");
    m_lblVagasTotal = new QLabel(parkingCardFrame);
    m_lblVagasTotal->setObjectName("parkingAvailabilityValue");
    m_lblVagasCarroVan = new QLabel(parkingCardFrame);
    m_lblVagasCarroVan->setProperty("parkingMetricValue", true);
    m_lblVagasMoto = new QLabel(parkingCardFrame);
    m_lblVagasMoto->setProperty("parkingMetricValue", true);
    auto *parkingCaption = new QLabel("Capacidade fixa: 100 carro/van e 20 motos", parkingCardFrame);
    parkingCaption->setObjectName("parkingAvailabilityCaption");
    parkingCaption->setWordWrap(true);
    parkingCardLayout->addWidget(parkingTitle);
    parkingCardLayout->addWidget(m_lblVagasTotal);
    parkingCardLayout->addWidget(parkingCaption);

    auto *parkingCarRow = new QHBoxLayout();
    auto *parkingCarLabel = new QLabel("Carro/van", parkingCardFrame);
    parkingCarLabel->setProperty("parkingMetricLabel", true);
    parkingCarRow->addWidget(parkingCarLabel);
    parkingCarRow->addStretch(1);
    parkingCarRow->addWidget(m_lblVagasCarroVan);
    parkingCardLayout->addLayout(parkingCarRow);

    auto *parkingMotoRow = new QHBoxLayout();
    auto *parkingMotoLabel = new QLabel("Moto", parkingCardFrame);
    parkingMotoLabel->setProperty("parkingMetricLabel", true);
    parkingMotoRow->addWidget(parkingMotoLabel);
    parkingMotoRow->addStretch(1);
    parkingMotoRow->addWidget(m_lblVagasMoto);
    parkingCardLayout->addLayout(parkingMotoRow);

    m_lblVagasAviso = new QLabel(this);
    m_lblVagasAviso->setObjectName("parkingAvailabilityWarning");
    m_lblVagasAviso->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_lblVagasAviso->setWordWrap(true);
    m_lblVagasAviso->setStyleSheet(
        "color: #ffd1d1;"
        " background-color: #4b1010;"
        " border: 1px solid #7a1b1b;"
        " border-radius: 6px;"
        " padding: 4px 10px;"
        " font-size: 12px;"
        " font-weight: 700;");
    m_lblVagasAviso->hide();

    QWidget *parkingStack = new QWidget(this);
    QVBoxLayout *parkingStackLayout = new QVBoxLayout(parkingStack);
    parkingStackLayout->setContentsMargins(0, 0, 0, 0);
    parkingStackLayout->setSpacing(6);
    parkingStackLayout->addWidget(m_lblVagasAviso, 0, Qt::AlignRight);
    parkingStackLayout->addWidget(parkingCardFrame, 0, Qt::AlignRight | Qt::AlignBottom);

    QHBoxLayout *bottomLayout = new QHBoxLayout();
    bottomLayout->setSpacing(14);
    bottomLayout->addWidget(buttonPanel, 0, Qt::AlignLeft | Qt::AlignBottom);
    bottomLayout->addStretch(1);
    bottomLayout->addWidget(fieldsLegendFrame, 0, Qt::AlignRight | Qt::AlignBottom);
    bottomLayout->addWidget(buttonsLegendFrame, 0, Qt::AlignRight | Qt::AlignBottom);
    bottomLayout->addWidget(parkingStack, 0, Qt::AlignRight | Qt::AlignBottom);

    layoutEntrada->addWidget(tableContainer);
    layoutEntrada->addLayout(bottomLayout);
}

void TabEntradaDesign::updateParkingAvailability(const VagasDisponiveisSnapshot &snapshot)
{
    if (m_lblVagasTotal) {
        m_lblVagasTotal->setText(QStringLiteral("%1 vagas livres").arg(snapshot.totalDisponiveis));
    }
    if (m_lblVagasCarroVan) {
        m_lblVagasCarroVan->setText(QStringLiteral("%1 livres de %2")
                                       .arg(snapshot.disponiveisCarroVan)
                                       .arg(snapshot.capacidadeCarroVan));
        m_lblVagasCarroVan->setStyleSheet(
            snapshot.disponiveisCarroVan <= 0
                ? QStringLiteral("color: #ff6f6f; font-weight: 700;")
                : QStringLiteral("color: #ffffff; font-weight: 700;"));
    }
    if (m_lblVagasMoto) {
        m_lblVagasMoto->setText(QStringLiteral("%1 livres de %2")
                                    .arg(snapshot.disponiveisMoto)
                                    .arg(snapshot.capacidadeMoto));
        m_lblVagasMoto->setStyleSheet(
            snapshot.disponiveisMoto <= 0
                ? QStringLiteral("color: #ff6f6f; font-weight: 700;")
                : QStringLiteral("color: #ffffff; font-weight: 700;"));
    }

    if (!m_lblVagasAviso) {
        return;
    }

    const bool zeroCarroVan = snapshot.disponiveisCarroVan <= 0;
    const bool zeroMoto = snapshot.disponiveisMoto <= 0;
    if (!zeroCarroVan && !zeroMoto) {
        m_lblVagasAviso->clear();
        m_lblVagasAviso->hide();
        return;
    }

    QStringList avisos;
    if (zeroCarroVan) {
        avisos << QStringLiteral("Sem vagas para Carro/van");
    }
    if (zeroMoto) {
        avisos << QStringLiteral("Sem vagas para Moto");
    }

    m_lblVagasAviso->setText(avisos.join(QStringLiteral(" | ")));
    m_lblVagasAviso->show();
}
