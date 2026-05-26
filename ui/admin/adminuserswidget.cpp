#include "adminuserswidget.h"

#include "../../services/adminusersservice.h"
#include "../../services/useractivitylogger.h"
#include "../navigation/navigationcatalog.h"

#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QVBoxLayout>

AdminUsersWidget::AdminUsersWidget(const AuthenticatedUser &currentUser,
                                   std::shared_ptr<AdminUsersService> adminUsersService,
                                   QWidget *parent)
    : QWidget(parent)
    , m_currentUser(currentUser)
    , m_adminUsersService(adminUsersService ? std::move(adminUsersService) : std::make_shared<AdminUsersService>())
{
    Q_ASSERT(m_adminUsersService);
    setupUi();
    reloadUsers();
}

void AdminUsersWidget::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(18, 18, 18, 18);
    mainLayout->setSpacing(12);

    auto *topLayout = new QHBoxLayout();
    m_backButton = new QPushButton(QStringLiteral("Voltar"), this);
    auto *title = new QLabel(QStringLiteral("Gestao de Usuarios"), this);
    title->setStyleSheet("font-size: 22px; font-weight: 700;");
    topLayout->addWidget(m_backButton, 0, Qt::AlignLeft);
    topLayout->addStretch(1);
    topLayout->addWidget(title);
    topLayout->addStretch(1);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(5);
    m_table->setHorizontalHeaderLabels({QStringLiteral("ID"),
                                        QStringLiteral("Nome"),
                                        QStringLiteral("Login"),
                                        QStringLiteral("Perfil"),
                                        QStringLiteral("Status")});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto *formContainer = new QWidget(this);
    auto *formLayout = new QFormLayout(formContainer);
    m_nameEdit = new QLineEdit(this);
    m_loginEdit = new QLineEdit(this);
    m_passwordEdit = new QLineEdit(this);
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_roleCombo = new QComboBox(this);
    m_roleCombo->addItem(QStringLiteral("funcionario"));
    m_roleCombo->addItem(QStringLiteral("admin"));
    formLayout->addRow(QStringLiteral("Nome"), m_nameEdit);
    formLayout->addRow(QStringLiteral("Login"), m_loginEdit);
    formLayout->addRow(QStringLiteral("Senha"), m_passwordEdit);
    formLayout->addRow(QStringLiteral("Perfil"), m_roleCombo);

    auto *actionsLayout = new QHBoxLayout();
    m_createButton = new QPushButton(QStringLiteral("Criar usuario"), this);
    m_deactivateButton = new QPushButton(QStringLiteral("Desativar selecionado"), this);
    m_createButton->setObjectName(QStringLiteral("adminUsersCreateButton"));
    m_deactivateButton->setObjectName(QStringLiteral("adminUsersDeactivateButton"));
    NavigationCatalog::decorateButton(m_createButton, NavigationCatalog::adminUsersCriar());
    NavigationCatalog::decorateButton(m_deactivateButton, NavigationCatalog::adminUsersDesativar());
    actionsLayout->addWidget(m_createButton);
    actionsLayout->addWidget(m_deactivateButton);
    actionsLayout->addStretch(1);

    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(m_table, 1);
    mainLayout->addWidget(formContainer);
    mainLayout->addLayout(actionsLayout);

    connect(m_backButton, &QPushButton::clicked, this, [this]() {
        if (onVoltarClicked) {
            onVoltarClicked();
        }
    });
    connect(m_table, &QTableWidget::itemSelectionChanged, this, [this]() {
        updateActionState();
    });

    connect(m_createButton, &QPushButton::clicked, this, [this]() {
        const QString nome = m_nameEdit->text().trimmed();
        const QString login = m_loginEdit->text().trimmed();
        const QString senha = m_passwordEdit->text();
        const QString role = m_roleCombo->currentText();
        QString errorMsg;
        UserActivityLogger::logEvent(8, 119, 202, QStringLiteral("tentativa_criacao_usuario perfil=%1 login=%2").arg(role, login));

        if (nome.isEmpty() || login.isEmpty() || senha.isEmpty()) {
            UserActivityLogger::logEvent(8, 119, 208, QStringLiteral("cadastro_falhou motivo=campos_vazios login=%1 perfil=%2").arg(login, role));
            QMessageBox::warning(this, QStringLiteral("Aviso"), QStringLiteral("Preencha nome, login e senha."));
            return;
        }

        const AuthRegisterResult result = m_adminUsersService->createUser(nome, login, senha, role, &errorMsg);
        if (result == AuthRegisterResult::DuplicateLogin) {
            UserActivityLogger::logEvent(8, 119, 208, QStringLiteral("cadastro_falhou motivo=login_duplicado login=%1 perfil=%2").arg(login, role));
            QMessageBox::warning(this, QStringLiteral("Aviso"), QStringLiteral("Ja existe um usuario com este login."));
            return;
        }
        if (result == AuthRegisterResult::InvalidLogin) {
            UserActivityLogger::logEvent(8, 119, 208, QStringLiteral("cadastro_falhou motivo=login_invalido login=%1 perfil=%2").arg(login, role));
            QMessageBox::warning(this, QStringLiteral("Aviso"), QStringLiteral("Login invalido."));
            return;
        }
        if (result != AuthRegisterResult::Success) {
            UserActivityLogger::logEvent(8,
                                         119,
                                         208,
                                         QStringLiteral("cadastro_falhou motivo=%1 login=%2 perfil=%3")
                                             .arg(errorMsg.isEmpty() ? QStringLiteral("erro_desconhecido") : errorMsg)
                                             .arg(login)
                                             .arg(role));
            QMessageBox::critical(this,
                                  QStringLiteral("Erro"),
                                  errorMsg.isEmpty()
                                      ? QStringLiteral("Nao foi possivel criar o usuario.")
                                      : errorMsg);
            return;
        }

        UserActivityLogger::logEvent(8, 119, 207, QStringLiteral("admin_criou_usuario perfil=%1").arg(role));
        m_nameEdit->clear();
        m_loginEdit->clear();
        m_passwordEdit->clear();
        m_roleCombo->setCurrentIndex(0);
        reloadUsers();
    });

    connect(m_deactivateButton, &QPushButton::clicked, this, [this]() {
        QString errorMsg;
        const int userId = selectedUserId();
        UserActivityLogger::logEvent(8, 119, 202, QStringLiteral("tentativa_desativacao_usuario id=%1").arg(userId));
        const AdminUserMutationResult result = m_adminUsersService->deactivateUser(m_currentUser, userId, &errorMsg);
        if (result == AdminUserMutationResult::InvalidTarget) {
            UserActivityLogger::logEvent(8, 119, 217, QStringLiteral("desativacao_falhou motivo=sem_selecao"));
            QMessageBox::warning(this, QStringLiteral("Aviso"), QStringLiteral("Selecione um usuario."));
            return;
        }
        if (result == AdminUserMutationResult::SelfDeactivationForbidden
            || result == AdminUserMutationResult::InvalidExecutor
            || result == AdminUserMutationResult::Unauthorized) {
            UserActivityLogger::logEvent(8,
                                         119,
                                         217,
                                         QStringLiteral("desativacao_falhou id=%1 motivo=%2")
                                             .arg(QString::number(userId))
                                             .arg(errorMsg.isEmpty() ? QStringLiteral("acesso_negado") : errorMsg));
            QMessageBox::warning(this, QStringLiteral("Aviso"), errorMsg);
            return;
        }
        if (result != AdminUserMutationResult::Success) {
            UserActivityLogger::logEvent(8,
                                         119,
                                         217,
                                         QStringLiteral("desativacao_falhou id=%1 motivo=%2")
                                             .arg(QString::number(userId))
                                             .arg(errorMsg.isEmpty() ? QStringLiteral("erro_desconhecido") : errorMsg));
            QMessageBox::critical(this, QStringLiteral("Erro"), errorMsg);
            return;
        }

        UserActivityLogger::logEvent(8, 119, 211, QStringLiteral("admin_desativou_usuario id=%1").arg(userId));
        reloadUsers();
    });
}

