#include "adminauditwidget.h"

#include "exportselectiondialog.h"

#include "../../services/adminusersservice.h"
#include "../../services/useractivitylogger.h"
#include "../navigation/navigationcatalog.h"

#include <QComboBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QCoreApplication>
#include <QFileInfo>
#include <QSignalBlocker>
#include <QSplitter>
#include <QThread>
#include <QVBoxLayout>
#include <QtGlobal>

namespace {

void configureTable(QTableWidget *table)
{
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
}

QTableWidgetItem *makeItem(const QString &text)
{
    auto *item = new QTableWidgetItem(text);
    item->setFlags(item->flags() & ~Qt::ItemIsEditable);
    return item;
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

AdminAuditWidget::AdminAuditWidget(const AuthenticatedUser &currentUser,
                                   std::shared_ptr<AdminAuditService> auditService,
                                   std::shared_ptr<AdminUsersService> adminUsersService,
                                   QWidget *parent)
    : QWidget(parent)
    , m_currentUser(currentUser)
    , m_auditService(auditService)
    , m_adminUsersService(adminUsersService ? std::move(adminUsersService) : std::make_shared<AdminUsersService>())
{
    Q_ASSERT(m_auditService);
    Q_ASSERT(m_adminUsersService);
    setupUi();
    bindExportSignals();
    reloadData();
}

void AdminAuditWidget::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(18, 18, 18, 18);
    mainLayout->setSpacing(12);

    auto *topLayout = new QHBoxLayout();
    m_backButton = new QPushButton(QStringLiteral("Voltar"), this);
    m_refreshButton = new QPushButton(QStringLiteral("Atualizar"), this);
    m_exportButton = new QPushButton(QStringLiteral("Exportar"), this);
    m_refreshButton->setObjectName(QStringLiteral("adminAuditRefreshButton"));
    m_exportButton->setObjectName(QStringLiteral("adminAuditExportButton"));
    NavigationCatalog::decorateButton(m_refreshButton, NavigationCatalog::adminAuditAtualizar());
    NavigationCatalog::decorateButton(m_exportButton, NavigationCatalog::adminAuditExportar());
    m_activityLogSelector = new QComboBox(this);
    m_exportStatusLabel = new QLabel(this);
    m_exportStatusLabel->setObjectName(QStringLiteral("adminAuditExportStatusLabel"));
    auto *title = new QLabel(QStringLiteral("Auditoria Administrativa"), this);
    title->setStyleSheet("font-size: 22px; font-weight: 700;");
    topLayout->addWidget(m_backButton);
    topLayout->addWidget(m_refreshButton);
    topLayout->addWidget(m_exportButton);
    topLayout->addWidget(m_exportStatusLabel);
    topLayout->addWidget(new QLabel(QStringLiteral("Log:"), this));
    topLayout->addWidget(m_activityLogSelector);
    topLayout->addStretch(1);
    topLayout->addWidget(title);

    auto *mainSplitter = new QSplitter(Qt::Vertical, this);
    auto *topSplitter = new QSplitter(Qt::Horizontal, mainSplitter);
    auto *bottomSplitter = new QSplitter(Qt::Horizontal, mainSplitter);

    m_databaseAuditTable = new QTableWidget(this);
    m_databaseAuditTable->setObjectName(QStringLiteral("adminAuditDatabaseTable"));
    m_databaseAuditTable->setColumnCount(6);
    m_databaseAuditTable->setHorizontalHeaderLabels({
        QStringLiteral("Data"),
        QStringLiteral("Hora"),
        QStringLiteral("Entrada cadastrada por"),
        QStringLiteral("Saida/acao executada por"),
        QStringLiteral("Acao"),
        QStringLiteral("Resumo")
    });
    configureTable(m_databaseAuditTable);
    m_databaseAuditTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_databaseAuditTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_databaseAuditTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_databaseAuditTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_databaseAuditTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_databaseAuditTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);

