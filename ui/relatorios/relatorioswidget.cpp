#include "relatorioswidget.h"

#include "../../services/relatoriosservice.h"
#include "../../services/useractivitylogger.h"

#include <QDate>
#include <QCoreApplication>
#include <QHBoxLayout>
#include <QAbstractSpinBox>
#include <QColor>
#include <QLineEdit>
#include <QLocale>
#include <QQmlContext>
#include <QQmlEngine>
#include <QSignalBlocker>
#include <QThread>
#include <QUrl>
#include <QVBoxLayout>

#include <memory>
#include <utility>

namespace {

QString capitalizedMonthName(int month)
{
    static const QLocale locale(QLocale::Portuguese, QLocale::Brazil);
    QString monthName = locale.standaloneMonthName(month, QLocale::LongFormat);
    if (!monthName.isEmpty()) {
        monthName[0] = monthName[0].toUpper();
    }
    return monthName;
}

QString compactMonthLabel(int month)
{
    return capitalizedMonthName(month);
}

QString semesterLabel(int semester)
{
    return semester == 2 ? QStringLiteral("2o Semestre") : QStringLiteral("1o Semestre");
}

QString dateLabel(const QDate &date)
{
    return date.isValid() ? date.toString("dd/MM/yyyy") : QStringLiteral("--/--/----");
}

QString modeLabel(RelatoriosRecorteModo mode)
{
    switch (mode) {
    case RelatoriosRecorteModo::MesReferencia:
        return "Mes de referencia";
    case RelatoriosRecorteModo::Semestre:
        return "Semestre";
    case RelatoriosRecorteModo::QuantidadeMeses:
        return "Quantidade de meses";
    case RelatoriosRecorteModo::PicoHorario:
        return "Pico de horario";
    case RelatoriosRecorteModo::DataEspecifica:
        return "Data";
    case RelatoriosRecorteModo::RangeDias:
        return "Busca por dias";
    }

    return "Mes de referencia";
}

QString statusLabel(RelatoriosStatusFiltro status)
{
    switch (status) {
    case RelatoriosStatusFiltro::Entrou:
        return QStringLiteral("Entrou");
    case RelatoriosStatusFiltro::Saiu:
        return QStringLiteral("Saiu");
    case RelatoriosStatusFiltro::Todos:
        return QStringLiteral("Todos");
    }

    return QStringLiteral("Todos");
}

} // namespace

namespace {

void ensureUiThread(const char *where)
{
    Q_ASSERT_X(QCoreApplication::instance() != nullptr, where, "QApplication must exist before refresh");
    Q_ASSERT_X(QThread::currentThread() == QCoreApplication::instance()->thread(),
               where,
               "UI refresh must stay on the UI thread");
}

} // namespace

RelatoriosWidget::RelatoriosWidget(QWidget *parent)
    : RelatoriosWidget(std::make_shared<RelatoriosService>(), parent)
{
}

RelatoriosWidget::RelatoriosWidget(std::shared_ptr<RelatoriosService> relatoriosService, QWidget *parent)
    : QWidget(parent)
    , m_filters(RelatoriosFiltros::createDefault())
    , m_snapshotProvider([relatoriosService](const RelatoriosFiltros &filtros) {
          return relatoriosService->loadSnapshot(filtros);
      })
    , m_relatoriosService(std::move(relatoriosService))
{
    Q_ASSERT(m_relatoriosService);
    setupUi();
    setupConnections();
    applyFilterStateToUi();
    UserActivityLogger::logEvent(7, 101, 201, QStringLiteral("tela_relatorios_aberta"));
}

RelatoriosWidget::RelatoriosWidget(SnapshotProvider snapshotProvider, QWidget *parent)
    : QWidget(parent)
    , m_filters(RelatoriosFiltros::createDefault())
    , m_snapshotProvider(snapshotProvider ? std::move(snapshotProvider) : SnapshotProvider())
{
    setupUi();
    setupConnections();
    applyFilterStateToUi();
    UserActivityLogger::logEvent(7, 101, 201, QStringLiteral("tela_relatorios_aberta"));
}

RelatoriosFiltros RelatoriosWidget::currentFilters() const
{
    return m_filters;
}

