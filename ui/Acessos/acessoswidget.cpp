#include "acessoswidget.h"

#include "../../services/accessrevalidationservice.h"
#include "../../services/authservice.h"
#include "../../services/useractivitylogger.h"
#include "../../validators/validators.h"
#include "../navigation/navigationcatalog.h"
#include "design/deleteaccessdialog.h"
#include "../login/mainform.h"

#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QDate>
#include <QDateTime>
#include <QDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QKeySequence>
#include <QLineEdit>
#include <QMessageBox>
#include <QShortcut>
#include <QSqlRecord>
#include <QSqlTableModel>
#include <QStyledItemDelegate>
#include <QTime>
#include <QEventLoop>
#include <QTimer>
#include <QVBoxLayout>
#include <QtGlobal>

#include <array>
#include <utility>

class CenterDelegate : public QStyledItemDelegate {
public:
    explicit CenterDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}

    void initStyleOption(QStyleOptionViewItem *option, const QModelIndex &index) const override {
        QStyledItemDelegate::initStyleOption(option, index);
        option->displayAlignment = Qt::AlignCenter;
    }
};

struct ColumnPresentationSpec {
    const char *fieldName;
    int width;
    bool hidden;
    bool stretch;
};

int screenCodeForAcessosTab(int tabIndex)
{
    switch (tabIndex) {
    case 0:
        return 4;
    case 1:
        return 5;
    default:
        return 6;
    }
}

QString tabNameForLog(int tabIndex)
{
    switch (tabIndex) {
    case 0:
        return QStringLiteral("entrada");
    case 1:
        return QStringLiteral("saidas");
    default:
        return QStringLiteral("finalizadas");
    }
}

constexpr std::array<ColumnPresentationSpec, 14> kEntradaColumnPresentationSpecs{{
    {"acesso_id", 60, false, false},
    {"tipo", 120, false, false},
    {"condutor", 210, false, true},
    {"veiculo", 105, false, false},
    {"placa", 110, false, false},
    {"marca", 145, false, true},
    {"modelo", 150, false, true},
    {"data_acesso", 120, false, false},
    {"hora_entrada", 100, false, false},
    {"data_saida", 0, true, false},
    {"hora_saida", 165, false, false},
    {"status", 100, false, false},
    {"usuario_id", 190, false, true},
    {"is_deleted", 0, true, false},
}};

constexpr std::array<ColumnPresentationSpec, 14> kHistoricoColumnPresentationSpecs{{
    {"acesso_id", 60, false, false},
    {"tipo", 120, false, false},
    {"condutor", 210, false, true},
    {"veiculo", 105, false, false},
    {"placa", 110, false, false},
    {"marca", 145, false, true},
    {"modelo", 150, false, true},
    {"data_acesso", 120, false, false},
    {"hora_entrada", 100, false, false},
    {"hora_saida", 165, false, false},
    {"data_saida", 220, false, true},
    {"status", 100, false, false},
    {"usuario_id", 190, false, true},
    {"is_deleted", 0, true, false},
}};

AcessosWidget::AcessosWidget(std::shared_ptr<AcessosController> controller,
                             const AuthenticatedUser &currentUser,
                             std::shared_ptr<AccessRevalidationService> accessRevalidationService,
                             QWidget *parent)
    : QWidget(parent)
    , m_controller(controller)
    , m_accessRevalidationService(accessRevalidationService ? std::move(accessRevalidationService)
                                                            : std::make_shared<AccessRevalidationService>())
    , m_currentUser(currentUser)
    , m_lastDeleteRevalidationUserId(-1)
    , m_lastAdminRevalidationUserId(-1)
{
    Q_ASSERT(m_controller);
    setupUi();
    setupModels();
    setupConnections();
    setupShortcuts();
    UserActivityLogger::logEvent(3, 101, 201, QStringLiteral("tela_acessos_aberta aba=%1").arg(tabNameForLog(m_tabWidget->currentIndex())));
}

AcessosWidget::~AcessosWidget() = default;

QWidget *AcessosWidget::createTabPage(QTableView *&tableView, QLabel *&emptyLabel)
{
    QWidget *page = new QWidget(this);
    QVBoxLayout *pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(18);

    QWidget *tableContainer = new QWidget(page);
    QGridLayout *tableLayout = new QGridLayout(tableContainer);
    tableLayout->setContentsMargins(0, 0, 0, 0);

    tableView = new QTableView(tableContainer);
    emptyLabel = new QLabel(tableContainer);
    emptyLabel->setAlignment(Qt::AlignCenter);
    emptyLabel->setStyleSheet("color: #cfcfcf; font-size: 16px; font-weight: 600; background: transparent;");
    emptyLabel->hide();

    tableLayout->addWidget(tableView, 0, 0);
    tableLayout->addWidget(emptyLabel, 0, 0, Qt::AlignCenter);
    pageLayout->addWidget(tableContainer);
    return page;
}

QPushButton *AcessosWidget::createActionButton(const NavigationCatalog::ActionSpec &spec) const
{
    auto *button = new QPushButton(const_cast<AcessosWidget *>(this));
    NavigationCatalog::decorateButton(button, spec, false);
    button->setStyleSheet(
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
        "}");
    return button;
}