    m_activityLogTable = new QTableWidget(this);
    m_activityLogTable->setColumnCount(9);
    m_activityLogTable->setHorizontalHeaderLabels({
        QStringLiteral("Timestamp"),
        QStringLiteral("Seq"),
        QStringLiteral("Sessao"),
        QStringLiteral("Usuario"),
        QStringLiteral("Tela"),
        QStringLiteral("Componente"),
        QStringLiteral("Acao"),
        QStringLiteral("Detalhes"),
        QStringLiteral("Codigo")
    });
    configureTable(m_activityLogTable);
    m_activityLogTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_activityLogTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_activityLogTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_activityLogTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_activityLogTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_activityLogTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    m_activityLogTable->horizontalHeader()->setSectionResizeMode(6, QHeaderView::ResizeToContents);
    m_activityLogTable->horizontalHeader()->setSectionResizeMode(7, QHeaderView::Stretch);
    m_activityLogTable->horizontalHeader()->setSectionResizeMode(8, QHeaderView::ResizeToContents);

    m_usersTable = new QTableWidget(this);
    m_usersTable->setColumnCount(5);
    m_usersTable->setHorizontalHeaderLabels({
        QStringLiteral("ID"),
        QStringLiteral("Nome"),
        QStringLiteral("Login"),
        QStringLiteral("Perfil"),
        QStringLiteral("Status")
    });
    configureTable(m_usersTable);
    m_usersTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_usersTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_usersTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_usersTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_usersTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);

    auto *usersActionsLayout = new QHBoxLayout();
    m_deactivateUserButton = new QPushButton(QStringLiteral("Desativar selecionado"), this);
    NavigationCatalog::decorateButton(m_deactivateUserButton, NavigationCatalog::adminAuditDesativar());
    usersActionsLayout->addWidget(m_deactivateUserButton);
    usersActionsLayout->addStretch(1);

    m_codebookTable = new QTableWidget(this);
    m_codebookTable->setColumnCount(3);
    m_codebookTable->setHorizontalHeaderLabels({
        QStringLiteral("Secao"),
        QStringLiteral("Numero"),
        QStringLiteral("Descricao")
    });
    configureTable(m_codebookTable);
    m_codebookTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_codebookTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_codebookTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);

    topSplitter->addWidget(m_databaseAuditTable);
    topSplitter->addWidget(m_activityLogTable);
    topSplitter->setStretchFactor(0, 1);
    topSplitter->setStretchFactor(1, 1);

    bottomSplitter->addWidget(m_codebookTable);
    bottomSplitter->addWidget(m_usersTable);
    bottomSplitter->setStretchFactor(0, 1);
    bottomSplitter->setStretchFactor(1, 1);

    mainSplitter->addWidget(topSplitter);
    mainSplitter->addWidget(bottomSplitter);
    mainSplitter->setStretchFactor(0, 3);
    mainSplitter->setStretchFactor(1, 2);

    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(mainSplitter, 1);
    mainLayout->addLayout(usersActionsLayout);

    connect(m_backButton, &QPushButton::clicked, this, [this]() {
        if (onVoltarClicked) {
            onVoltarClicked();
        }
    });
    connect(m_refreshButton, &QPushButton::clicked, this, [this]() {
        UserActivityLogger::logEvent(9, 120, 214, QStringLiteral("admin_atualizou_auditoria"));
        reloadData();
    });
    connect(m_activityLogSelector,
            qOverload<int>(&QComboBox::currentIndexChanged),
            this,
            [this](int) {
                populateActivityLog();
            });
    connect(m_exportButton, &QPushButton::clicked, this, [this]() {
        exportSelectedSections();
    });
    connect(m_deactivateUserButton, &QPushButton::clicked, this, [this]() {
        const int userId = selectedUserId();
        UserActivityLogger::logEvent(9, 120, 202, QStringLiteral("tentativa_desativacao_usuario id=%1").arg(userId));
        if (!deactivateSelectedUser()) {
            return;
        }

        UserActivityLogger::logEvent(9,
                                     120,
                                     211,
                                     QStringLiteral("admin_desativou_usuario id=%1").arg(userId));
        reloadData();
    });
    connect(m_usersTable, &QTableWidget::itemSelectionChanged, this, [this]() {
        updateUserActionState();
    });

    setupUserActions();
    setExportState(false);
}