void RelatoriosWidget::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(18, 18, 18, 18);
    mainLayout->setSpacing(12);

    setStyleSheet(
        "RelatoriosWidget, QWidget { background-color: #111416; color: #eef1f3; }"
        "QFrame#reportHeaderFrame, QFrame[reportCard='true'] {"
        " background-color: #171c1f;"
        " border: 1px solid #314048;"
        " border-radius: 8px;"
        "}"
        "QFrame#reportFutureConfigFrame {"
        " background-color: #12181b;"
        " border: 1px dashed #314048;"
        " border-radius: 8px;"
        "}"
        "QLabel#reportSectionTitle {"
        " color: #f5f8fa;"
        " font-size: 15px;"
        " font-weight: 700;"
        "}"
        "QLabel#reportSearchTitle { color: #f5f8fa; font-size: 18px; font-weight: 800; }"
        "QLabel#reportSearchSubtitle { color: #8fc2d6; font-size: 12px; }"
        "QLabel#reportHintLabel, QLabel#reportActiveFilterLabel { color: #a7b6bf; font-size: 12px; }"
        "QComboBox, QSpinBox, QDateEdit, QTimeEdit {"
        " min-height: 34px;"
        " padding: 4px 10px;"
        " border-radius: 7px;"
        " border: 1px solid #41545f;"
        " background-color: #0f1417;"
        " color: #eef1f3;"
        " selection-background-color: #34515f;"
        "}"
        "QAbstractSpinBox::up-button, QAbstractSpinBox::down-button {"
        " width: 26px;"
        " background-color: #21313a;"
        "}"
        "QAbstractSpinBox::up-button:hover, QAbstractSpinBox::down-button:hover {"
        " background-color: #2e444f;"
        "}"
        "QAbstractSpinBox::up-button:pressed, QAbstractSpinBox::down-button:pressed {"
        " background-color: #39535f;"
        "}"
        "QAbstractSpinBox::up-arrow, QAbstractSpinBox::down-arrow {"
        " width: 10px;"
        " height: 10px;"
        " image: url(:/images/spin-up-light.svg);"
        "}"
        "QAbstractSpinBox::down-arrow {"
        " image: url(:/images/spin-down-light.svg);"
        "}"
        "QDateEdit[reportPreview='true'] {"
        " background-color: transparent;"
        " border: 1px solid #41545f;"
        " color: #8fc2d6;"
        " padding-right: 10px;"
        "}"
        "QDateEdit[reportPreview='true']::drop-down {"
        " width: 0px;"
        " border: none;"
        " background: transparent;"
        "}"
        "QDateEdit[reportPreview='true']:disabled {"
        " background-color: transparent;"
        " color: #6f7d85;"
        "}"
        "QFrame[reportCard='true'] {"
        " border-style: solid;"
        "}"
        "QFrame[metricCard='true'], QFrame[chartCard='true'] {"
        " background-color: #12181b;"
        " border: 1px solid #38505c;"
        " border-radius: 8px;"
        "}"
        "QLabel[metricValue='true'] {"
        " color: #f5f8fa;"
        " font-size: 30px;"
        " font-weight: 800;"
        "}"
        "QLabel#reportMetricCaption {"
        " color: #8fc2d6;"
        " font-size: 12px;"
        "}"
        "QPushButton {"
        " background-color: #22313a;"
        " color: #f2f5f7;"
        " border: 1px solid #405661;"
        " border-radius: 8px;"
        "}");

    m_topBar = new TopBarDesign(this);
    m_topBar->btnVoltar()->setObjectName("relatoriosVoltarButton");
    mainLayout->addWidget(m_topBar);

    auto *contentLayout = new QHBoxLayout();
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(12);

    auto *dashboardFrame = new QFrame(this);
    dashboardFrame->setObjectName("reportSummaryPlaceholder");
    dashboardFrame->setProperty("reportCard", true);
    dashboardFrame->setMinimumHeight(680);
    auto *dashboardLayout = new QVBoxLayout(dashboardFrame);
    dashboardLayout->setContentsMargins(0, 0, 0, 0);
    dashboardLayout->setSpacing(0);

    if (m_relatoriosService) {
        m_dashboardModel = new RelatoriosDashboardModel(m_relatoriosService, this);
    } else {
        m_dashboardModel = new RelatoriosDashboardModel(m_snapshotProvider, RelatoriosDashboardModel::ModelosProvider(), this);
    }
    m_dashboardView = new QQuickWidget(dashboardFrame);
    m_dashboardView->setObjectName("reportDashboardView");
    m_dashboardView->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_dashboardView->setClearColor(QColor(QStringLiteral("#101518")));
    m_dashboardView->rootContext()->setContextProperty("dashboardModel", m_dashboardModel);
    m_dashboardView->engine()->addImportPath(QStringLiteral("qrc:/qml/relatorios/"));
    m_dashboardView->setSource(QUrl(QStringLiteral("qrc:/qml/relatorios/ReportDashboard.qml")));
    dashboardLayout->addWidget(m_dashboardView, 1);

    auto *headerFrame = new QFrame(this);
    headerFrame->setObjectName("reportHeaderFrame");
    headerFrame->setFixedWidth(310);
    auto *headerLayout = new QVBoxLayout(headerFrame);
    headerLayout->setContentsMargins(14, 14, 14, 14);
    headerLayout->setSpacing(10);

    auto *searchTitle = new QLabel("Pesquisa", headerFrame);
    searchTitle->setObjectName("reportSearchTitle");
    auto *searchSubtitle = new QLabel("Recorte aplicado aos cards, tabela e graficos.", headerFrame);
    searchSubtitle->setObjectName("reportSearchSubtitle");
    searchSubtitle->setWordWrap(true);
    headerLayout->addWidget(searchTitle);
    headerLayout->addWidget(searchSubtitle);

    auto *modeTitle = new QLabel("Tipo de pesquisa", headerFrame);
    modeTitle->setObjectName("reportSectionTitle");
    m_modeSelector = new QComboBox(headerFrame);
    m_modeSelector->setObjectName("reportFilterMode");
    m_modeSelector->addItem("Mes de referencia", static_cast<int>(RelatoriosRecorteModo::MesReferencia));
    m_modeSelector->addItem("Semestre", static_cast<int>(RelatoriosRecorteModo::Semestre));
    m_modeSelector->addItem("Quantidade de meses", static_cast<int>(RelatoriosRecorteModo::QuantidadeMeses));
    m_modeSelector->addItem("Pico de horario", static_cast<int>(RelatoriosRecorteModo::PicoHorario));
    m_modeSelector->addItem("Data", static_cast<int>(RelatoriosRecorteModo::DataEspecifica));
    m_modeSelector->addItem("Quantidade por dias", static_cast<int>(RelatoriosRecorteModo::RangeDias));
    headerLayout->addWidget(modeTitle);
    headerLayout->addWidget(m_modeSelector);

    auto *statusTitle = new QLabel("Status", headerFrame);
    statusTitle->setObjectName("reportSectionTitle");
    m_statusSelector = new QComboBox(headerFrame);
    m_statusSelector->setObjectName("reportStatusSelector");
    m_statusSelector->addItem("Todos", static_cast<int>(RelatoriosStatusFiltro::Todos));
    m_statusSelector->addItem("Entrou", static_cast<int>(RelatoriosStatusFiltro::Entrou));
    m_statusSelector->addItem("Saiu", static_cast<int>(RelatoriosStatusFiltro::Saiu));
    headerLayout->addWidget(statusTitle);
    headerLayout->addWidget(m_statusSelector);

    m_modeStack = new QStackedWidget(headerFrame);
    m_modeStack->setObjectName("reportModeStack");

    auto *referencePage = new QWidget(m_modeStack);
    auto *referenceLayout = new QVBoxLayout(referencePage);
    referenceLayout->setContentsMargins(0, 0, 0, 0);
    referenceLayout->setSpacing(6);
    auto *monthLabel = new QLabel("Mes selecionado", referencePage);
    monthLabel->setObjectName("reportSectionTitle");
    m_monthSelector = new QComboBox(referencePage);
    m_monthSelector->setObjectName("reportMonthSelector");
    populateMonthSelector(m_monthSelector);
    auto *yearLabel = new QLabel("Ano", referencePage);
    yearLabel->setObjectName("reportSectionTitle");
    m_yearSpin = new QSpinBox(referencePage);
    m_yearSpin->setObjectName("reportYearSpin");
    m_yearSpin->setRange(2020, 2100);
    referenceLayout->addWidget(monthLabel);
    referenceLayout->addWidget(m_monthSelector);
    referenceLayout->addWidget(yearLabel);
    referenceLayout->addWidget(m_yearSpin);
    m_modeStack->addWidget(referencePage);

    auto *semesterPage = new QWidget(m_modeStack);
    auto *semesterLayout = new QVBoxLayout(semesterPage);
    semesterLayout->setContentsMargins(0, 0, 0, 0);
    semesterLayout->setSpacing(6);
    auto *semesterLabel = new QLabel("Semestre", semesterPage);
    semesterLabel->setObjectName("reportSectionTitle");
    m_semesterSelector = new QComboBox(semesterPage);
    m_semesterSelector->setObjectName("reportSemesterSelector");
    m_semesterSelector->addItem("1o semestre", 1);
    m_semesterSelector->addItem("2o semestre", 2);
    auto *semesterYearLabel = new QLabel("Ano", semesterPage);
    semesterYearLabel->setObjectName("reportSectionTitle");
    m_semesterYearSpin = new QSpinBox(semesterPage);
    m_semesterYearSpin->setObjectName("reportSemesterYearSpin");
    m_semesterYearSpin->setRange(2020, 2100);
    semesterLayout->addWidget(semesterLabel);
    semesterLayout->addWidget(m_semesterSelector);
    semesterLayout->addWidget(semesterYearLabel);
    semesterLayout->addWidget(m_semesterYearSpin);
    m_modeStack->addWidget(semesterPage);

    auto *monthRangePage = new QWidget(m_modeStack);
    auto *monthRangeLayout = new QVBoxLayout(monthRangePage);
    monthRangeLayout->setContentsMargins(0, 0, 0, 0);
    monthRangeLayout->setSpacing(6);
    auto *monthRangeLabel = new QLabel("De", monthRangePage);
    monthRangeLabel->setObjectName("reportSectionTitle");
    m_monthRangeStartSelector = new QComboBox(monthRangePage);
    m_monthRangeStartSelector->setObjectName("reportMonthRangeStart");
    populateMonthSelector(m_monthRangeStartSelector);
    auto *monthRangeToLabel = new QLabel("a", monthRangePage);
    monthRangeToLabel->setObjectName("reportSectionTitle");
    m_monthRangeEndSelector = new QComboBox(monthRangePage);
    m_monthRangeEndSelector->setObjectName("reportMonthRangeEnd");
    populateMonthSelector(m_monthRangeEndSelector);
    auto *monthRangeYearLabel = new QLabel("Ano", monthRangePage);
    monthRangeYearLabel->setObjectName("reportSectionTitle");
    m_monthRangeYearSpin = new QSpinBox(monthRangePage);
    m_monthRangeYearSpin->setObjectName("reportMonthRangeYearSpin");
    m_monthRangeYearSpin->setRange(2020, 2100);
    monthRangeLayout->addWidget(monthRangeLabel);
    monthRangeLayout->addWidget(m_monthRangeStartSelector);
    monthRangeLayout->addWidget(monthRangeToLabel);
    monthRangeLayout->addWidget(m_monthRangeEndSelector);
    monthRangeLayout->addWidget(monthRangeYearLabel);
    monthRangeLayout->addWidget(m_monthRangeYearSpin);
    m_modeStack->addWidget(monthRangePage);

    auto *timePage = new QWidget(m_modeStack);
    auto *timeLayout = new QVBoxLayout(timePage);
    timeLayout->setContentsMargins(0, 0, 0, 0);
    timeLayout->setSpacing(6);
    auto *timeDateLabel = new QLabel("Data", timePage);
    timeDateLabel->setObjectName("reportSectionTitle");
    m_picoDateEdit = new QDateEdit(timePage);
    m_picoDateEdit->setObjectName("reportPicoDate");
    m_picoDateEdit->setCalendarPopup(true);
    m_picoDateEdit->setDisplayFormat("dd/MM/yyyy");
    auto *timeStartLabel = new QLabel("Inicio", timePage);
    timeStartLabel->setObjectName("reportSectionTitle");
    m_timeStartEdit = new QTimeEdit(timePage);
    m_timeStartEdit->setObjectName("reportTimeStart");
    m_timeStartEdit->setDisplayFormat("HH:mm");
    auto *timeEndLabel = new QLabel("Fim", timePage);
    timeEndLabel->setObjectName("reportSectionTitle");
    m_timeEndEdit = new QTimeEdit(timePage);
    m_timeEndEdit->setObjectName("reportTimeEnd");
    m_timeEndEdit->setDisplayFormat("HH:mm");
    timeLayout->addWidget(timeDateLabel);
    timeLayout->addWidget(m_picoDateEdit);
    timeLayout->addWidget(timeStartLabel);
    timeLayout->addWidget(m_timeStartEdit);
    timeLayout->addWidget(timeEndLabel);
    timeLayout->addWidget(m_timeEndEdit);
    m_modeStack->addWidget(timePage);

    auto *specificDatePage = new QWidget(m_modeStack);
    auto *specificDateLayout = new QVBoxLayout(specificDatePage);
    specificDateLayout->setContentsMargins(0, 0, 0, 0);
    specificDateLayout->setSpacing(6);
    auto *specificDateLabel = new QLabel("Data", specificDatePage);
    specificDateLabel->setObjectName("reportSectionTitle");
    m_specificDateEdit = new QDateEdit(specificDatePage);
    m_specificDateEdit->setObjectName("reportSpecificDate");
    m_specificDateEdit->setCalendarPopup(true);
    m_specificDateEdit->setDisplayFormat("dd/MM/yyyy");
    specificDateLayout->addWidget(specificDateLabel);
    specificDateLayout->addWidget(m_specificDateEdit);
    m_modeStack->addWidget(specificDatePage);

    auto *rangePage = new QWidget(m_modeStack);
    auto *rangeOuterLayout = new QVBoxLayout(rangePage);
    rangeOuterLayout->setContentsMargins(0, 0, 0, 0);
    rangeOuterLayout->setSpacing(0);

    m_rangeCardFrame = new QFrame(rangePage);
    m_rangeCardFrame->setObjectName("reportRangeCardFrame");
    m_rangeCardFrame->setProperty("reportCard", true);
    auto *rangeLayout = new QVBoxLayout(m_rangeCardFrame);
    rangeLayout->setContentsMargins(10, 10, 10, 10);
    rangeLayout->setSpacing(6);

    auto *rangeStartLabel = new QLabel("Data inicial", m_rangeCardFrame);
    rangeStartLabel->setObjectName("reportSectionTitle");
    m_rangeStartEdit = new QDateEdit(m_rangeCardFrame);
    m_rangeStartEdit->setObjectName("reportRangeStart");
    m_rangeStartEdit->setCalendarPopup(true);
    m_rangeStartEdit->setDisplayFormat("dd/MM/yyyy");
    m_rangeStartEdit->setMinimumWidth(132);

    auto *rangeDaysLabel = new QLabel("Dias", m_rangeCardFrame);
    rangeDaysLabel->setObjectName("reportSectionTitle");
    m_rangeDaysSpin = new QSpinBox(m_rangeCardFrame);
    m_rangeDaysSpin->setObjectName("reportRangeDaysSpin");
    m_rangeDaysSpin->setRange(1, 3650);
    m_rangeDaysSpin->setMinimumWidth(110);
    m_rangeDaysSpin->setButtonSymbols(QAbstractSpinBox::UpDownArrows);
    m_rangeDaysSpin->setAlignment(Qt::AlignCenter);
    m_rangeDaysSpin->setKeyboardTracking(false);
    if (auto *rangeDaysEditor = m_rangeDaysSpin->findChild<QLineEdit *>()) {
        rangeDaysEditor->setReadOnly(true);
    }

    m_rangePreviewFrame = new QWidget(m_rangeCardFrame);
    m_rangePreviewFrame->setObjectName("reportRangePreviewFrame");
    auto *previewLayout = new QHBoxLayout(m_rangePreviewFrame);
    previewLayout->setContentsMargins(0, 0, 0, 0);
    previewLayout->setSpacing(6);
    auto *rangePreviewLabel = new QLabel("Previsto", m_rangePreviewFrame);
    rangePreviewLabel->setObjectName("reportSectionTitle");
    m_rangePreviewEdit = new QDateEdit(m_rangePreviewFrame);
    m_rangePreviewEdit->setObjectName("reportRangePreview");
    m_rangePreviewEdit->setProperty("reportPreview", true);
    m_rangePreviewEdit->setCalendarPopup(false);
    m_rangePreviewEdit->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_rangePreviewEdit->setDisplayFormat("dd/MM/yyyy");
    m_rangePreviewEdit->setMinimumWidth(132);
    m_rangePreviewEdit->setReadOnly(true);
    previewLayout->addWidget(rangePreviewLabel);
    previewLayout->addWidget(m_rangePreviewEdit, 1);

    m_rangeExplicitToggle = new QCheckBox("Usar intervalo fixo", m_rangeCardFrame);
    m_rangeExplicitToggle->setObjectName("reportRangeExplicitToggle");

    m_rangeFixedFrame = new QFrame(m_rangeCardFrame);
    m_rangeFixedFrame->setObjectName("reportRangeFixedFrame");
    m_rangeFixedFrame->setProperty("reportCard", true);
    auto *fixedLayout = new QVBoxLayout(m_rangeFixedFrame);
    fixedLayout->setContentsMargins(10, 10, 10, 10);
    fixedLayout->setSpacing(6);
    auto *fixedLabel = new QLabel("Intervalo fixo", m_rangeFixedFrame);
    fixedLabel->setObjectName("reportSectionTitle");
    m_rangeEndEdit = new QDateEdit(m_rangeFixedFrame);
    m_rangeEndEdit->setObjectName("reportRangeEnd");
    m_rangeEndEdit->setCalendarPopup(true);
    m_rangeEndEdit->setDisplayFormat("dd/MM/yyyy");
    m_rangeEndEdit->setMinimumWidth(132);
    fixedLayout->addWidget(fixedLabel);
    fixedLayout->addWidget(m_rangeEndEdit);
    m_rangeFixedFrame->hide();

    rangeLayout->addWidget(rangeStartLabel);
    rangeLayout->addWidget(m_rangeStartEdit);
    rangeLayout->addWidget(rangeDaysLabel);
    rangeLayout->addWidget(m_rangeDaysSpin);
    rangeLayout->addWidget(m_rangePreviewFrame);
    rangeLayout->addWidget(m_rangeExplicitToggle);
    rangeLayout->addWidget(m_rangeFixedFrame);
    rangeOuterLayout->addWidget(m_rangeCardFrame);
    m_modeStack->addWidget(rangePage);

    headerLayout->addWidget(m_modeStack);

    m_activeFilterLabel = new QLabel(headerFrame);
    m_activeFilterLabel->setObjectName("reportActiveFilterLabel");
    m_activeFilterLabel->setWordWrap(true);
    headerLayout->addWidget(m_activeFilterLabel);
    headerLayout->addStretch(1);

    auto *futureConfigFrame = new QFrame(this);
    futureConfigFrame->setObjectName("reportFutureConfigFrame");
    futureConfigFrame->setFixedWidth(310);
    futureConfigFrame->setMinimumHeight(84);

    auto *rightMenu = new QVBoxLayout();
    rightMenu->setContentsMargins(0, 0, 0, 0);
    rightMenu->setSpacing(10);
    rightMenu->addWidget(headerFrame);
    rightMenu->addWidget(futureConfigFrame);
    rightMenu->addStretch(1);

    contentLayout->addWidget(dashboardFrame, 1);
    contentLayout->addLayout(rightMenu);
    mainLayout->addLayout(contentLayout, 1);
}

