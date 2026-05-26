#ifndef INITIALFORM_H
#define INITIALFORM_H

#include <QMainWindow>
#include <QToolButton>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <functional>

#include "../../services/authenticateduser.h"

class InitialForm : public QMainWindow
{
public:
    explicit InitialForm(const AuthenticatedUser &user, QWidget *parent = nullptr);
    ~InitialForm();

    std::function<void()> onAcessosClicked;
    std::function<void()> onRelatoriosClicked;
    std::function<void()> onAdminUsersClicked;
    std::function<void()> onAdminAuditClicked;
    std::function<void()> onLogoutClicked;

private:
    void setupUi(const AuthenticatedUser &user);
    void openAcessos();
    void openRelatorios();
    void openAdminUsers();
    void openAdminAudit();
    void logout();
    
    QLabel *lblUserName;
    QToolButton *btnLogout;
    QToolButton *btnAcessos;
    QToolButton *btnRelatorios;
    QToolButton *btnAdminUsers = nullptr;
    QToolButton *btnAdminAudit = nullptr;
};

#endif // INITIALFORM_H