void AdminAuditWidget::bindExportSignals()
{
    connect(m_auditService.get(), &AdminAuditService::exportStarted, this, [this]() {
        setExportState(true, QStringLiteral("Exportando..."));
    });

    connect(m_auditService.get(), &AdminAuditService::exportFinished, this, [this](const QString &filePath) {
        setExportState(false);
        UserActivityLogger::logEvent(9,
                                     120,
                                     207,
                                     QStringLiteral("admin_exportou_auditoria arquivo=%1 formato=%2")
                                         .arg(UserActivityLogger::fileLabel(filePath), QFileInfo(filePath).suffix().toLower()));
        QMessageBox::information(this, QStringLiteral("Exportacao"), QStringLiteral("Arquivo gerado em:\n%1").arg(filePath));
    });

    connect(m_auditService.get(), &AdminAuditService::exportFailed, this, [this](const QString &errorMsg) {
        setExportState(false);
        UserActivityLogger::logEvent(9,
                                     120,
                                     217,
                                     QStringLiteral("exportacao_auditoria_falhou motivo=%1")
                                         .arg(errorMsg.isEmpty() ? QStringLiteral("erro_desconhecido") : errorMsg));
        if (errorMsg == QStringLiteral("Nenhum dado encontrado para o dia/periodo informado.")) {
            QMessageBox::information(this, QStringLiteral("Exportacao"), errorMsg);
            return;
        }

        QMessageBox::critical(this,
                              QStringLiteral("Erro"),
                              errorMsg.isEmpty()
                                  ? QStringLiteral("Nao foi possivel gerar a exportacao.")
                                  : errorMsg);
    });
}

void AdminAuditWidget::reloadData()
{
    ensureUiThread("AdminAuditWidget::reloadData");
    populateDatabaseAudit();
    populateActivityLogSelector();
    populateActivityLog();
    populateUsers();
    populateCodebook();
    updateUserActionState();
}

void AdminAuditWidget::setupUserActions()
{
    if (m_usersTable) {
        m_usersTable->setObjectName(QStringLiteral("adminAuditUsersTable"));
    }
    if (m_deactivateUserButton) {
        m_deactivateUserButton->setObjectName(QStringLiteral("adminAuditDeactivateUserButton"));
    }
}

void AdminAuditWidget::setExportState(bool exporting, const QString &statusText)
{
    m_exportInProgress = exporting;
    if (m_exportButton) {
        m_exportButton->setEnabled(!exporting);
        m_exportButton->setText(exporting
                                    ? QStringLiteral("Exportando...")
                                    : NavigationCatalog::buttonText(NavigationCatalog::adminAuditExportar()));
    }
    if (m_exportStatusLabel) {
        m_exportStatusLabel->setText(statusText);
        m_exportStatusLabel->setVisible(!statusText.isEmpty());
    }
}

void AdminAuditWidget::updateUserActionState()
{
    if (!m_deactivateUserButton) {
        return;
    }

    const int userId = selectedUserId();
    QString reason;
    const AdminUserMutationResult result = m_adminUsersService->canDeactivateUser(m_currentUser, userId, &reason);
    m_deactivateUserButton->setEnabled(result == AdminUserMutationResult::Success);
    m_deactivateUserButton->setToolTip(result == AdminUserMutationResult::Success ? QString() : reason);
}

int AdminAuditWidget::selectedUserId() const
{
    if (!m_usersTable || !m_usersTable->selectionModel() || !m_usersTable->selectionModel()->hasSelection()) {
        return -1;
    }

    const int row = m_usersTable->selectionModel()->selectedRows().first().row();
    const auto *item = m_usersTable->item(row, 0);
    return item ? item->text().toInt() : -1;
}

bool AdminAuditWidget::deactivateSelectedUser()
{
    const int userId = selectedUserId();
    QString errorMsg;
    const AdminUserMutationResult result = m_adminUsersService->deactivateUser(m_currentUser, userId, &errorMsg);
    if (result == AdminUserMutationResult::InvalidTarget) {
        UserActivityLogger::logEvent(9, 120, 217, QStringLiteral("desativacao_falhou motivo=sem_selecao"));
        QMessageBox::warning(this, QStringLiteral("Aviso"), QStringLiteral("Selecione um usuario."));
        return false;
    }
    if (result == AdminUserMutationResult::SelfDeactivationForbidden
        || result == AdminUserMutationResult::InvalidExecutor
        || result == AdminUserMutationResult::Unauthorized) {
        UserActivityLogger::logEvent(9,
                                     120,
                                     217,
                                     QStringLiteral("desativacao_falhou id=%1 motivo=%2")
                                         .arg(QString::number(userId))
                                         .arg(errorMsg.isEmpty() ? QStringLiteral("acesso_negado") : errorMsg));
        QMessageBox::warning(this, QStringLiteral("Aviso"), errorMsg);
        return false;
    }
    if (result != AdminUserMutationResult::Success) {
        UserActivityLogger::logEvent(9,
                                     120,
                                     217,
                                     QStringLiteral("desativacao_falhou id=%1 motivo=%2")
                                         .arg(QString::number(userId))
                                         .arg(errorMsg.isEmpty() ? QStringLiteral("erro_desconhecido") : errorMsg));
        QMessageBox::critical(this, QStringLiteral("Erro"), errorMsg);
        return false;
    }

    return true;
}