void AcessosWidget::setupUi()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(18, 18, 18, 18);
    mainLayout->setSpacing(14);
    setStyleSheet(
        "AcessosWidget, QWidget { background-color: #121212; color: #f1f1f1; }"
        "QTabWidget::pane { border: 1px solid #2e2e2e; background: #171717; }"
        "QTabBar::tab { background: #202020; color: #d8d8d8; padding: 10px 18px; border: 1px solid #2d2d2d; min-width: 120px; }"
        "QTabBar::tab:selected { background: #2d2d2d; color: #ffffff; }"
        "QLabel { color: #f1f1f1; }");

    m_topBar = new TopBarDesign(this);
    m_tabWidget = new QTabWidget(this);

    // ── Entrada tab ──────────────────────────────
    m_filterEntrada = new ConsultaFiltrosPanel(ConsultaFiltrosPanel::Entrada, this);
    m_tabEntrada = new TabEntradaDesign(this);
    NavigationCatalog::decorateButton(m_tabEntrada->btnInserir, NavigationCatalog::accessInserir(), false);
    NavigationCatalog::decorateButton(m_tabEntrada->btnAlterar, NavigationCatalog::accessAlterar(), false);
    NavigationCatalog::decorateButton(m_tabEntrada->btnExcluir, NavigationCatalog::accessExcluir(), false);
    NavigationCatalog::decorateButton(m_tabEntrada->btnConcluirSaida, NavigationCatalog::accessConcluirSaida(), false);
    QWidget *entradaPage = new QWidget(this);
    {
        auto *lay = new QVBoxLayout(entradaPage);
        lay->setContentsMargins(0, 8, 0, 0);
        lay->setSpacing(8);
        lay->addWidget(m_filterEntrada);
        lay->addWidget(m_tabEntrada);
    }

    // ── Saida tab ────────────────────────────────
    m_filterSaida = new ConsultaFiltrosPanel(ConsultaFiltrosPanel::Saidas, this);
    m_tabSaida = new QWidget(this);
    m_btnAlterarSaida = createActionButton(NavigationCatalog::accessAlterar());
    m_btnExcluirSaida = createActionButton(NavigationCatalog::accessExcluir());
    m_btnAlterarSaida->setObjectName("btnAlterarSaida");
    m_btnExcluirSaida->setObjectName("btnExcluirSaida");
    m_btnAlterarSaida->setEnabled(false);
    m_btnExcluirSaida->setEnabled(false);
    {
        auto *lay = new QVBoxLayout(m_tabSaida);
        lay->setContentsMargins(0, 8, 0, 0);
        lay->setSpacing(8);

        QWidget *tableContainer = new QWidget(m_tabSaida);
        QGridLayout *tableLayout = new QGridLayout(tableContainer);
        tableLayout->setContentsMargins(0, 0, 0, 0);
        m_tvSaida = new QTableView(tableContainer);
        m_lblNenhumVeiculoSaida = new QLabel(tableContainer);
        m_lblNenhumVeiculoSaida->setAlignment(Qt::AlignCenter);
        m_lblNenhumVeiculoSaida->setStyleSheet("color: #cfcfcf; font-size: 16px; font-weight: 600; background: transparent;");
        m_lblNenhumVeiculoSaida->hide();
        tableLayout->addWidget(m_tvSaida, 0, 0);
        tableLayout->addWidget(m_lblNenhumVeiculoSaida, 0, 0, Qt::AlignCenter);

        auto *actionsLayout = new QHBoxLayout();
        actionsLayout->setContentsMargins(0, 0, 0, 0);
        actionsLayout->setSpacing(12);
        actionsLayout->addWidget(m_btnAlterarSaida, 0, Qt::AlignLeft | Qt::AlignBottom);
        actionsLayout->addWidget(m_btnExcluirSaida, 0, Qt::AlignLeft | Qt::AlignBottom);
        actionsLayout->addStretch(1);

        lay->addWidget(m_filterSaida);
        lay->addWidget(tableContainer);
        lay->addLayout(actionsLayout);
    }

    // ── Finalizados tab ──────────────────────────
    m_filterFinalizados = new ConsultaFiltrosPanel(ConsultaFiltrosPanel::Finalizados, this);
    m_tabFinalizados = new QWidget(this);
    m_btnAlterarFinalizados = createActionButton(NavigationCatalog::accessAlterar());
    m_btnExcluirFinalizados = createActionButton(NavigationCatalog::accessExcluir());
    m_btnAlterarFinalizados->setObjectName("btnAlterarFinalizados");
    m_btnExcluirFinalizados->setObjectName("btnExcluirFinalizados");
    m_btnAlterarFinalizados->setEnabled(false);
    m_btnExcluirFinalizados->setEnabled(false);
    {
        auto *lay = new QVBoxLayout(m_tabFinalizados);
        lay->setContentsMargins(0, 8, 0, 0);
        lay->setSpacing(8);

        QWidget *tableContainer = new QWidget(m_tabFinalizados);
        QGridLayout *tableLayout = new QGridLayout(tableContainer);
        tableLayout->setContentsMargins(0, 0, 0, 0);
        m_tvFinalizados = new QTableView(tableContainer);
        m_lblNenhumVeiculoFinalizado = new QLabel(tableContainer);
        m_lblNenhumVeiculoFinalizado->setAlignment(Qt::AlignCenter);
        m_lblNenhumVeiculoFinalizado->setStyleSheet("color: #cfcfcf; font-size: 16px; font-weight: 600; background: transparent;");
        m_lblNenhumVeiculoFinalizado->hide();
        tableLayout->addWidget(m_tvFinalizados, 0, 0);
        tableLayout->addWidget(m_lblNenhumVeiculoFinalizado, 0, 0, Qt::AlignCenter);

        auto *actionsLayout = new QHBoxLayout();
        actionsLayout->setContentsMargins(0, 0, 0, 0);
        actionsLayout->setSpacing(12);
        actionsLayout->addWidget(m_btnAlterarFinalizados, 0, Qt::AlignLeft | Qt::AlignBottom);
        actionsLayout->addWidget(m_btnExcluirFinalizados, 0, Qt::AlignLeft | Qt::AlignBottom);
        actionsLayout->addStretch(1);

        lay->addWidget(m_filterFinalizados);
        lay->addWidget(tableContainer);
        lay->addLayout(actionsLayout);
    }

    m_tabWidget->addTab(entradaPage, QStringLiteral("Entrada (Ctrl+1)"));
    m_tabWidget->addTab(m_tabSaida, QStringLiteral("Saidas (Ctrl+2)"));
    m_tabWidget->addTab(m_tabFinalizados, QStringLiteral("Finalizadas (Ctrl+3)"));

    mainLayout->addWidget(m_topBar);
    mainLayout->addWidget(m_tabWidget);
}

void AcessosWidget::setupModels()
{
    m_tabEntrada->tvEntrada->setModel(m_controller->modelEntrada());
    configureTableView(m_tabEntrada->tvEntrada);
    applyTablePresentation(m_tabEntrada->tvEntrada);

    m_tvSaida->setModel(m_controller->modelSaida());
    configureTableView(m_tvSaida);
    applyTablePresentation(m_tvSaida);

    m_tvFinalizados->setModel(m_controller->modelFinalizados());
    configureTableView(m_tvFinalizados);
    applyTablePresentation(m_tvFinalizados);

    const int initialTabIndex = m_tabWidget->currentIndex();
    m_controller->ensureTabLoaded(initialTabIndex);
    if (initialTabIndex == 0) {
        applyTablePresentation(m_tabEntrada->tvEntrada);
    } else if (initialTabIndex == 1) {
        applyTablePresentation(m_tvSaida);
    } else {
        applyTablePresentation(m_tvFinalizados);
    }

    updateEmptyStates();
    updateActionButtons();
}

