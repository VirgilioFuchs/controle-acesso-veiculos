#ifndef DESKCONTROLLER_H
#define DESKCONTROLLER_H

#include <QString>
#include <memory>

#include "acessoscontroller.h"
#include "../database/database.h"
#include "../services/adminauditservice.h"
#include "../services/adminusersservice.h"
#include "../services/accessrevalidationservice.h"
#include "../services/authenticateduser.h"
#include "../services/authservice.h"
#include "../services/relatoriosservice.h"

class MainForm;
class InitialForm;
class AcessosWidget;
class RelatoriosWidget;
class AdminUsersWidget;
class AdminAuditWidget;

class DeskController
{
public:
    explicit DeskController(database &db);
    ~DeskController();

    void start();

private:
    void ensureSessionServices();
    void handleLogout();
    void destroyAuthenticatedViews();
    void showLogin();
    void showMain();
    void showAcessos();
    void ensureAcessosWidget();
    void showRelatorios();
    void ensureRelatoriosWidget();
    void showAdminUsers();
    void ensureAdminUsersWidget();
    void showAdminAudit();
    void ensureAdminAuditWidget();
    void handleLogin(const QString &login, const QString &senha);
    void handleRegister(const QString &nome, const QString &login, const QString &senha);

    std::unique_ptr<MainForm> mainForm;
    std::unique_ptr<InitialForm> initialForm;
    std::unique_ptr<AcessosWidget> acessosWidget;
    std::unique_ptr<RelatoriosWidget> relatoriosWidget;
    std::unique_ptr<AdminUsersWidget> adminUsersWidget;
    std::unique_ptr<AdminAuditWidget> adminAuditWidget;
    std::shared_ptr<AcessosController> m_acessosController;
    std::shared_ptr<AdminAuditService> m_adminAuditService;
    std::shared_ptr<AdminUsersService> m_adminUsersService;
    std::shared_ptr<AccessRevalidationService> m_accessRevalidationService;
    std::shared_ptr<RelatoriosService> m_relatoriosService;

    AuthService authService;
    database &m_db;
    AuthenticatedUser m_currentUser;
};

#endif // DESKCONTROLLER_H