void AdminAuditWidget::populateDatabaseAudit()
{
    QString errorMsg;
    const AcessoAuditoriaEntries entries = m_auditService->loadDatabaseAudit(errorMsg);
    if (!errorMsg.isEmpty()) {
        m_databaseAuditTable->setRowCount(1);
        m_databaseAuditTable->setItem(0, 0, makeItem(QStringLiteral("Erro")));
        m_databaseAuditTable->setItem(0, 5, makeItem(errorMsg));
        return;
    }

    m_databaseAuditTable->setRowCount(entries.size());
    for (int row = 0; row < entries.size(); ++row) {
        const auto &entry = entries.at(row);
        m_databaseAuditTable->setItem(row, 0, makeItem(entry.dataEvento.isValid() ? entry.dataEvento.toString(QStringLiteral("dd/MM/yyyy")) : QString()));
        m_databaseAuditTable->setItem(row, 1, makeItem(entry.horaEvento.isValid() ? entry.horaEvento.toString(QStringLiteral("HH:mm:ss")) : QString()));
        m_databaseAuditTable->setItem(row, 2, makeItem(entry.adicionadoPor));
        m_databaseAuditTable->setItem(row, 3, makeItem(entry.ator));
        m_databaseAuditTable->setItem(row, 4, makeItem(entry.acao));
        m_databaseAuditTable->setItem(row, 5, makeItem(entry.resumo));
    }
}

void AdminAuditWidget::populateActivityLogSelector()
{
    const QString currentPath = m_activityLogSelector->currentData().toString();
    const QStringList files = m_auditService->availableActivityLogFiles();

    QSignalBlocker blocker(m_activityLogSelector);
    m_activityLogSelector->clear();

    for (const QString &filePath : files) {
        m_activityLogSelector->addItem(m_auditService->activityLogLabel(filePath), filePath);
    }

    const int preferredIndex = currentPath.isEmpty() ? -1 : m_activityLogSelector->findData(currentPath);
    if (preferredIndex >= 0) {
        m_activityLogSelector->setCurrentIndex(preferredIndex);
    } else if (m_activityLogSelector->count() > 0) {
        m_activityLogSelector->setCurrentIndex(0);
    }

    m_activityLogSelector->setEnabled(m_activityLogSelector->count() > 0);
}

void AdminAuditWidget::populateActivityLog()
{
    const QString selectedPath = m_activityLogSelector->currentData().toString();
    if (selectedPath.isEmpty()) {
        m_activityLogTable->setRowCount(1);
        m_activityLogTable->setItem(0, 0, makeItem(QStringLiteral("Sem logs")));
        m_activityLogTable->setItem(0, 7, makeItem(QStringLiteral("Nenhum arquivo diario encontrado.")));
        return;
    }

    QString errorMsg;
    const QList<AdminAuditActivityLogEntry> lines = m_auditService->loadActivityLog(selectedPath, errorMsg);
    if (!errorMsg.isEmpty()) {
        m_activityLogTable->setRowCount(1);
        m_activityLogTable->setItem(0, 0, makeItem(QStringLiteral("Erro")));
        m_activityLogTable->setItem(0, 7, makeItem(errorMsg));
        return;
    }

    m_activityLogTable->setRowCount(lines.size());
    for (int row = 0; row < lines.size(); ++row) {
        const AdminAuditActivityLogEntry &entry = lines.at(row);
        m_activityLogTable->setItem(row, 0, makeItem(entry.timestamp));
        m_activityLogTable->setItem(row, 1, makeItem(entry.sequence));
        m_activityLogTable->setItem(row, 2, makeItem(entry.sessionId));
        m_activityLogTable->setItem(row, 3, makeItem(entry.user));
        m_activityLogTable->setItem(row, 4, makeItem(entry.screen));
        m_activityLogTable->setItem(row, 5, makeItem(entry.component));
        m_activityLogTable->setItem(row, 6, makeItem(entry.action));
        m_activityLogTable->setItem(row, 7, makeItem(entry.details));
        m_activityLogTable->setItem(row, 8, makeItem(entry.code));
    }
}