void AcessosWidget::setupConnections()
{
    QTimer::singleShot(0, this, [this]() {
        refreshSelection(m_tabEntrada->tvEntrada);
        refreshSelection(m_tvSaida);
        refreshSelection(m_tvFinalizados);
        updateEmptyStates();
        updateActionButtons();
    });

    connect(m_topBar->btnVoltar(), &QPushButton::clicked, this, [this]() {
        UserActivityLogger::logEvent(screenCodeForAcessosTab(m_tabWidget->currentIndex()), 109, 202, QStringLiteral("voltar_inicio"));
        if (onVoltarClicked) {
            onVoltarClicked();
        }
    });

    // Per-tab filter panels forward their state to the controller
    connect(m_filterEntrada, &ConsultaFiltrosPanel::filtersChanged, this, [this]() {
        m_controller->updateFilters(m_filterEntrada->currentFilters(), 0);
        UserActivityLogger::logEvent(4, 116, 214, QStringLiteral("filtros_entrada_aplicados"));
        applyTablePresentation(m_tabEntrada->tvEntrada);
        refreshSelection(m_tabEntrada->tvEntrada);
        updateEmptyStates();
        updateActionButtons();
    });
    connect(m_filterSaida, &ConsultaFiltrosPanel::filtersChanged, this, [this]() {
        m_controller->updateFilters(m_filterSaida->currentFilters(), 1);
        UserActivityLogger::logEvent(5, 116, 214, QStringLiteral("filtros_saidas_aplicados"));
        applyTablePresentation(m_tvSaida);
        refreshSelection(m_tvSaida);
        updateEmptyStates();
        updateActionButtons();
    });
    connect(m_filterFinalizados, &ConsultaFiltrosPanel::filtersChanged, this, [this]() {
        m_controller->updateFilters(m_filterFinalizados->currentFilters(), 2);
        UserActivityLogger::logEvent(6, 116, 214, QStringLiteral("filtros_finalizadas_aplicados"));
        applyTablePresentation(m_tvFinalizados);
        refreshSelection(m_tvFinalizados);
        updateEmptyStates();
        updateActionButtons();
    });

    connect(m_tabWidget, &QTabWidget::currentChanged, this, [this](int index) {
        m_controller->ensureTabLoaded(index);
        UserActivityLogger::logEvent(screenCodeForAcessosTab(index), 110, 213, QStringLiteral("troca_aba=%1").arg(tabNameForLog(index)));
        applyTablePresentation(m_tabEntrada->tvEntrada);
        applyTablePresentation(m_tvSaida);
        applyTablePresentation(m_tvFinalizados);
        if (index == 0) {
            refreshSelection(m_tabEntrada->tvEntrada);
        } else if (index == 1) {
            refreshSelection(m_tvSaida);
        } else {
            refreshSelection(m_tvFinalizados);
        }
        updateEmptyStates();
        updateActionButtons();
    });

    connect(m_controller->modelEntrada(), &QAbstractItemModel::modelReset, this, [this]() {
        applyTablePresentation(m_tabEntrada->tvEntrada);
        refreshSelection(m_tabEntrada->tvEntrada);
        updateEmptyStates();
        updateActionButtons();
    });
    connect(m_controller->modelSaida(), &QAbstractItemModel::modelReset, this, [this]() {
        applyTablePresentation(m_tvSaida);
        refreshSelection(m_tvSaida);
        updateEmptyStates();
        updateActionButtons();
    });
    connect(m_controller->modelFinalizados(), &QAbstractItemModel::modelReset, this, [this]() {
        applyTablePresentation(m_tvFinalizados);
        refreshSelection(m_tvFinalizados);
        updateEmptyStates();
        updateActionButtons();
    });
    connect(m_controller->modelEntrada(), &QAbstractItemModel::rowsInserted, this, [this]() {
        updateEmptyStates();
        updateActionButtons();
    });
    connect(m_controller->modelEntrada(), &QAbstractItemModel::rowsRemoved, this, [this]() {
        updateEmptyStates();
        updateActionButtons();
    });
    connect(m_controller->modelSaida(), &QAbstractItemModel::rowsInserted, this, [this]() {
        updateEmptyStates();
        updateActionButtons();
    });
    connect(m_controller->modelSaida(), &QAbstractItemModel::rowsRemoved, this, [this]() {
        updateEmptyStates();
        updateActionButtons();
    });
    connect(m_controller->modelFinalizados(), &QAbstractItemModel::rowsInserted, this, [this]() {
        updateEmptyStates();
        updateActionButtons();
    });
    connect(m_controller->modelFinalizados(), &QAbstractItemModel::rowsRemoved, this, [this]() {
        updateEmptyStates();
        updateActionButtons();
    });
    connect(m_controller->modelEntrada(), &QAbstractItemModel::columnsInserted, this, [this]() {
        applyTablePresentation(m_tabEntrada->tvEntrada);
    });
    connect(m_controller->modelSaida(), &QAbstractItemModel::columnsInserted, this, [this]() {
        applyTablePresentation(m_tvSaida);
    });
    connect(m_controller->modelFinalizados(), &QAbstractItemModel::columnsInserted, this, [this]() {
        applyTablePresentation(m_tvFinalizados);
    });
    connect(m_controller->modelEntrada(), &QAbstractItemModel::layoutChanged, this, [this]() {
        applyHiddenColumns(m_tabEntrada->tvEntrada);
    });
    connect(m_controller->modelSaida(), &QAbstractItemModel::layoutChanged, this, [this]() {
        applyHiddenColumns(m_tvSaida);
    });
    connect(m_controller->modelFinalizados(), &QAbstractItemModel::layoutChanged, this, [this]() {
        applyHiddenColumns(m_tvFinalizados);
    });

    connect(m_tabEntrada->btnInserir, &QPushButton::clicked, this, [this]() {
        ManualAccessDialog dialog(this);
        dialog.setEditMode(false);
        dialog.setPlacaSuggestions(m_controller->placaSuggestions());
        dialog.setCondutorSuggestions(m_controller->condutorSuggestions());
        UserActivityLogger::logEvent(4, 111, 202, QStringLiteral("tentativa_insercao"));
        if (dialog.exec() != QDialog::Accepted) {
            return;
        }

        QString errorMsg;
        if (!promptAccessRevalidation(QStringLiteral("cadastrar entrada"), errorMsg)) {
            if (!errorMsg.isEmpty()) {
                QMessageBox::warning(this, "Aviso", errorMsg);
            }
            return;
        }

        if (!m_controller->inserirAcesso(dialog.formData(), errorMsg)) {
            UserActivityLogger::logEvent(4,
                                         111,
                                         217,
                                         QStringLiteral("insercao_falhou motivo=%1 placa=%2 condutor=%3")
                                             .arg(errorMsg,
                                                  Validators::formatPlateDisplay(dialog.formData().placa),
                                                  dialog.formData().condutor));
            QMessageBox::critical(this, "Erro", "Erro ao inserir: " + errorMsg);
            return;
        }

        const AcessoRegistroInput formData = dialog.formData();
        UserActivityLogger::logEvent(4, 111, 209, QStringLiteral("placa=%1 condutor=%2")
                                                        .arg(Validators::formatPlateDisplay(formData.placa),
                                                             formData.condutor));

        applyTablePresentation(m_tabEntrada->tvEntrada);
        refreshSelection(m_tabEntrada->tvEntrada);
        updateEmptyStates();
        updateActionButtons();
    });

    connect(m_tabEntrada->btnAlterar, &QPushButton::clicked, this, [this]() {
        alterRecordFromTable(m_tabEntrada->tvEntrada, m_controller->modelEntrada(), 0);
    });

    connect(m_btnAlterarSaida, &QPushButton::clicked, this, [this]() {
        alterRecordFromTable(m_tvSaida, m_controller->modelSaida(), 1);
    });

    connect(m_btnExcluirSaida, &QPushButton::clicked, this, [this]() {
        deleteRecordFromTable(m_tvSaida, m_controller->modelSaida());
    });

    connect(m_btnAlterarFinalizados, &QPushButton::clicked, this, [this]() {
        alterRecordFromTable(m_tvFinalizados, m_controller->modelFinalizados(), 2);
    });

    connect(m_btnExcluirFinalizados, &QPushButton::clicked, this, [this]() {
        deleteRecordFromTable(m_tvFinalizados, m_controller->modelFinalizados());
    });

    connect(m_tabEntrada->btnExcluir, &QPushButton::clicked, this, [this]() {
        const int id = selectedRecordId(m_tabEntrada->tvEntrada, m_controller->modelEntrada());
        if (id < 0) {
            return;
        }
        const AcessoRegistroInput selectedData = selectedRecordData(m_tabEntrada->tvEntrada, m_controller->modelEntrada());
        UserActivityLogger::logEvent(4,
                                     113,
                                     202,
                                     QStringLiteral("tentativa_exclusao id=%1 placa=%2 condutor=%3")
                                         .arg(QString::number(id),
                                              Validators::formatPlateDisplay(selectedData.placa),
                                              selectedData.condutor));

        QMessageBox msgBox(this);
        msgBox.setWindowTitle("Confirmacao");
        msgBox.setText("Voce tem certeza que deseja excluir este item?");
        msgBox.setIcon(QMessageBox::Question);

        QPushButton *yesButton = msgBox.addButton(QStringLiteral("Sim"), QMessageBox::YesRole);
        QPushButton *noButton = msgBox.addButton(QStringLiteral("Nao"), QMessageBox::NoRole);
        msgBox.setDefaultButton(noButton);

        msgBox.exec();

        if (msgBox.clickedButton() == noButton || msgBox.clickedButton() != yesButton) {
            return;
        }

        QString errorMsg;
        const bool adminOverrideApproved = adminOverrideApprovedForSelection(m_tabEntrada->tvEntrada,
                                                                             m_controller->modelEntrada(),
                                                                             errorMsg);
        if (!errorMsg.isEmpty()) {
            UserActivityLogger::logEvent(4,
                                         113,
                                         217,
                                         QStringLiteral("exclusao_falhou id=%1 motivo=%2")
                                             .arg(QString::number(id), errorMsg));
            QMessageBox::warning(this, "Aviso", errorMsg);
            return;
        }

        if (!m_controller->excluirAcesso(id,
                                         QStringLiteral("Exclusao operacional"),
                                         adminOverrideApproved,
                                         errorMsg)) {
            UserActivityLogger::logEvent(4,
                                         113,
                                         217,
                                         QStringLiteral("exclusao_falhou id=%1 motivo=%2")
                                             .arg(QString::number(id), errorMsg));
            QMessageBox::critical(this, "Erro", "Erro ao excluir: " + errorMsg);
            return;
        }

        UserActivityLogger::logEvent(4,
                                     113,
                                     211,
                                     QStringLiteral("id=%1 placa=%2 condutor=%3 motivo=Exclusao operacional")
                                         .arg(QString::number(id),
                                              Validators::formatPlateDisplay(selectedData.placa),
                                              selectedData.condutor));

        applyTablePresentation(m_tabEntrada->tvEntrada);
        applyTablePresentation(m_tvSaida);
        applyTablePresentation(m_tvFinalizados);
        refreshSelection(m_tabEntrada->tvEntrada);
        refreshSelection(m_tvSaida);
        refreshSelection(m_tvFinalizados);
        updateEmptyStates();
        updateActionButtons();
    });

    connect(m_tabEntrada->btnConcluirSaida, &QPushButton::clicked, this, [this]() {
        const int id = selectedRecordId(m_tabEntrada->tvEntrada, m_controller->modelEntrada());
        if (id < 0) {
            return;
        }
        const AcessoRegistroInput selectedData = selectedRecordData(m_tabEntrada->tvEntrada, m_controller->modelEntrada());
        UserActivityLogger::logEvent(4,
                                     114,
                                     202,
                                     QStringLiteral("tentativa_concluir_saida id=%1 placa=%2 condutor=%3")
                                         .arg(QString::number(id),
                                              Validators::formatPlateDisplay(selectedData.placa),
                                              selectedData.condutor));

        QString errorMsg;
        if (!promptAccessRevalidation(QStringLiteral("concluir saida"), errorMsg)) {
            if (!errorMsg.isEmpty()) {
                QMessageBox::warning(this, "Aviso", errorMsg);
            }
            return;
        }

        if (!m_controller->concluirSaida(id, false, errorMsg)) {
            UserActivityLogger::logEvent(4,
                                         114,
                                         217,
                                         QStringLiteral("concluir_saida_falhou id=%1 motivo=%2")
                                             .arg(QString::number(id), errorMsg));
            QMessageBox::critical(this, "Erro", "Erro ao concluir saida: " + errorMsg);
            return;
        }

        UserActivityLogger::logEvent(4,
                                     114,
                                     212,
                                     QStringLiteral("id=%1 placa=%2 condutor=%3")
                                         .arg(QString::number(id),
                                              Validators::formatPlateDisplay(selectedData.placa),
                                              selectedData.condutor));

        applyTablePresentation(m_tabEntrada->tvEntrada);
        applyTablePresentation(m_tvSaida);
        applyTablePresentation(m_tvFinalizados);
        refreshSelection(m_tabEntrada->tvEntrada);
        refreshSelection(m_tvSaida);
        refreshSelection(m_tvFinalizados);
        updateEmptyStates();
        updateActionButtons();
        m_tabWidget->setCurrentIndex(1);
    });

    connect(m_tabEntrada->tvEntrada->selectionModel(), &QItemSelectionModel::selectionChanged, this, [this]() {
        updateActionButtons();
    });
    connect(m_tvSaida->selectionModel(), &QItemSelectionModel::selectionChanged, this, [this]() {
        updateActionButtons();
    });
    connect(m_tvFinalizados->selectionModel(), &QItemSelectionModel::selectionChanged, this, [this]() {
        updateActionButtons();
    });
}

