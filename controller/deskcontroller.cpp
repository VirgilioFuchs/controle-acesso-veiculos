#include "deskcontroller.h"

#include "../services/useractivitylogger.h"
#include "../ui/Acessos/acessoswidget.h"
#include "../ui/admin/adminauditwidget.h"
#include "../ui/admin/adminuserswidget.h"
#include "../ui/inicio/initialform.h"
#include "../ui/login/mainform.h"
#include "../ui/relatorios/relatorioswidget.h"

#include <QMessageBox>

namespace {

template <typename WidgetType>
void hideAndDeleteLater(std::unique_ptr<WidgetType> &widget)
{
    if (!widget) {
        return;
    }

    widget->hide();
    auto *releasedWidget = widget.release();
    releasedWidget->deleteLater();
}

} // namespace

DeskController::DeskController(database &db)
    : m_db(db)
{}

DeskController::~DeskController() = default;

void DeskController::start()
{
    showLogin();
}

void DeskController::ensureSessionServices()
{
    if (!m_acessosController) {
        m_acessosController = std::make_shared<AcessosController>(m_currentUser);
    }

    if (!m_adminAuditService) {
        m_adminAuditService = std::make_shared<AdminAuditService>();
    }

    if (!m_adminUsersService) {
        m_adminUsersService = std::make_shared<AdminUsersService>();
    }

    if (!m_accessRevalidationService) {
        m_accessRevalidationService = std::make_shared<AccessRevalidationService>();
        m_accessRevalidationService->markValidated(m_currentUser);
    }

    if (!m_relatoriosService) {
        m_relatoriosService = std::make_shared<RelatoriosService>();
    }
}

void DeskController::destroyAuthenticatedViews()
{
    hideAndDeleteLater(acessosWidget);
    hideAndDeleteLater(relatoriosWidget);
    hideAndDeleteLater(adminUsersWidget);
    hideAndDeleteLater(adminAuditWidget);
    hideAndDeleteLater(initialForm);

    m_acessosController.reset();
    m_adminAuditService.reset();
    m_adminUsersService.reset();
    m_accessRevalidationService.reset();
    m_relatoriosService.reset();
}

void DeskController::handleLogin(const QString &login, const QString &senha)
{
    AuthenticatedUser loggedUser;
    QString errorMsg;
    const AuthLoginResult result = authService.entrar(login, senha, loggedUser, &errorMsg);
    if (result == AuthLoginResult::Success) {
        m_currentUser = loggedUser;
        UserActivityLogger::setCurrentUser(loggedUser.id, loggedUser.name);
        UserActivityLogger::logEvent(0, 102, 204, QStringLiteral("login_sucesso"));
        showMain();
        return;
    }

    if (result == AuthLoginResult::IdentityConflict) {
        UserActivityLogger::logEvent(0, 102, 205, QStringLiteral("conflito_identidade_login"));
        QMessageBox::warning(nullptr, "Erro", "Conflito de identidade para este login. Revise os usuarios cadastrados.");
        return;
    }

    if (result == AuthLoginResult::Error && !errorMsg.isEmpty()) {
        UserActivityLogger::logEvent(0, 102, 205, QStringLiteral("erro_tecnico_login"));
        QMessageBox::warning(nullptr, "Erro", errorMsg);
        return;
    }

    {
        UserActivityLogger::logEvent(0, 102, 205, QStringLiteral("login_invalido"));
        QMessageBox::warning(nullptr, "Erro", "login ou senha invalidos");
    }
}

