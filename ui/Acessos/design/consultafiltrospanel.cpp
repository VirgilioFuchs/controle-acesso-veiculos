#include "consultafiltrospanel.h"

#include <QAbstractSpinBox>
#include <QDate>
#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QSignalBlocker>
#include <QTimer>
#include <QVBoxLayout>

ConsultaFiltrosPanel::ConsultaFiltrosPanel(TabMode mode, QWidget *parent)
    : QWidget(parent)
    , m_tabMode(mode)
{
    setupUi();
    setupConnections();
    applyTabMode();
    m_textFilterDebounceTimer.setParent(this);
    m_textFilterDebounceTimer.setSingleShot(true);
    m_textFilterDebounceTimer.setInterval(250);
    connect(&m_textFilterDebounceTimer, &QTimer::timeout, this, &ConsultaFiltrosPanel::emitFiltersIfChanged);
}

// ────────────────────────────────────────────────

bool ConsultaFiltrosPanel::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::KeyPress) {
        const auto *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {
            if (auto *edit = qobject_cast<QLineEdit *>(watched)) {
                edit->deselect();
                return true;
            }
        }
    }

    return QWidget::eventFilter(watched, event);
}

QString ConsultaFiltrosPanel::inputStyle() const
{
    return QStringLiteral(
        "QLineEdit, QDateEdit, QTimeEdit, QSpinBox, QComboBox {"
        " background-color: #1b1b1b;"
        " color: #f3f3f3;"
        " border: 1px solid #3e3e3e;"
        " border-radius: 6px;"
        " padding: 6px 10px;"
        " font-size: 13px;"
        " selection-background-color: #4f5f68;"
        " selection-color: #ffffff;"
        "}"
        "QLineEdit:focus, QDateEdit:focus, QTimeEdit:focus,"
        "QSpinBox:focus, QComboBox:focus {"
        " border: 1px solid #71838d;"
        "}"
        "QAbstractSpinBox::up-button, QAbstractSpinBox::down-button {"
        " subcontrol-origin: border;"
        " width: 18px;"
        " background-color: #2a2a2a;"
        " border-left: 1px solid #3f3f3f;"
        "}"
        "QAbstractSpinBox::up-button:hover, QAbstractSpinBox::down-button:hover {"
        " background-color: #343434;"
        "}"
        "QAbstractSpinBox::up-button:pressed, QAbstractSpinBox::down-button:pressed {"
        " background-color: #3b3b3b;"
        "}"
        "QAbstractSpinBox::up-arrow, QAbstractSpinBox::down-arrow {"
        " width: 10px; height: 10px;"
        "}"
        "QAbstractSpinBox::up-arrow { image: url(:/images/spin-up-light.svg); }"
        "QAbstractSpinBox::down-arrow { image: url(:/images/spin-down-light.svg); }"
        "QDateEdit::drop-down, QTimeEdit::drop-down, QComboBox::drop-down {"
        " subcontrol-origin: padding; subcontrol-position: right; width: 20px;"
        " border-left: 1px solid #3f3f3f;"
        " background: #2a2a2a;"
        "}"
        "QComboBox::drop-down {"
        " subcontrol-origin: border;"
        " subcontrol-position: top right;"
        " width: 20px;"
        " background-color: #2a2a2a;"
        " border-left: 1px solid #3f3f3f;"
        "}"
        "QComboBox::down-arrow {"
        " width: 10px;"
        " height: 10px;"
        " image: url(:/images/spin-down-light.svg);"
        "}"
        "QComboBox::drop-down:hover {"
        " background-color: #343434;"
        "}"
        "QComboBox::drop-down:pressed {"
        " background-color: #3b3b3b;"
        "}");
}

QString ConsultaFiltrosPanel::labelStyle() const
{
    return QStringLiteral("color: #aaaaaa; font-size: 12px; font-weight: 600;");
}