void AdminUsersWidget::reloadUsers()
{
    QString errorMsg;
    const QList<UserListEntry> users = m_adminUsersService->loadUsers(errorMsg);
    if (!errorMsg.isEmpty()) {
        QMessageBox::critical(this, QStringLiteral("Erro"), errorMsg);
        return;
    }

    m_table->setRowCount(users.size());
    for (int row = 0; row < users.size(); ++row) {
        const UserListEntry &user = users.at(row);
        m_table->setItem(row, 0, new QTableWidgetItem(QString::number(user.id)));
        m_table->setItem(row, 1, new QTableWidgetItem(user.nome));
        m_table->setItem(row, 2, new QTableWidgetItem(user.login));
        m_table->setItem(row, 3, new QTableWidgetItem(user.role));
        m_table->setItem(row, 4, new QTableWidgetItem(user.isActive ? QStringLiteral("Ativo") : QStringLiteral("Inativo")));
    }

    if (m_table->rowCount() > 0) {
        m_table->selectRow(0);
    }

    updateActionState();
}

int AdminUsersWidget::selectedUserId() const
{
    if (!m_table || !m_table->selectionModel() || !m_table->selectionModel()->hasSelection()) {
        return -1;
    }

    const int row = m_table->selectionModel()->selectedRows().first().row();
    const auto *item = m_table->item(row, 0);
    return item ? item->text().toInt() : -1;
}

void AdminUsersWidget::updateActionState()
{
    if (!m_deactivateButton) {
        return;
    }

    QString reason;
    const AdminUserMutationResult result = m_adminUsersService->canDeactivateUser(m_currentUser, selectedUserId(), &reason);
    m_deactivateButton->setEnabled(result == AdminUserMutationResult::Success);
    m_deactivateButton->setToolTip(result == AdminUserMutationResult::Success ? QString() : reason);
}