void DeskController::handleRegister(const QString &nome, const QString &login, const QString &senha)
{
    QString errorMsg;
    const AuthRegisterResult result = authService.cadastrarUsuario(nome, login, senha, &errorMsg);
    if (result == AuthRegisterResult::Success) {
        UserActivityLogger::logEvent(1, 104, 207, QStringLiteral("cadastro_sucesso"));
        QMessageBox::information(nullptr, "Sucesso", "Cadastro realizado com sucesso!");
        return;
    }

    if (result == AuthRegisterResult::DuplicateLogin) {
        UserActivityLogger::logEvent(1, 104, 208, QStringLiteral("cadastro_login_duplicado"));
        QMessageBox::warning(nullptr, "Erro", "Ja existe um usuario com este login.");
        return;
    }

    if (result == AuthRegisterResult::InvalidLogin) {
        UserActivityLogger::logEvent(1, 104, 208, QStringLiteral("cadastro_login_invalido"));
        QMessageBox::warning(nullptr, "Erro", "Login invalido.");
        return;
    }

    {
        UserActivityLogger::logEvent(1, 104, 208, QStringLiteral("cadastro_falhou"));
        QMessageBox::warning(nullptr, "Erro", errorMsg.isEmpty() ? "Erro ao cadastrar usuario!" : errorMsg);
    }
}

void DeskController::handleLogout()
{
    UserActivityLogger::logEvent(2, 108, 206, QStringLiteral("logout"));
    UserActivityLogger::clearCurrentUser();

    m_currentUser = AuthenticatedUser();
    destroyAuthenticatedViews();
    showLogin();
}

void DeskController::showLogin()
{
    mainForm = std::make_unique<MainForm>(nullptr, true);
    mainForm->show();
    UserActivityLogger::logEvent(0, 101, 201, QStringLiteral("tela_login_aberta"));

    mainForm->onLogin = [this](const QString &login, const QString &senha) {
        handleLogin(login, senha);
    };

    mainForm->onRegister = [this](const QString &nome, const QString &login, const QString &senha) {
        handleRegister(nome, login, senha);
    };
}

void DeskController::showMain()
{
    ensureSessionServices();

    initialForm = std::make_unique<InitialForm>(m_currentUser);
    UserActivityLogger::logEvent(2, 101, 201, QStringLiteral("tela_inicial_aberta"));
    initialForm->onAcessosClicked = [this]() {
        showAcessos();
    };
    initialForm->onRelatoriosClicked = [this]() {
        showRelatorios();
    };
    initialForm->onAdminUsersClicked = [this]() {
        showAdminUsers();
    };
    initialForm->onAdminAuditClicked = [this]() {
        showAdminAudit();
    };
    initialForm->onLogoutClicked = [this]() {
        handleLogout();
    };
    initialForm->showMaximized();

    if (mainForm) {
        hideAndDeleteLater(mainForm);
    }

    if (acessosWidget) {
        acessosWidget->hide();
    }

    if (relatoriosWidget) {
        relatoriosWidget->hide();
    }

    if (adminUsersWidget) {
        adminUsersWidget->hide();
    }

    if (adminAuditWidget) {
        adminAuditWidget->hide();
    }
}

void DeskController::showAcessos()
{
    if (initialForm) {
        initialForm->hide();
    }

    if (relatoriosWidget) {
        relatoriosWidget->hide();
    }

    if (adminUsersWidget) {
        adminUsersWidget->hide();
    }

    if (adminAuditWidget) {
        adminAuditWidget->hide();
    }

    ensureAcessosWidget();
    UserActivityLogger::logEvent(3, 106, 203, QStringLiteral("navegacao_para_acessos"));
    acessosWidget->showMaximized();
    acessosWidget->raise();
    acessosWidget->activateWindow();
}

void DeskController::ensureAcessosWidget()
{
    if (acessosWidget) {
        return;
    }

    ensureSessionServices();
    acessosWidget = std::make_unique<AcessosWidget>(m_acessosController, m_currentUser, m_accessRevalidationService);
    acessosWidget->onCurrentUserChanged = [this](const AuthenticatedUser &user) {
        m_currentUser = user;
        if (m_acessosController) {
            m_acessosController->setCurrentUser(user);
        }
    };
    acessosWidget->onVoltarClicked = [this]() {
        UserActivityLogger::logEvent(2, 109, 203, QStringLiteral("retorno_de_acessos_para_inicio"));
        if (acessosWidget) {
            acessosWidget->hide();
        }
        if (initialForm) {
            initialForm->showMaximized();
        }
    };
}