void ConsultaFiltrosPanel::applyDefaultPeriodRange()
{
    const QDate today = QDate::currentDate();
    QSignalBlocker blkFinal(m_dateFinal);
    QSignalBlocker blkInicial(m_dateInicial);
    QSignalBlocker blkDias(m_spinDias);
    m_dateFinal->setDate(today);
    m_dateInicial->setDate(today.addDays(-15));
    m_spinDias->setValue(15);
    m_periodRangeInitialized = true;
}

// ────────────────────────────────────────────────

static QWidget *makeRowWidget(QWidget *parent, QHBoxLayout **outLayout = nullptr)
{
    auto *w   = new QWidget(parent);
    auto *lay = new QHBoxLayout(w);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(10);
    if (outLayout) *outLayout = lay;
    return w;
}

void ConsultaFiltrosPanel::setupUi()
{
    setStyleSheet(
        "ConsultaFiltrosPanel { background-color: #1b1b1b; border-radius: 8px; }"
        "QCheckBox { color: #f1f1f1; font-size: 13px; spacing: 6px; }"
        "QCheckBox::indicator { width: 14px; height: 14px; border: 1px solid #d8d8d8; border-radius: 3px; background: #2a2a2a; }"
        "QCheckBox::indicator:checked { background: #ffffff; border-color: #ffffff; }"
        "QCheckBox::indicator:unchecked { background: #2a2a2a; border-color: #d8d8d8; }"
        "QPushButton#btnExtras {"
        " background-color: transparent; color: #aaaaaa;"
        " border: none; font-size: 12px; font-weight: 600; text-align: left;"
        " padding: 4px 0;"
        "}"
        "QPushButton#btnExtras:hover { color: #e0e0e0; }"
        "QFrame#extrasFrame {"
        " background-color: #161616; border-radius: 6px;"
        " border: 1px solid #2d2d2d;"
        "}");

    auto *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(12, 10, 12, 10);
    outerLayout->setSpacing(8);

    // ── Standard fields row ──────────────────────
    auto *standardRow = new QHBoxLayout();
    standardRow->setSpacing(8);
    standardRow->setContentsMargins(0, 0, 0, 0);

    auto addField = [&](const QString &placeholder) -> QLineEdit * {
        auto *lbl = new QLabel(placeholder, this);
        lbl->setStyleSheet(labelStyle());
        auto *edit = new QLineEdit(this);
        edit->setPlaceholderText(placeholder);
        edit->setStyleSheet(inputStyle());
        edit->setMinimumHeight(34);
        edit->setMaxLength(64);
        auto *col = new QVBoxLayout();
        col->setSpacing(3);
        col->setContentsMargins(0, 0, 0, 0);
        col->addWidget(lbl);
        col->addWidget(edit);
        standardRow->addLayout(col);
        return edit;
    };

    m_txtMarca    = addField("Marca");
    m_txtPlaca    = addField("Placa");
    m_txtModelo   = addField("Modelo");
    m_txtCondutor = addField("Condutor");
    m_txtId       = addField("ID");
    m_txtMarca->setObjectName("consultationFilterMarca");
    m_txtPlaca->setObjectName("consultationFilterPlaca");
    m_txtModelo->setObjectName("consultationFilterModelo");
    m_txtCondutor->setObjectName("consultationFilterCondutor");
    m_txtId->setObjectName("consultationFilterId");
    m_txtId->setMaximumWidth(80);

    for (auto *edit : {m_txtMarca, m_txtPlaca, m_txtModelo, m_txtCondutor, m_txtId}) {
        edit->installEventFilter(this);
    }

    outerLayout->addLayout(standardRow);

    // ── Extras toggle button ─────────────────────
    m_btnExtras = new QPushButton("\u25b6  Configuracoes extras", this);
    m_btnExtras->setObjectName("btnExtras");
    m_btnExtras->setCursor(Qt::PointingHandCursor);
    outerLayout->addWidget(m_btnExtras);

    // ── Advanced frame (collapsed by default) ────
    m_extrasFrame = new QFrame(this);
    m_extrasFrame->setObjectName("extrasFrame");
    m_extrasFrame->hide();

    auto *extrasLayout = new QVBoxLayout(m_extrasFrame);
    extrasLayout->setContentsMargins(12, 10, 12, 10);
    extrasLayout->setSpacing(10);

    // ── Period row  ──────────────────────────────
    {
        QHBoxLayout *lay = nullptr;
        m_wPeriodoRow = makeRowWidget(m_extrasFrame, &lay);

        m_chkPeriodo = new QCheckBox("Ativar periodo", m_extrasFrame);
        m_chkPeriodo->setObjectName("consultationFilterPeriodo");

        auto *lblIni = new QLabel("De:", m_extrasFrame);
        lblIni->setStyleSheet(labelStyle());
        m_dateInicial = new QDateEdit(m_extrasFrame);
        m_dateInicial->setObjectName("consultationFilterDataInicial");
        m_dateInicial->setCalendarPopup(true);
        m_dateInicial->setButtonSymbols(QAbstractSpinBox::UpDownArrows);
        m_dateInicial->setStyleSheet(inputStyle());
        m_dateInicial->setMinimumHeight(32);
        m_dateInicial->setEnabled(false);

        auto *lblFim = new QLabel("Ate:", m_extrasFrame);
        lblFim->setStyleSheet(labelStyle());
        m_dateFinal = new QDateEdit(m_extrasFrame);
        m_dateFinal->setObjectName("consultationFilterDataFinal");
        m_dateFinal->setCalendarPopup(true);
        m_dateFinal->setButtonSymbols(QAbstractSpinBox::UpDownArrows);
        m_dateFinal->setStyleSheet(inputStyle());
        m_dateFinal->setMinimumHeight(32);
        m_dateFinal->setEnabled(false);

        auto *lblDias = new QLabel("Dias:", m_extrasFrame);
        lblDias->setStyleSheet(labelStyle());
        m_spinDias = new QSpinBox(m_extrasFrame);
        m_spinDias->setObjectName("consultationFilterDiasAtras");
        m_spinDias->setRange(1, 3650);
        m_spinDias->setValue(15);
        m_spinDias->setStyleSheet(inputStyle());
        m_spinDias->setMinimumHeight(32);
        m_spinDias->setMaximumWidth(70);
        m_spinDias->setEnabled(false);

        lay->addWidget(m_chkPeriodo);
        lay->addSpacing(8);
        lay->addWidget(lblIni);
        lay->addWidget(m_dateInicial);
        lay->addWidget(lblFim);
        lay->addWidget(m_dateFinal);
        lay->addWidget(lblDias);
        lay->addWidget(m_spinDias);
        lay->addStretch();

        extrasLayout->addWidget(m_wPeriodoRow);
    }

    // ── Time range row ───────────────────────────
    {
        QHBoxLayout *lay = nullptr;
        m_wHorarioEntradaRow = makeRowWidget(m_extrasFrame, &lay);

        m_chkHorarioEntrada = new QCheckBox("Horario de entrada", m_extrasFrame);
        m_chkHorarioEntrada->setObjectName("consultationFilterHorarioEntrada");

        m_lblHorarioEntradaContext = new QLabel(QStringLiteral("Filtrando hora que o veículo entrou"), m_extrasFrame);
        m_lblHorarioEntradaContext->setObjectName("consultationFilterHorarioEntradaContext");
        m_lblHorarioEntradaContext->setStyleSheet(QStringLiteral("color: #8fc2d6; font-size: 11px; font-weight: 600;"));

        auto *lblHEntradaIni = new QLabel("De:", m_extrasFrame);
        lblHEntradaIni->setStyleSheet(labelStyle());
        m_timeEntradaInicial = new QTimeEdit(m_extrasFrame);
        m_timeEntradaInicial->setObjectName("consultationFilterHoraEntradaInicial");
        m_timeEntradaInicial->setDisplayFormat("HH:mm");
        m_timeEntradaInicial->setButtonSymbols(QAbstractSpinBox::UpDownArrows);
        m_timeEntradaInicial->setStyleSheet(inputStyle());
        m_timeEntradaInicial->setMinimumHeight(32);
        m_timeEntradaInicial->setEnabled(false);

        auto *lblHEntradaFim = new QLabel("Ate:", m_extrasFrame);
        lblHEntradaFim->setStyleSheet(labelStyle());
        m_timeEntradaFinal = new QTimeEdit(m_extrasFrame);
        m_timeEntradaFinal->setObjectName("consultationFilterHoraEntradaFinal");
        m_timeEntradaFinal->setDisplayFormat("HH:mm");
        m_timeEntradaFinal->setTime(QTime(23, 59));
        m_timeEntradaFinal->setButtonSymbols(QAbstractSpinBox::UpDownArrows);
        m_timeEntradaFinal->setStyleSheet(inputStyle());
        m_timeEntradaFinal->setMinimumHeight(32);
        m_timeEntradaFinal->setEnabled(false);

        lay->addWidget(m_chkHorarioEntrada);
        lay->addWidget(m_lblHorarioEntradaContext);
        lay->addSpacing(8);
        lay->addWidget(lblHEntradaIni);
        lay->addWidget(m_timeEntradaInicial);
        lay->addWidget(lblHEntradaFim);
        lay->addWidget(m_timeEntradaFinal);
        lay->addStretch();

        extrasLayout->addWidget(m_wHorarioEntradaRow);
    }

    {
        QHBoxLayout *lay = nullptr;
        m_wHorarioRow = makeRowWidget(m_extrasFrame, &lay);

        m_chkHorario = new QCheckBox("Horario de saida", m_extrasFrame);
        m_chkHorario->setObjectName("consultationFilterHorario");

        m_lblHorarioContext = new QLabel(QStringLiteral("Filtrando hora que o veículo saiu"), m_extrasFrame);
        m_lblHorarioContext->setObjectName("consultationFilterHorarioContext");
        m_lblHorarioContext->setStyleSheet(QStringLiteral("color: #8fc2d6; font-size: 11px; font-weight: 600;"));

        auto *lblHIni = new QLabel("De:", m_extrasFrame);
        lblHIni->setStyleSheet(labelStyle());
        m_timeInicial = new QTimeEdit(m_extrasFrame);
        m_timeInicial->setObjectName("consultationFilterHoraInicial");
        m_timeInicial->setDisplayFormat("HH:mm");
        m_timeInicial->setButtonSymbols(QAbstractSpinBox::UpDownArrows);
        m_timeInicial->setStyleSheet(inputStyle());
        m_timeInicial->setMinimumHeight(32);
        m_timeInicial->setEnabled(false);

        auto *lblHFim = new QLabel("Ate:", m_extrasFrame);
        lblHFim->setStyleSheet(labelStyle());
        m_timeFinal = new QTimeEdit(m_extrasFrame);
        m_timeFinal->setObjectName("consultationFilterHoraFinal");
        m_timeFinal->setDisplayFormat("HH:mm");
        m_timeFinal->setTime(QTime(23, 59));
        m_timeFinal->setButtonSymbols(QAbstractSpinBox::UpDownArrows);
        m_timeFinal->setStyleSheet(inputStyle());
        m_timeFinal->setMinimumHeight(32);
        m_timeFinal->setEnabled(false);

        lay->addWidget(m_chkHorario);
        lay->addWidget(m_lblHorarioContext);
        lay->addSpacing(8);
        lay->addWidget(lblHIni);
        lay->addWidget(m_timeInicial);
        lay->addWidget(lblHFim);
        lay->addWidget(m_timeFinal);
        lay->addStretch();

        extrasLayout->addWidget(m_wHorarioRow);
    }

    // ── Type + Permanência row ───────────────────
    {
        QHBoxLayout *lay = nullptr;
        m_wTipoPermRow = makeRowWidget(m_extrasFrame, &lay);

        auto *lblCondutor = new QLabel("Tipo de condutor:", m_extrasFrame);
        lblCondutor->setStyleSheet(labelStyle());
        m_comboCondutorTipo = new QComboBox(m_extrasFrame);
        m_comboCondutorTipo->setObjectName("consultationFilterCondutorTipo");
        m_comboCondutorTipo->addItems({"(Todos)", "Funcionario", "Responsavel", "Fornecedor"});
        m_comboCondutorTipo->setStyleSheet(inputStyle());
        m_comboCondutorTipo->setMinimumHeight(32);

        auto *lblTipo = new QLabel("Tipo de veiculo:", m_extrasFrame);
        lblTipo->setStyleSheet(labelStyle());
        m_comboTipo = new QComboBox(m_extrasFrame);
        m_comboTipo->setObjectName("consultationFilterTipo");
        m_comboTipo->addItems({"(Todos)", "Moto", "Carro", "Van"});
        m_comboTipo->setStyleSheet(inputStyle());
        m_comboTipo->setMinimumHeight(32);

        m_chkPermanencia = new QCheckBox("Permanencia minima ((horas):(minutos)):", m_extrasFrame);
        m_chkPermanencia->setObjectName("consultationFilterPermanencia");
        m_timePermanencia = new QTimeEdit(m_extrasFrame);
        m_timePermanencia->setObjectName("consultationFilterPermanenciaTempo");
        m_timePermanencia->setDisplayFormat("HH:mm");
        m_timePermanencia->setTime(QTime(0, 30));
        m_timePermanencia->setButtonSymbols(QAbstractSpinBox::UpDownArrows);
        m_timePermanencia->setStyleSheet(inputStyle());
        m_timePermanencia->setMinimumHeight(32);
        m_timePermanencia->setMaximumWidth(96);
        m_timePermanencia->setEnabled(false);

        lay->addWidget(lblCondutor);
        lay->addWidget(m_comboCondutorTipo);
        lay->addSpacing(16);
        lay->addWidget(lblTipo);
        lay->addWidget(m_comboTipo);
        lay->addSpacing(16);
        lay->addWidget(m_chkPermanencia);
        lay->addWidget(m_timePermanencia);
        lay->addStretch();

        extrasLayout->addWidget(m_wTipoPermRow);
    }

    outerLayout->addWidget(m_extrasFrame);

    // Default dates
    applyDefaultPeriodRange();
}