void AcessosWidget::configureTableView(QTableView *tableView)
{
    if (!tableView) {
        return;
    }

    QPalette palette = tableView->palette();
    palette.setColor(QPalette::Base, QColor("#161616"));
    palette.setColor(QPalette::AlternateBase, QColor("#202020"));
    palette.setColor(QPalette::Text, QColor("#f3f3f3"));
    palette.setColor(QPalette::Highlight, QColor("#4f5f68"));
    palette.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    tableView->setItemDelegate(new CenterDelegate(tableView));
    tableView->setPalette(palette);

    tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    tableView->setAlternatingRowColors(true);
    tableView->setSortingEnabled(false);
    tableView->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    tableView->horizontalHeader()->setStretchLastSection(false);
    tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    tableView->verticalHeader()->setVisible(false);
    tableView->setWordWrap(false);
    tableView->setTextElideMode(Qt::ElideRight);
    tableView->setStyleSheet(
        "QTableView {"
        "  background-color: #161616;"
        "  alternate-background-color: #202020;"
        "  color: #f3f3f3;"
        "  border: 1px solid #2f2f2f;"
        "  gridline-color: #343434;"
        "  selection-background-color: #4f5f68;"
        "  selection-color: #ffffff;"
        "}"
        "QTableView::item {"
        "  color: #f3f3f3;"
        "}"
        "QTableView::item:selected {"
        "  background-color: #4f5f68;"
        "  color: #ffffff;"
        "}"
        "QHeaderView::section {"
        "  background-color: #2a2a2a;"
        "  color: #f3f3f3;"
        "  padding: 6px 8px;"
        "  border: 1px solid #3a3a3a;"
        "  font-weight: 600;"
        "}"
        "QTableCornerButton::section {"
        "  background-color: #2a2a2a;"
        "  border: 1px solid #3a3a3a;"
        "}");
    applyTablePresentation(tableView);
}

void AcessosWidget::applyTablePresentation(QTableView *tableView) const
{
    if (!tableView || !tableView->model()) {
        return;
    }

    const auto &presentationSpecs =
        (tableView == m_tvSaida || tableView == m_tvFinalizados)
        ? kHistoricoColumnPresentationSpecs
        : kEntradaColumnPresentationSpecs;

    QHeaderView *header = tableView->horizontalHeader();
    tableView->setUpdatesEnabled(false);
    for (const auto &spec : presentationSpecs) {
        const int column = findColumnIndex(tableView, QString::fromLatin1(spec.fieldName));
        if (column < 0) {
            continue;
        }

        if (spec.hidden) {
            header->setSectionResizeMode(column, QHeaderView::Fixed);
            tableView->setColumnHidden(column, true);
        } else {
            tableView->setColumnHidden(column, false);
            header->setSectionResizeMode(column, spec.stretch ? QHeaderView::Stretch : QHeaderView::Interactive);
            tableView->setColumnWidth(column, spec.width);
            header->resizeSection(column, spec.width);
        }
    }

    int targetVisualIndex = 0;
    for (const auto &spec : presentationSpecs) {
        const int logicalIndex = findColumnIndex(tableView, QString::fromLatin1(spec.fieldName));
        if (logicalIndex < 0 || spec.hidden) {
            continue;
        }

        const int currentVisualIndex = header->visualIndex(logicalIndex);
        if (currentVisualIndex >= 0 && currentVisualIndex != targetVisualIndex) {
            header->moveSection(currentVisualIndex, targetVisualIndex);
        }
        ++targetVisualIndex;
    }

    applyHiddenColumns(tableView);
    tableView->setUpdatesEnabled(true);
}