void DeskController::showRelatorios()
{
    if (initialForm) {
        initialForm->hide();
    }

    if (acessosWidget) {
        acessosWidget->hide();
    }

    if (adminUsersWidget) {
        adminUsersWidget->hide();
    }

    if (adminAuditWidget) {
        adminAuditWidget->hide();
    }

    ensureRelatoriosWidget();
    UserActivityLogger::logEvent(7, 107, 203, QStringLiteral("navegacao_para_relatorios"));
    relatoriosWidget->showMaximized();
    relatoriosWidget->raise();
    relatoriosWidget->activateWindow();
}

void DeskController::ensureRelatoriosWidget()
{
    if (relatoriosWidget) {
        return;
    }

    ensureSessionServices();
    relatoriosWidget = std::make_unique<RelatoriosWidget>(m_relatoriosService);
    relatoriosWidget->onVoltarClicked = [this]() {
        UserActivityLogger::logEvent(2, 109, 203, QStringLiteral("retorno_de_relatorios_para_inicio"));
        if (relatoriosWidget) {
            relatoriosWidget->hide();
        }
        if (initialForm) {
            initialForm->showMaximized();
        }
    };
}

void DeskController::showAdminUsers()
{
    if (!m_currentUser.isAdmin()) {
        return;
    }

    if (initialForm) {
        initialForm->hide();
    }
    if (acessosWidget) {
        acessosWidget->hide();
    }
    if (relatoriosWidget) {
        relatoriosWidget->hide();
    }
    if (adminAuditWidget) {
        adminAuditWidget->hide();
    }

    ensureAdminUsersWidget();
    UserActivityLogger::logEvent(8, 117, 203, QStringLiteral("navegacao_para_admin_usuarios"));
    adminUsersWidget->showMaximized();
    adminUsersWidget->raise();
    adminUsersWidget->activateWindow();
}

void DeskController::ensureAdminUsersWidget()
{
    if (adminUsersWidget) {
        return;
    }

    ensureSessionServices();
    adminUsersWidget = std::make_unique<AdminUsersWidget>(m_currentUser, m_adminUsersService);
    adminUsersWidget->onVoltarClicked = [this]() {
        UserActivityLogger::logEvent(2, 109, 203, QStringLiteral("retorno_de_admin_usuarios_para_inicio"));
        if (adminUsersWidget) {
            adminUsersWidget->hide();
        }
        if (initialForm) {
            initialForm->showMaximized();
        }
    };
}

void DeskController::showAdminAudit()
{
    if (!m_currentUser.isAdmin()) {
        return;
    }

    if (initialForm) {
        initialForm->hide();
    }
    if (acessosWidget) {
        acessosWidget->hide();
    }
    if (relatoriosWidget) {
        relatoriosWidget->hide();
    }
    if (adminUsersWidget) {
        adminUsersWidget->hide();
    }

    ensureAdminAuditWidget();
    UserActivityLogger::logEvent(9, 118, 203, QStringLiteral("navegacao_para_admin_auditoria"));
    adminAuditWidget->showMaximized();
    adminAuditWidget->raise();
    adminAuditWidget->activateWindow();
}

void DeskController::ensureAdminAuditWidget()
{
    if (adminAuditWidget) {
        return;
    }

    ensureSessionServices();
    adminAuditWidget = std::make_unique<AdminAuditWidget>(m_currentUser, m_adminAuditService, m_adminUsersService);
    adminAuditWidget->onVoltarClicked = [this]() {
        UserActivityLogger::logEvent(2, 109, 203, QStringLiteral("retorno_de_admin_auditoria_para_inicio"));
        if (adminAuditWidget) {
            adminAuditWidget->hide();
        }
        if (initialForm) {
            initialForm->showMaximized();
        }
    };
}