// ────────────────────────────────────────────────

void ConsultaFiltrosPanel::applyTabMode()
{
    switch (m_tabMode) {
    case Entrada:
        // Period uses data_acesso; time is hora_entrada; NO permanence (vehicle hasn't left)
        m_wHorarioRow->setVisible(false); // Hide 'Horario de saida' row for active access
        m_chkPermanencia->setVisible(false);
        m_timePermanencia->setVisible(false);
        break;

    case Saidas:
    case Finalizados:
        // Everything visible -> allows filtering by Entry Time AND Exit Time
        break;
    }
}

// ────────────────────────────────────────────────

void ConsultaFiltrosPanel::setupConnections()
{
    connect(m_btnExtras, &QPushButton::clicked, this, &ConsultaFiltrosPanel::onExtrasToggled);

    connect(m_chkPeriodo, &QCheckBox::toggled, this, &ConsultaFiltrosPanel::onPeriodoToggled);
    connect(m_chkHorario, &QCheckBox::toggled, this, [this](bool on) {
        m_timeInicial->setEnabled(on);
        m_timeFinal->setEnabled(on);
        onImmediateFilterChanged();
    });
    connect(m_chkHorarioEntrada, &QCheckBox::toggled, this, [this](bool on) {
        m_timeEntradaInicial->setEnabled(on);
        m_timeEntradaFinal->setEnabled(on);
        onImmediateFilterChanged();
    });
    connect(m_chkPermanencia, &QCheckBox::toggled, this, [this](bool on) {
        m_timePermanencia->setEnabled(on);
        onImmediateFilterChanged();
    });

    connect(m_spinDias,    QOverload<int>::of(&QSpinBox::valueChanged), this, &ConsultaFiltrosPanel::onDiasAtrasChanged);
    connect(m_dateInicial, &QDateEdit::dateChanged,                     this, &ConsultaFiltrosPanel::onDataInicialChanged);
    connect(m_dateFinal,   &QDateEdit::dateChanged,                     this, &ConsultaFiltrosPanel::onDataFinalChanged);

    connect(m_txtMarca,    &QLineEdit::textChanged, this, &ConsultaFiltrosPanel::onTextFilterChanged);
    connect(m_txtPlaca,    &QLineEdit::textChanged, this, &ConsultaFiltrosPanel::onTextFilterChanged);
    connect(m_txtModelo,   &QLineEdit::textChanged, this, &ConsultaFiltrosPanel::onTextFilterChanged);
    connect(m_txtCondutor, &QLineEdit::textChanged, this, &ConsultaFiltrosPanel::onTextFilterChanged);
    connect(m_txtId,       &QLineEdit::textChanged, this, &ConsultaFiltrosPanel::onTextFilterChanged);

    connect(m_comboCondutorTipo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ConsultaFiltrosPanel::onImmediateFilterChanged);
    connect(m_comboTipo,         QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ConsultaFiltrosPanel::onImmediateFilterChanged);
    connect(m_timePermanencia,   &QTimeEdit::timeChanged, this, &ConsultaFiltrosPanel::onImmediateFilterChanged);
    connect(m_timeInicial,       &QTimeEdit::timeChanged, this, &ConsultaFiltrosPanel::onImmediateFilterChanged);
    connect(m_timeFinal,         &QTimeEdit::timeChanged, this, &ConsultaFiltrosPanel::onImmediateFilterChanged);
    connect(m_timeEntradaInicial,&QTimeEdit::timeChanged, this, &ConsultaFiltrosPanel::onImmediateFilterChanged);
    connect(m_timeEntradaFinal,  &QTimeEdit::timeChanged, this, &ConsultaFiltrosPanel::onImmediateFilterChanged);
}