void AcessosWidget::applyHiddenColumns(QTableView *tableView) const
{
    if (!tableView || !tableView->model()) {
        return;
    }

    const auto &presentationSpecs =
        (tableView == m_tvSaida || tableView == m_tvFinalizados)
        ? kHistoricoColumnPresentationSpecs
        : kEntradaColumnPresentationSpecs;

    for (const auto &spec : presentationSpecs) {
        if (!spec.hidden) {
            continue;
        }

        const int hiddenColumn = findColumnIndex(tableView, QString::fromLatin1(spec.fieldName));
        if (hiddenColumn >= 0) {
            tableView->setColumnHidden(hiddenColumn, true);
        }
    }
}

void AcessosWidget::refreshSelection(QTableView *tableView) const
{
    if (!tableView || !tableView->model()) {
        return;
    }

    if (tableView->model()->rowCount() > 0) {
        tableView->selectRow(0);
    } else if (tableView->selectionModel()) {
        tableView->clearSelection();
    }
}

void AcessosWidget::updateEmptyStates()
{
    const bool hasSearch =
        !m_filterEntrada->currentFilters().marca.isEmpty() ||
        !m_filterEntrada->currentFilters().placa.isEmpty() ||
        !m_filterEntrada->currentFilters().modelo.isEmpty() ||
        !m_filterEntrada->currentFilters().condutor.isEmpty() ||
        !m_filterEntrada->currentFilters().idText.isEmpty();

    updateEmptyStateLabel(
        m_tabEntrada->lblNenhumVeiculoEncontrado,
        0,
        m_tabEntrada->tvEntrada->model()->rowCount(),
        hasSearch);
    updateEmptyStateLabel(
        m_lblNenhumVeiculoSaida,
        1,
        m_tvSaida->model()->rowCount(),
        hasSearch);
    updateEmptyStateLabel(
        m_lblNenhumVeiculoFinalizado,
        2,
        m_tvFinalizados->model()->rowCount(),
        hasSearch);

    updateParkingAvailabilityCard();
}

void AcessosWidget::updateParkingAvailabilityCard()
{
    const VagasDisponiveisSnapshot snapshot = m_controller->disponibilidadeVagas();
    if (m_tabEntrada) {
        m_tabEntrada->updateParkingAvailability(snapshot);
    }
}

void AcessosWidget::updateActionButtons() const
{
    const bool hasEntradaSelection =
        m_tabEntrada && m_tabEntrada->tvEntrada && m_tabEntrada->tvEntrada->selectionModel() &&
        m_tabEntrada->tvEntrada->selectionModel()->hasSelection();
    const bool hasFinalizadosSelection =
        m_tvFinalizados && m_tvFinalizados->selectionModel() && m_tvFinalizados->selectionModel()->hasSelection();
    const bool hasSaidaSelection =
        m_tvSaida && m_tvSaida->selectionModel() && m_tvSaida->selectionModel()->hasSelection();
    if (m_tabEntrada) {
        m_tabEntrada->btnAlterar->setEnabled(hasEntradaSelection);
        m_tabEntrada->btnExcluir->setEnabled(hasEntradaSelection);
        m_tabEntrada->btnConcluirSaida->setEnabled(hasEntradaSelection);
    }

    if (m_btnAlterarSaida) {
        m_btnAlterarSaida->setEnabled(hasSaidaSelection);
    }
    if (m_btnExcluirSaida) {
        m_btnExcluirSaida->setEnabled(hasSaidaSelection);
    }

    if (m_btnAlterarFinalizados) {
        m_btnAlterarFinalizados->setEnabled(hasFinalizadosSelection);
    }
    if (m_btnExcluirFinalizados) {
        m_btnExcluirFinalizados->setEnabled(hasFinalizadosSelection);
    }
}

void AcessosWidget::setupShortcuts()
{
    auto bindShortcut = [this](const QKeySequence &sequence, auto handler) {
        auto *shortcut = new QShortcut(sequence, this);
        shortcut->setContext(Qt::WidgetWithChildrenShortcut);
        connect(shortcut, &QShortcut::activated, this, handler);
    };

    bindShortcut(QKeySequence(Qt::CTRL | Qt::Key_N), [this]() {
        triggerInsertAction();
    });
    bindShortcut(QKeySequence(Qt::Key_F2), [this]() {
        triggerAlterAction();
    });
    bindShortcut(QKeySequence(Qt::Key_Delete), [this]() {
        triggerDeleteAction();
    });
    bindShortcut(QKeySequence(Qt::CTRL | Qt::Key_Return), [this]() {
        triggerConcluirSaidaAction();
    });
    bindShortcut(QKeySequence(Qt::CTRL | Qt::Key_Enter), [this]() {
        triggerConcluirSaidaAction();
    });
    bindShortcut(QKeySequence(Qt::CTRL | Qt::Key_1), [this]() {
        triggerTabSwitch(0);
    });
    bindShortcut(QKeySequence(Qt::CTRL | Qt::Key_2), [this]() {
        triggerTabSwitch(1);
    });
    bindShortcut(QKeySequence(Qt::CTRL | Qt::Key_3), [this]() {
        triggerTabSwitch(2);
    });
}

bool AcessosWidget::shortcutsBlocked() const
{
    if (QApplication::activeModalWidget()) {
        return true;
    }

    if (QApplication::activePopupWidget()) {
        return true;
    }

    return false;
}

void AcessosWidget::releaseEditableFocus()
{
    QWidget *focused = QApplication::focusWidget();
    for (QWidget *current = focused; current; current = current->parentWidget()) {
        if (auto *lineEdit = qobject_cast<QLineEdit *>(current)) {
            lineEdit->deselect();
            lineEdit->clearFocus();
            if (m_tabWidget) {
                m_tabWidget->setFocus(Qt::ShortcutFocusReason);
            }
            return;
        }

        if (qobject_cast<QComboBox *>(current) || qobject_cast<QAbstractSpinBox *>(current)) {
            current->clearFocus();
            if (focused && focused != current) {
                focused->clearFocus();
            }
            if (m_tabWidget) {
                m_tabWidget->setFocus(Qt::ShortcutFocusReason);
            }
            return;
        }
    }
}

void AcessosWidget::triggerInsertAction()
{
    if (shortcutsBlocked() || !m_tabEntrada || !m_tabEntrada->btnInserir) {
        return;
    }

    releaseEditableFocus();
    m_tabEntrada->btnInserir->click();
}