void RelatoriosWidget::setupConnections()
{
    connect(m_topBar->btnVoltar(), &QPushButton::clicked, this, [this]() {
        UserActivityLogger::logEvent(7, 109, 202, QStringLiteral("voltar_inicio"));
        if (onVoltarClicked) {
            onVoltarClicked();
        }
    });

    connect(m_monthSelector, &QComboBox::currentIndexChanged, this, [this](int index) {
        m_filters.mesReferencia = index + 1;
        UserActivityLogger::logEvent(7, 116, 214, QStringLiteral("mes_referencia=%1").arg(index + 1));
        refreshReportData();
    });

    connect(m_yearSpin, qOverload<int>(&QSpinBox::valueChanged), this, [this](int year) {
        m_filters.anoReferencia = year;
        UserActivityLogger::logEvent(7, 116, 214, QStringLiteral("ano_referencia=%1").arg(year));
        refreshReportData();
    });

    connect(m_semesterSelector, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int index) {
        m_filters.semestre = m_semesterSelector->itemData(index).toInt();
        UserActivityLogger::logEvent(7, 116, 214, QStringLiteral("semestre=%1").arg(m_filters.semestre));
        refreshReportData();
    });

    connect(m_semesterYearSpin, qOverload<int>(&QSpinBox::valueChanged), this, [this](int year) {
        m_filters.anoReferencia = year;
        refreshReportData();
    });

    connect(m_monthRangeStartSelector, &QComboBox::currentIndexChanged, this, [this](int index) {
        m_filters.mesInicial = index + 1;
        if (m_filters.mesFinal < m_filters.mesInicial) {
            m_filters.mesFinal = m_filters.mesInicial;
            QSignalBlocker block(m_monthRangeEndSelector);
            m_monthRangeEndSelector->setCurrentIndex(index);
        }
        refreshReportData();
    });

    connect(m_monthRangeEndSelector, &QComboBox::currentIndexChanged, this, [this](int index) {
        m_filters.mesFinal = index + 1;
        if (m_filters.mesFinal < m_filters.mesInicial) {
            m_filters.mesInicial = m_filters.mesFinal;
            QSignalBlocker block(m_monthRangeStartSelector);
            m_monthRangeStartSelector->setCurrentIndex(index);
        }
        refreshReportData();
    });

    connect(m_monthRangeYearSpin, qOverload<int>(&QSpinBox::valueChanged), this, [this](int year) {
        m_filters.anoReferencia = year;
        refreshReportData();
    });

    connect(m_picoDateEdit, &QDateEdit::dateChanged, this, [this](const QDate &date) {
        m_filters.dataPicoHorario = date;
        refreshReportData();
    });

    connect(m_timeStartEdit, &QTimeEdit::timeChanged, this, [this](const QTime &time) {
        m_filters.horaInicial = time;
        refreshReportData();
    });

    connect(m_timeEndEdit, &QTimeEdit::timeChanged, this, [this](const QTime &time) {
        m_filters.horaFinal = time;
        refreshReportData();
    });

    connect(m_specificDateEdit, &QDateEdit::dateChanged, this, [this](const QDate &date) {
        m_filters.dataEspecifica = date;
        refreshReportData();
    });

    connect(m_rangeStartEdit, &QDateEdit::dateChanged, this, [this](const QDate &date) {
        m_filters.dataInicial = date;
        if (!m_filters.intervaloDiasExplicito) {
            m_filters.dataFinal = date.addDays(m_filters.rangeDias);
        } else if (m_filters.dataFinal < m_filters.dataInicial) {
            m_filters.dataFinal = m_filters.dataInicial;
            QSignalBlocker block(m_rangeEndEdit);
            m_rangeEndEdit->setDate(m_filters.dataFinal);
        }
        QSignalBlocker previewBlock(m_rangePreviewEdit);
        m_rangePreviewEdit->setDate(m_filters.dataFinal);
        refreshReportData();
    });

    connect(m_rangeDaysSpin, qOverload<int>(&QSpinBox::valueChanged), this, [this](int days) {
        m_filters.rangeDias = days;
        if (!m_filters.intervaloDiasExplicito) {
            m_filters.dataFinal = m_filters.dataInicial.addDays(days);
            QSignalBlocker previewBlock(m_rangePreviewEdit);
            m_rangePreviewEdit->setDate(m_filters.dataFinal);
        }
        refreshReportData();
    });

    connect(m_rangeExplicitToggle, &QCheckBox::toggled, this, [this](bool checked) {
        m_filters.intervaloDiasExplicito = checked;
        m_rangeDaysSpin->setEnabled(!checked);
        if (auto *rangeDaysEditor = m_rangeDaysSpin->findChild<QLineEdit *>()) {
            rangeDaysEditor->setReadOnly(true);
        }
        m_rangePreviewFrame->setVisible(!checked);
        m_rangeFixedFrame->setVisible(checked);
        if (checked) {
            m_filters.dataFinal = m_rangeEndEdit->date();
        } else {
            m_filters.dataFinal = m_filters.dataInicial.addDays(m_filters.rangeDias);
            QSignalBlocker previewBlock(m_rangePreviewEdit);
            m_rangePreviewEdit->setDate(m_filters.dataFinal);
        }
        refreshReportData();
    });

    connect(m_rangeEndEdit, &QDateEdit::dateChanged, this, [this](const QDate &date) {
        m_filters.dataFinal = date;
        if (m_filters.dataFinal < m_filters.dataInicial) {
            m_filters.dataInicial = m_filters.dataFinal;
            QSignalBlocker block(m_rangeStartEdit);
            m_rangeStartEdit->setDate(m_filters.dataInicial);
        }
        if (m_filters.intervaloDiasExplicito) {
            const int days = qMax(1, m_filters.dataInicial.daysTo(m_filters.dataFinal));
            m_filters.rangeDias = days;
            QSignalBlocker daysBlock(m_rangeDaysSpin);
            m_rangeDaysSpin->setValue(days);
        }
        refreshReportData();
    });

    connect(m_modeSelector, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int index) {
        m_filters.modo = static_cast<RelatoriosRecorteModo>(m_modeSelector->itemData(index).toInt());
        m_modeStack->setCurrentIndex(index);
        UserActivityLogger::logEvent(7, 116, 214, QStringLiteral("modo=%1").arg(index));
        refreshReportData();
    });

    connect(m_statusSelector, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int index) {
        m_filters.status = static_cast<RelatoriosStatusFiltro>(m_statusSelector->itemData(index).toInt());
        UserActivityLogger::logEvent(7, 116, 214, QStringLiteral("status=%1").arg(index));
        refreshReportData();
    });
}