// ────────────────────────────────────────────────

void ConsultaFiltrosPanel::onExtrasToggled(bool /*checked*/)
{
    m_extrasExpanded = !m_extrasExpanded;
    m_extrasFrame->setVisible(m_extrasExpanded);
    m_btnExtras->setText(m_extrasExpanded
        ? "\u25bc  Configuracoes extras"
        : "\u25b6  Configuracoes extras");
}

void ConsultaFiltrosPanel::onPeriodoToggled(bool enabled)
{
    m_dateInicial->setEnabled(enabled);
    m_dateFinal->setEnabled(enabled);
    m_spinDias->setEnabled(enabled);

    if (enabled && !m_periodRangeInitialized) {
        applyDefaultPeriodRange();
    }

    onImmediateFilterChanged();
}

void ConsultaFiltrosPanel::onDiasAtrasChanged(int days)
{
    const QDate currentEndDate = m_dateFinal->date().isValid()
        ? m_dateFinal->date()
        : QDate::currentDate();
    QSignalBlocker blkFinal(m_dateFinal);
    QSignalBlocker blkInicial(m_dateInicial);
    m_dateFinal->setDate(currentEndDate);
    m_dateInicial->setDate(currentEndDate.addDays(-days));
    m_periodRangeInitialized = true;
    onImmediateFilterChanged();
}