void AcessosWidget::triggerAlterAction()
{
    if (shortcutsBlocked()) {
        return;
    }

    releaseEditableFocus();
    if (m_tabWidget->currentIndex() == 0 && m_tabEntrada && m_tabEntrada->btnAlterar->isEnabled()) {
        m_tabEntrada->btnAlterar->click();
        return;
    }

    if (m_tabWidget->currentIndex() == 1 && m_btnAlterarSaida && m_btnAlterarSaida->isEnabled()) {
        m_btnAlterarSaida->click();
        return;
    }

    if (m_tabWidget->currentIndex() == 2 && m_btnAlterarFinalizados && m_btnAlterarFinalizados->isEnabled()) {
        m_btnAlterarFinalizados->click();
    }
}

void AcessosWidget::triggerDeleteAction()
{
    if (shortcutsBlocked()) {
        return;
    }

    releaseEditableFocus();
    if (m_tabWidget->currentIndex() == 0 && m_tabEntrada && m_tabEntrada->btnExcluir->isEnabled()) {
        m_tabEntrada->btnExcluir->click();
        return;
    }

    if (m_tabWidget->currentIndex() == 1 && m_btnExcluirSaida && m_btnExcluirSaida->isEnabled()) {
        m_btnExcluirSaida->click();
        return;
    }

    if (m_tabWidget->currentIndex() == 2 && m_btnExcluirFinalizados && m_btnExcluirFinalizados->isEnabled()) {
        m_btnExcluirFinalizados->click();
    }
}

void AcessosWidget::triggerConcluirSaidaAction()
{
    if (shortcutsBlocked() || m_tabWidget->currentIndex() != 0 || !m_tabEntrada) {
        return;
    }

    releaseEditableFocus();
    if (m_tabEntrada->btnConcluirSaida->isEnabled()) {
        m_tabEntrada->btnConcluirSaida->click();
    }
}

void AcessosWidget::triggerTabSwitch(int tabIndex)
{
    if (shortcutsBlocked() || !m_tabWidget) {
        return;
    }

    releaseEditableFocus();
    if (tabIndex >= 0 && tabIndex < m_tabWidget->count()) {
        m_tabWidget->setCurrentIndex(tabIndex);
    }
}

void AcessosWidget::alterRecordFromTable(QTableView *tableView, QSqlTableModel *model, int targetTabIndex)
{
    const int id = selectedRecordId(tableView, model);
    if (id < 0) {
        return;
    }

    ManualAccessDialog dialog(this);
    dialog.setWindowTitle("Alterar Registro");
    dialog.setEditMode(true);
    dialog.setPlacaSuggestions(m_controller->placaSuggestions());
    dialog.setCondutorSuggestions(m_controller->condutorSuggestions());
    dialog.setFormData(selectedRecordData(tableView, model));
    dialog.setAcceptValidationCallback([this, tableView, model](const AcessoRegistroInput &editedData, QString &errorMsg) {
        return validateHistoricalEditDates(tableView, model, editedData, errorMsg);
    });
    UserActivityLogger::logEvent(screenCodeForAcessosTab(targetTabIndex),
                                 112,
                                 202,
                                 QStringLiteral("tentativa_alteracao id=%1").arg(QString::number(id)));

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    QString errorMsg;
    const bool adminOverrideApproved = adminOverrideApprovedForSelection(tableView, model, errorMsg);
    if (!errorMsg.isEmpty()) {
        UserActivityLogger::logEvent(screenCodeForAcessosTab(targetTabIndex),
                                     112,
                                     217,
                                     QStringLiteral("alteracao_falhou id=%1 motivo=%2")
                                         .arg(QString::number(id), errorMsg));
        QMessageBox::warning(this, "Aviso", errorMsg);
        return;
    }

    if (!m_controller->alterarAcesso(id, dialog.formData(), adminOverrideApproved, errorMsg)) {
        UserActivityLogger::logEvent(screenCodeForAcessosTab(targetTabIndex),
                                     112,
                                     217,
                                     QStringLiteral("alteracao_falhou id=%1 motivo=%2")
                                         .arg(QString::number(id), errorMsg));
        QMessageBox::critical(this, "Erro", "Erro ao alterar: " + errorMsg);
        return;
    }

    const AcessoRegistroInput formData = dialog.formData();
    UserActivityLogger::logEvent(screenCodeForAcessosTab(targetTabIndex),
                                 112,
                                 210,
                                 QStringLiteral("id=%1 placa=%2 condutor=%3")
                                     .arg(QString::number(id),
                                          Validators::formatPlateDisplay(formData.placa),
                                          formData.condutor));

    applyTablePresentation(m_tabEntrada->tvEntrada);
    applyTablePresentation(m_tvSaida);
    applyTablePresentation(m_tvFinalizados);
    refreshSelection(m_tabEntrada->tvEntrada);
    refreshSelection(m_tvSaida);
    refreshSelection(m_tvFinalizados);
    updateEmptyStates();
    updateActionButtons();
    m_tabWidget->setCurrentIndex(targetTabIndex);
}

QString AcessosWidget::emptyStateText(int tabIndex, bool hasSearch) const
{
    if (hasSearch) {
        switch (tabIndex) {
        case 0:
            return "Nenhum veiculo encontrado na aba Entrada";
        case 1:
            return "Nenhuma saida encontrada com esse filtro";
        default:
            return "Nenhum registro finalizado encontrado com esse filtro";
        }
    }

    switch (tabIndex) {
    case 0:
        return "Nenhum veiculo esta no colegio neste momento";
    case 1:
        return "Nenhuma saida foi concluida hoje";
    default:
        return "Nenhum registro finalizado foi encontrado";
    }
}

bool AcessosWidget::canReuseAdminRevalidation() const
{
    if (m_lastAdminRevalidationUserId != m_currentUser.id) {
        return false;
    }

    if (!m_lastAdminRevalidationAt.isValid()) {
        return false;
    }

    return m_lastAdminRevalidationAt.secsTo(QDateTime::currentDateTime()) <= 15 * 60;
}

bool AcessosWidget::canReuseDeleteRevalidation() const
{
    if (m_lastDeleteRevalidationUserId != m_currentUser.id) {
        return false;
    }

    if (!m_lastDeleteRevalidationAt.isValid()) {
        return false;
    }

    return m_lastDeleteRevalidationAt.secsTo(QDateTime::currentDateTime()) <= 15 * 60;
}

bool AcessosWidget::promptAccessRevalidation(const QString &actionLabel, QString &errorMsg)
{
    errorMsg.clear();

    if (!m_accessRevalidationService) {
        errorMsg = QStringLiteral("Servico de revalidacao indisponivel.");
        return false;
    }

    if (m_accessRevalidationService->hasFreshValidation(m_currentUser)) {
        return true;
    }

    auto *authForm = new MainForm(nullptr, true);
    authForm->setAttribute(Qt::WA_DeleteOnClose);
    authForm->setWindowModality(Qt::ApplicationModal);
    authForm->setWindowTitle(QStringLiteral("Revalidar acesso"));

    bool authenticated = false;
    QEventLoop loop;
    connect(authForm, &QObject::destroyed, &loop, [&loop](QObject *) {
        loop.quit();
    });

    authForm->onLogin = [this, &authenticated, authForm, actionLabel](const QString &login, const QString &password) {
        AuthenticatedUser authenticatedUser;
        QString loginError;
        const AuthLoginResult result = AuthService::entrar(login, password, authenticatedUser, &loginError);
        if (result != AuthLoginResult::Success) {
            const QString message = result == AuthLoginResult::IdentityConflict
                ? QStringLiteral("Conflito de identidade para este login.")
                : (result == AuthLoginResult::Error && !loginError.isEmpty()
                    ? loginError
                    : QStringLiteral("Login ou senha invalidos."));
            QMessageBox::warning(this, QStringLiteral("Aviso"), message);
            UserActivityLogger::logEvent(screenCodeForAcessosTab(m_tabWidget->currentIndex()),
                                         121,
                                         216,
                                         QStringLiteral("revalidacao_acesso_falhou acao=%1 usuario=%2 motivo=%3")
                                             .arg(actionLabel, login, message));
            return;
        }

        m_currentUser = authenticatedUser;
        m_controller->setCurrentUser(authenticatedUser);
        if (onCurrentUserChanged) {
            onCurrentUserChanged(authenticatedUser);
        }
        UserActivityLogger::setCurrentUser(authenticatedUser.id, authenticatedUser.name);
        m_accessRevalidationService->markValidated(authenticatedUser);
        authenticated = true;

        UserActivityLogger::logEvent(screenCodeForAcessosTab(m_tabWidget->currentIndex()),
                                     121,
                                     215,
                                     QStringLiteral("revalidacao_acesso_sucesso acao=%1").arg(actionLabel));
        authForm->close();
    };

    authForm->show();
    authForm->raise();
    authForm->activateWindow();
    loop.exec();

    if (!authenticated) {
        errorMsg.clear();
        return false;
    }

    return true;
}