void RelatoriosWidget::populateMonthSelector(QComboBox *combo) const
{
    if (!combo) {
        return;
    }

    for (int month = 1; month <= 12; ++month) {
        combo->addItem(capitalizedMonthName(month), month);
    }
}

void RelatoriosWidget::applyFilterStateToUi()
{
    [[maybe_unused]] const QSignalBlocker monthBlocker(m_monthSelector);
    [[maybe_unused]] const QSignalBlocker yearBlocker(m_yearSpin);
    [[maybe_unused]] const QSignalBlocker modeBlocker(m_modeSelector);
    [[maybe_unused]] const QSignalBlocker statusBlocker(m_statusSelector);
    [[maybe_unused]] const QSignalBlocker semesterBlocker(m_semesterSelector);
    [[maybe_unused]] const QSignalBlocker semesterYearBlocker(m_semesterYearSpin);
    [[maybe_unused]] const QSignalBlocker monthRangeStartBlocker(m_monthRangeStartSelector);
    [[maybe_unused]] const QSignalBlocker monthRangeEndBlocker(m_monthRangeEndSelector);
    [[maybe_unused]] const QSignalBlocker monthRangeYearBlocker(m_monthRangeYearSpin);
    [[maybe_unused]] const QSignalBlocker picoDateBlocker(m_picoDateEdit);
    [[maybe_unused]] const QSignalBlocker timeStartBlocker(m_timeStartEdit);
    [[maybe_unused]] const QSignalBlocker timeEndBlocker(m_timeEndEdit);
    [[maybe_unused]] const QSignalBlocker specificDateBlocker(m_specificDateEdit);
    [[maybe_unused]] const QSignalBlocker rangeStartBlocker(m_rangeStartEdit);
    [[maybe_unused]] const QSignalBlocker rangeEndBlocker(m_rangeEndEdit);
    [[maybe_unused]] const QSignalBlocker rangeDaysBlocker(m_rangeDaysSpin);
    [[maybe_unused]] const QSignalBlocker rangePreviewBlocker(m_rangePreviewEdit);
    [[maybe_unused]] const QSignalBlocker rangeToggleBlocker(m_rangeExplicitToggle);

    m_monthSelector->setCurrentIndex(qMax(0, m_filters.mesReferencia - 1));
    m_yearSpin->setValue(m_filters.anoReferencia);
    const int statusIndex = qMax(0, m_statusSelector->findData(static_cast<int>(m_filters.status)));
    m_statusSelector->setCurrentIndex(statusIndex);
    m_semesterSelector->setCurrentIndex(m_filters.semestre == 2 ? 1 : 0);
    m_semesterYearSpin->setValue(m_filters.anoReferencia);
    m_monthRangeStartSelector->setCurrentIndex(qMax(0, m_filters.mesInicial - 1));
    m_monthRangeEndSelector->setCurrentIndex(qMax(0, m_filters.mesFinal - 1));
    m_monthRangeYearSpin->setValue(m_filters.anoReferencia);
    m_picoDateEdit->setDate(m_filters.dataPicoHorario.isValid() ? m_filters.dataPicoHorario : QDate::currentDate());
    m_timeStartEdit->setTime(m_filters.horaInicial);
    m_timeEndEdit->setTime(m_filters.horaFinal);
    m_specificDateEdit->setDate(m_filters.dataEspecifica);
    m_rangeStartEdit->setDate(m_filters.dataInicial);
    m_rangeEndEdit->setDate(m_filters.dataFinal);
    m_rangeDaysSpin->setValue(m_filters.rangeDias);
    m_rangePreviewEdit->setDate(m_filters.dataFinal);
    m_rangeExplicitToggle->setChecked(m_filters.intervaloDiasExplicito);
    m_rangePreviewFrame->setVisible(!m_filters.intervaloDiasExplicito);
    m_rangeFixedFrame->setVisible(m_filters.intervaloDiasExplicito);
    m_rangeDaysSpin->setEnabled(!m_filters.intervaloDiasExplicito);

    const int modeIndex = qMax(0, m_modeSelector->findData(static_cast<int>(m_filters.modo)));
    m_modeSelector->setCurrentIndex(modeIndex);
    m_filters.modo = static_cast<RelatoriosRecorteModo>(m_modeSelector->currentData().toInt());
    m_modeStack->setCurrentIndex(modeIndex);
    refreshReportData();
}