void ConsultaFiltrosPanel::onDataInicialChanged(const QDate &date)
{
    const QDate fim = m_dateFinal->date();
    if (date.isValid() && fim.isValid()) {
        QSignalBlocker blkDias(m_spinDias);
        m_spinDias->setValue(date.daysTo(fim));
    }
    m_periodRangeInitialized = true;
    onImmediateFilterChanged();
}

void ConsultaFiltrosPanel::onDataFinalChanged(const QDate &date)
{
    const QDate ini = m_dateInicial->date();
    if (date.isValid() && ini.isValid()) {
        QSignalBlocker blkDias(m_spinDias);
        m_spinDias->setValue(ini.daysTo(date));
    }
    m_periodRangeInitialized = true;
    onImmediateFilterChanged();
}

void ConsultaFiltrosPanel::onTextFilterChanged()
{
    m_textFilterDebounceTimer.start();
}

void ConsultaFiltrosPanel::onImmediateFilterChanged()
{
    if (m_textFilterDebounceTimer.isActive()) {
        m_textFilterDebounceTimer.stop();
    }
    emitFiltersIfChanged();
}

void ConsultaFiltrosPanel::emitFiltersIfChanged()
{
    const AcessosConsultaFilters filters = currentFilters();
    if (m_hasLastEmittedFilters && filters == m_lastEmittedFilters) {
        return;
    }

    m_lastEmittedFilters = filters;
    m_hasLastEmittedFilters = true;
    emit filtersChanged();
}