bool AcessosWidget::promptDeleteRevalidation(QString &errorMsg)
{
    if (canReuseDeleteRevalidation()) {
        return true;
    }

    auto *authForm = new MainForm(nullptr, true);
    authForm->setAttribute(Qt::WA_DeleteOnClose);
    authForm->setWindowModality(Qt::ApplicationModal);
    authForm->setWindowTitle(QStringLiteral("Revalidar exclusao"));

    bool authenticated = false;
    QEventLoop loop;
    connect(authForm, &QObject::destroyed, &loop, [&loop](QObject *) {
        loop.quit();
    });

    authForm->onLogin = [this, &authenticated, authForm](const QString &login, const QString &password) {
        AuthenticatedUser authenticatedUser;
        QString errorMsg;
        const AuthLoginResult result = AuthService::entrar(login, password, authenticatedUser, &errorMsg);
        if (result != AuthLoginResult::Success) {
            const QString message = result == AuthLoginResult::IdentityConflict
                ? QStringLiteral("Conflito de identidade para este login.")
                : (result == AuthLoginResult::Error && !errorMsg.isEmpty()
                    ? errorMsg
                    : QStringLiteral("Login ou senha invalidos."));
            QMessageBox::warning(this, QStringLiteral("Aviso"), message);
            UserActivityLogger::logEvent(screenCodeForAcessosTab(m_tabWidget->currentIndex()),
                                         115,
                                         216,
                                         QStringLiteral("revalidacao_exclusao_falhou usuario=%1 motivo=%2").arg(login, message));
            return;
        }

        if (authenticatedUser.id != m_currentUser.id) {
            QMessageBox::warning(this,
                                 QStringLiteral("Aviso"),
                                 QStringLiteral("Revalidacao permitida apenas para o usuario logado."));
            UserActivityLogger::logEvent(screenCodeForAcessosTab(m_tabWidget->currentIndex()),
                                         115,
                                         216,
                                         QStringLiteral("revalidacao_exclusao_usuario_divergente usuario=%1").arg(login));
            return;
        }

        m_lastDeleteRevalidationAt = QDateTime::currentDateTime();
        m_lastDeleteRevalidationUserId = authenticatedUser.id;
        authenticated = true;
        UserActivityLogger::logEvent(screenCodeForAcessosTab(m_tabWidget->currentIndex()),
                                     115,
                                     215,
                                     QStringLiteral("revalidacao_exclusao_sucesso usuario=%1").arg(authenticatedUser.name));
        authForm->close();
    };

    authForm->show();
    authForm->raise();
    authForm->activateWindow();
    loop.exec();

    if (!authenticated) {
        errorMsg.clear();
        return false;
    }

    return true;
}

bool AcessosWidget::promptAdminRevalidation(int ownerUserId, QString &errorMsg)
{
    if (!m_currentUser.isAdmin() || ownerUserId < 0 || ownerUserId == m_currentUser.id) {
        return true;
    }

    if (canReuseAdminRevalidation()) {
        return true;
    }

    auto *authForm = new MainForm(nullptr, true);
    authForm->setAttribute(Qt::WA_DeleteOnClose);
    authForm->setWindowModality(Qt::ApplicationModal);
    authForm->setWindowTitle(QStringLiteral("Revalidar acao administrativa"));

    bool authenticated = false;
    QEventLoop loop;
    connect(authForm, &QObject::destroyed, &loop, [&loop](QObject *) {
        loop.quit();
    });

    authForm->onLogin = [this, &authenticated, authForm](const QString &login, const QString &password) {
        AuthenticatedUser authenticatedUser;
        QString errorMsg;
        const AuthLoginResult result = AuthService::entrar(login, password, authenticatedUser, &errorMsg);
        if (result != AuthLoginResult::Success) {
            const QString message = result == AuthLoginResult::IdentityConflict
                ? QStringLiteral("Conflito de identidade para este login.")
                : (result == AuthLoginResult::Error && !errorMsg.isEmpty()
                    ? errorMsg
                    : QStringLiteral("Login ou senha invalidos."));
            QMessageBox::warning(this, QStringLiteral("Aviso"), message);
            UserActivityLogger::logEvent(screenCodeForAcessosTab(m_tabWidget->currentIndex()),
                                         115,
                                         216,
                                         QStringLiteral("revalidacao_falhou usuario=%1 motivo=%2").arg(login, message));
            return;
        }

        if (authenticatedUser.id != m_currentUser.id || !authenticatedUser.isAdmin()) {
            QMessageBox::warning(this,
                                 QStringLiteral("Aviso"),
                                 QStringLiteral("Revalidacao permitida apenas para o admin logado."));
            UserActivityLogger::logEvent(screenCodeForAcessosTab(m_tabWidget->currentIndex()),
                                         115,
                                         216,
                                         QStringLiteral("revalidacao_usuario_divergente usuario=%1").arg(login));
            return;
        }

        m_lastAdminRevalidationAt = QDateTime::currentDateTime();
        m_lastAdminRevalidationUserId = authenticatedUser.id;
        authenticated = true;
        UserActivityLogger::logEvent(screenCodeForAcessosTab(m_tabWidget->currentIndex()),
                                     115,
                                     215,
                                     QStringLiteral("revalidacao_admin_sucesso usuario=%1").arg(authenticatedUser.name));
        authForm->close();
    };

    authForm->show();
    authForm->raise();
    authForm->activateWindow();
    loop.exec();

    if (!authenticated) {
        errorMsg.clear();
        return false;
    }

    return true;
}

bool AcessosWidget::adminOverrideApprovedForSelection(QTableView *tableView,
                                                      QSqlTableModel *model,
                                                      QString &errorMsg)
{
    errorMsg.clear();
    const int ownerUserId = selectedRecordOwnerId(tableView, model);
    if (!m_currentUser.isAdmin() || ownerUserId < 0 || ownerUserId == m_currentUser.id) {
        return false;
    }

    if (!promptAdminRevalidation(ownerUserId, errorMsg)) {
        return false;
    }

    return true;
}