void RelatoriosWidget::updateActiveFilterSummary()
{
    QString summary = QString("Filtro ativo: %1").arg(modeLabel(m_filters.modo));

    switch (m_filters.modo) {
    case RelatoriosRecorteModo::MesReferencia:
        summary += QString(" | %1 / %2")
                       .arg(compactMonthLabel(m_filters.mesReferencia))
                       .arg(m_filters.anoReferencia);
        break;
    case RelatoriosRecorteModo::Semestre:
        summary += QString(" | %1 / %2")
                       .arg(semesterLabel(m_filters.semestre))
                       .arg(m_filters.anoReferencia);
        break;
    case RelatoriosRecorteModo::QuantidadeMeses:
        summary += QString(" | %1 ate %2 / %3")
                       .arg(compactMonthLabel(m_filters.mesInicial),
                            compactMonthLabel(m_filters.mesFinal))
                       .arg(m_filters.anoReferencia);
        break;
    case RelatoriosRecorteModo::PicoHorario:
        summary += QString(" | %1 | %2 ate %3")
                       .arg(dateLabel(m_filters.dataPicoHorario),
                            m_filters.horaInicial.toString("HH:mm"),
                            m_filters.horaFinal.toString("HH:mm"));
        break;
    case RelatoriosRecorteModo::DataEspecifica:
        summary += QString(" | Data: %1").arg(m_filters.dataEspecifica.toString("dd/MM/yyyy"));
        break;
    case RelatoriosRecorteModo::RangeDias:
        if (m_filters.intervaloDiasExplicito) {
            summary += QString(" | Intervalo: %1 ate %2")
                           .arg(dateLabel(m_filters.dataInicial),
                                dateLabel(m_filters.dataFinal));
        } else {
            summary += QString(" | %1 | %2 dia(s) | ate %3")
                           .arg(dateLabel(m_filters.dataInicial),
                                QString::number(m_filters.rangeDias),
                                dateLabel(m_filters.dataFinal));
        }
        break;
    }

    summary += QString(" | Status: %1").arg(statusLabel(m_filters.status));
    m_activeFilterLabel->setText(summary);
}

void RelatoriosWidget::refreshReportData()
{
    ensureUiThread("RelatoriosWidget::refreshReportData");
    updateActiveFilterSummary();
    if (m_dashboardModel) {
        m_dashboardModel->setFiltros(m_filters);
    }
}