// ────────────────────────────────────────────────

AcessosConsultaFilters ConsultaFiltrosPanel::currentFilters() const
{
    AcessosConsultaFilters f;

    f.marca    = m_txtMarca->text();
    f.placa    = m_txtPlaca->text();
    f.modelo   = m_txtModelo->text();
    f.condutor = m_txtCondutor->text();
    f.idText   = m_txtId->text();

    f.periodoAtivo = m_chkPeriodo->isChecked();
    if (f.periodoAtivo) {
        f.dataInicial = m_dateInicial->date();
        f.dataFinal   = m_dateFinal->date();
    }

    f.horarioAtivo = m_chkHorario->isChecked();
    if (f.horarioAtivo) {
        f.horaInicial = m_timeInicial->time();
        f.horaFinal   = m_timeFinal->time();
    }

    f.horarioEntradaAtivo = m_chkHorarioEntrada->isChecked();
    if (f.horarioEntradaAtivo) {
        f.horaEntradaInicial = m_timeEntradaInicial->time();
        f.horaEntradaFinal   = m_timeEntradaFinal->time();
    }

    // Permanence only available for Saidas / Finalizados
    if (m_tabMode != Entrada) {
        f.permanenciaAtiva = m_chkPermanencia->isChecked();
        if (f.permanenciaAtiva) {
            f.permanenciaMinutos = m_timePermanencia->time().hour() * 60 + m_timePermanencia->time().minute();
        }
    }

    // condutorTipo: index 0 = All
    f.condutorTipo = m_comboCondutorTipo->currentIndex() > 0
        ? m_comboCondutorTipo->currentText()
        : QString();

    // Vehicle type: index 0 = All
    f.veiculoTipo = m_comboTipo->currentIndex() > 0
        ? m_comboTipo->currentText()
        : QString();

    return f;
}