void AcessosWidget::deleteRecordFromTable(QTableView *tableView, QSqlTableModel *model)
{
    const int id = selectedRecordId(tableView, model);
    if (id < 0) {
        return;
    }

    const int row = tableView->selectionModel()->selectedRows().first().row();
    const QSqlRecord record = model->record(row);
    const QString placa = record.value("placa").toString();
    const QString condutor = record.value("condutor").toString();
    const int ownerUserId = selectedRecordOwnerId(tableView, model);
    UserActivityLogger::logEvent(screenCodeForAcessosTab(m_tabWidget->currentIndex()),
                                 113,
                                 202,
                                 QStringLiteral("tentativa_exclusao id=%1 placa=%2 condutor=%3")
                                     .arg(QString::number(id),
                                          Validators::formatPlateDisplay(placa),
                                          condutor));

    DeleteAccessDialog dialog(this);
    dialog.setRecordSummary(
        QStringLiteral("Excluindo registro:\nPlaca: %1\nCondutor: %2")
            .arg(placa.isEmpty() ? QStringLiteral("-") : placa,
                 condutor.isEmpty() ? QStringLiteral("-") : condutor));

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    QString errorMsg;
    bool adminOverrideApproved = false;
    if (m_currentUser.isAdmin() && ownerUserId >= 0 && ownerUserId != m_currentUser.id) {
        adminOverrideApproved = adminOverrideApprovedForSelection(tableView, model, errorMsg);
        if (!errorMsg.isEmpty()) {
            UserActivityLogger::logEvent(screenCodeForAcessosTab(m_tabWidget->currentIndex()),
                                         113,
                                         217,
                                         QStringLiteral("exclusao_falhou id=%1 motivo=%2")
                                             .arg(QString::number(id), errorMsg));
            QMessageBox::warning(this, "Aviso", errorMsg);
            return;
        }
    } else {
        if (!promptDeleteRevalidation(errorMsg)) {
            return;
        }
    }

    if (!m_controller->excluirAcesso(id, dialog.reasonText(), adminOverrideApproved, errorMsg)) {
        UserActivityLogger::logEvent(screenCodeForAcessosTab(m_tabWidget->currentIndex()),
                                     113,
                                     217,
                                     QStringLiteral("exclusao_falhou id=%1 motivo=%2")
                                         .arg(QString::number(id), errorMsg));
        QMessageBox::critical(this, "Erro", "Erro ao excluir: " + errorMsg);
        return;
    }

    UserActivityLogger::logEvent(screenCodeForAcessosTab(m_tabWidget->currentIndex()),
                                 113,
                                 211,
                                 QStringLiteral("id=%1 placa=%2 condutor=%3 motivo=%4")
                                     .arg(QString::number(id),
                                          Validators::formatPlateDisplay(placa),
                                          condutor,
                                          dialog.reasonText()));

    QMessageBox::information(this,
                             QStringLiteral("Sucesso"),
                             QStringLiteral("Exclusao realizada com sucesso."));

    applyTablePresentation(m_tabEntrada->tvEntrada);
    applyTablePresentation(m_tvSaida);
    applyTablePresentation(m_tvFinalizados);
    refreshSelection(m_tabEntrada->tvEntrada);
    refreshSelection(m_tvSaida);
    refreshSelection(m_tvFinalizados);
    updateEmptyStates();
    updateActionButtons();
}

void AcessosWidget::updateEmptyStateLabel(QLabel *label, int tabIndex, int rowCount, bool hasSearch) const
{
    if (!label) {
        return;
    }

    label->setText(emptyStateText(tabIndex, hasSearch));
    label->setVisible(rowCount == 0);
}

int AcessosWidget::findColumnIndex(QTableView *tableView, const QString &fieldName) const
{
    auto *model = qobject_cast<QSqlTableModel *>(tableView->model());
    if (!model) {
        return -1;
    }

    const QSqlRecord record = model->record();
    for (int column = 0; column < record.count(); ++column) {
        if (record.fieldName(column) == fieldName) {
            return column;
        }
    }

    return -1;
}

int AcessosWidget::selectedRecordId(QTableView *tableView, QSqlTableModel *model) const
{
    if (!tableView || !model || !tableView->selectionModel() || !tableView->selectionModel()->hasSelection()) {
        return -1;
    }

    const int row = tableView->selectionModel()->selectedRows().first().row();
    return model->record(row).value("acesso_id").toInt();
}

int AcessosWidget::selectedRecordOwnerId(QTableView *tableView, QSqlTableModel *model) const
{
    if (!tableView || !model || !tableView->selectionModel() || !tableView->selectionModel()->hasSelection()) {
        return -1;
    }

    const int row = tableView->selectionModel()->selectedRows().first().row();
    const QVariant ownerValue = model->record(row).value("usuario_id");
    return ownerValue.isValid() && !ownerValue.isNull() ? ownerValue.toInt() : -1;
}

AcessoRegistroInput AcessosWidget::selectedRecordData(QTableView *tableView, QSqlTableModel *model) const
{
    AcessoRegistroInput input;
    if (!tableView || !model || !tableView->selectionModel() || !tableView->selectionModel()->hasSelection()) {
        return input;
    }

    const int row = tableView->selectionModel()->selectedRows().first().row();
    const QSqlRecord record = model->record(row);
    input.placa = record.value("placa").toString();
    input.marca = record.value("marca").toString();
    input.modelo = record.value("modelo").toString();
    input.condutor = record.value("condutor").toString();
    input.tipo = record.value("tipo").toString();
    input.veiculo = record.value("veiculo").toString();
    input.dataAcesso = QDate::fromString(record.value("data_acesso").toString(), Qt::ISODate);
    input.horaEntrada = QTime::fromString(record.value("hora_entrada").toString(), "HH:mm:ss");
    if (!input.horaEntrada.isValid()) {
        input.horaEntrada = QTime::fromString(record.value("hora_entrada").toString(), "HH:mm");
    }
    input.editarDataHoraEntrada = true;
    return input;
}

bool AcessosWidget::validateHistoricalEditDates(QTableView *tableView,
                                                QSqlTableModel *model,
                                                const AcessoRegistroInput &editedData,
                                                QString &errorMsg) const
{
    errorMsg.clear();

    if (!tableView || !model || !tableView->selectionModel() || !tableView->selectionModel()->hasSelection()) {
        return true;
    }

    if (!editedData.editarDataHoraEntrada || !editedData.dataAcesso.isValid() || !editedData.horaEntrada.isValid()) {
        return true;
    }

    const int row = tableView->selectionModel()->selectedRows().first().row();
    const QSqlRecord record = model->record(row);
    const QDate dataSaida = QDate::fromString(record.value("data_saida").toString(), Qt::ISODate);
    const QTime horaSaida = QTime::fromString(record.value("hora_saida").toString(), "HH:mm:ss");
    if (!dataSaida.isValid() || !horaSaida.isValid()) {
        return true;
    }

    const QDateTime entrada(editedData.dataAcesso, editedData.horaEntrada);
    const QDateTime saida(dataSaida, horaSaida);
    if (!entrada.isValid() || !saida.isValid()) {
        return true;
    }

    if (entrada > saida) {
        errorMsg = "A data de entrada nao pode ser maior que a data de saida.";
        return false;
    }

    return true;
}

int AcessosWidget::selectedEntradaId() const
{
    return selectedRecordId(m_tabEntrada->tvEntrada, m_controller->modelEntrada());
}

AcessoRegistroInput AcessosWidget::selectedEntradaData() const
{
    return selectedRecordData(m_tabEntrada->tvEntrada, m_controller->modelEntrada());
}