void AdminAuditWidget::populateUsers()
{
    QString errorMsg;
    const QList<UserListEntry> users = m_adminUsersService->loadUsers(errorMsg);
    if (!errorMsg.isEmpty()) {
        m_usersTable->setRowCount(1);
        m_usersTable->setItem(0, 0, makeItem(QStringLiteral("Erro")));
        m_usersTable->setItem(0, 1, makeItem(errorMsg));
        return;
    }

    m_usersTable->setRowCount(users.size());
    for (int row = 0; row < users.size(); ++row) {
        const UserListEntry &user = users.at(row);
        m_usersTable->setItem(row, 0, makeItem(QString::number(user.id)));
        m_usersTable->setItem(row, 1, makeItem(user.nome));
        m_usersTable->setItem(row, 2, makeItem(user.login));
        m_usersTable->setItem(row, 3, makeItem(user.role));
        m_usersTable->setItem(row, 4, makeItem(user.isActive ? QStringLiteral("Ativo") : QStringLiteral("Inativo")));
    }
}

void AdminAuditWidget::populateCodebook()
{
    QString errorMsg;
    const QList<AdminAuditCodebookRow> rows = m_auditService->loadCodebook(errorMsg);
    if (!errorMsg.isEmpty()) {
        m_codebookTable->setRowCount(1);
        m_codebookTable->setItem(0, 0, makeItem(QStringLiteral("Erro")));
        m_codebookTable->setItem(0, 2, makeItem(errorMsg));
        return;
    }

    m_codebookTable->setRowCount(rows.size());
    for (int row = 0; row < rows.size(); ++row) {
        const AdminAuditCodebookRow &item = rows.at(row);
        m_codebookTable->setItem(row, 0, makeItem(item.section));
        m_codebookTable->setItem(row, 1, makeItem(item.code));
        m_codebookTable->setItem(row, 2, makeItem(item.label));
    }
}

void AdminAuditWidget::exportSelectedSections()
{
    if (m_exportInProgress) {
        QMessageBox::information(this, QStringLiteral("Exportacao"), QStringLiteral("Ja existe uma exportacao em andamento."));
        return;
    }

    ExportSelectionDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    if (!dialog.includeUsers() && !dialog.includeDatabaseAudit() && !dialog.includeActivityLog()) {
        QMessageBox::warning(this, QStringLiteral("Aviso"), QStringLiteral("Selecione ao menos um bloco."));
        return;
    }

    const QDate startDate = dialog.startDate();
    const QDate endDate = dialog.endDate();
    if (!startDate.isValid() || !endDate.isValid() || startDate > endDate) {
        QMessageBox::warning(this, QStringLiteral("Aviso"), QStringLiteral("Informe um intervalo de datas valido."));
        return;
    }

    AdminAuditExportRequest request;
    request.currentUser = m_currentUser;
    request.includeUsers = dialog.includeUsers();
    request.includeDatabaseAudit = dialog.includeDatabaseAudit();
    request.includeActivityLog = dialog.includeActivityLog();
    request.startDate = startDate;
    request.endDate = endDate;
    switch (dialog.exportFormat()) {
    case ExportSelectionDialog::ExportFormat::Pdf:
        request.format = AdminAuditExportRequest::Format::Pdf;
        break;
    case ExportSelectionDialog::ExportFormat::Xlsx:
        request.format = AdminAuditExportRequest::Format::Xlsx;
        break;
    default:
        request.format = AdminAuditExportRequest::Format::Csv;
        break;
    }

    QString errorMsg;
    if (!m_auditService->startExport(request, errorMsg)) {
        if (errorMsg == QStringLiteral("Nenhum dado encontrado para o dia/periodo informado.")) {
            QMessageBox::information(this, QStringLiteral("Exportacao"), errorMsg);
            return;
        }

        QMessageBox::critical(this,
                              QStringLiteral("Erro"),
                              errorMsg.isEmpty()
                                  ? QStringLiteral("Nao foi possivel gerar a exportacao.")
                                  : errorMsg);
        return;
    }
}