void ConsultaFiltrosPanel::resetFilters()
{
    QSignalBlocker b1(m_txtMarca), b2(m_txtPlaca), b3(m_txtModelo),
                   b4(m_txtCondutor), b5(m_txtId);
    m_txtMarca->clear();
    m_txtPlaca->clear();
    m_txtModelo->clear();
    m_txtCondutor->clear();
    m_txtId->clear();

    QSignalBlocker bChk(m_chkPeriodo);
    m_chkPeriodo->setChecked(false);
    onPeriodoToggled(false);
    applyDefaultPeriodRange();

    QSignalBlocker bHor(m_chkHorario);
    m_chkHorario->setChecked(false);
    m_timeInicial->setEnabled(false);
    m_timeFinal->setEnabled(false);

    QSignalBlocker bHorEntrada(m_chkHorarioEntrada);
    m_chkHorarioEntrada->setChecked(false);
    m_timeEntradaInicial->setEnabled(false);
    m_timeEntradaFinal->setEnabled(false);

    if (m_tabMode != Entrada) {
        QSignalBlocker bPerm(m_chkPermanencia);
        m_chkPermanencia->setChecked(false);
        m_timePermanencia->setEnabled(false);
        QSignalBlocker bPermTime(m_timePermanencia);
        m_timePermanencia->setTime(QTime(0, 30));
    }

    QSignalBlocker bCombo(m_comboTipo);
    m_comboTipo->setCurrentIndex(0);

    QSignalBlocker bComboCondutor(m_comboCondutorTipo);
    m_comboCondutorTipo->setCurrentIndex(0);

    if (m_textFilterDebounceTimer.isActive()) {
        m_textFilterDebounceTimer.stop();
    }
    emitFiltersIfChanged();
}
