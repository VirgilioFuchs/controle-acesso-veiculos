#ifndef ADMINUSERSWIDGET_H
#define ADMINUSERSWIDGET_H

#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QWidget>
#include <functional>
#include <memory>

#include "../../services/authenticateduser.h"

class AdminUsersService;

class AdminUsersWidget : public QWidget
{
public:
    explicit AdminUsersWidget(const AuthenticatedUser &currentUser,
                              std::shared_ptr<AdminUsersService> adminUsersService = nullptr,
                              QWidget *parent = nullptr);

    std::function<void()> onVoltarClicked;

private:
    void setupUi();
    void reloadUsers();
    int selectedUserId() const;
    void updateActionState();

    AuthenticatedUser m_currentUser;
    QTableWidget *m_table = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QLineEdit *m_loginEdit = nullptr;
    QLineEdit *m_passwordEdit = nullptr;
    QComboBox *m_roleCombo = nullptr;
    QPushButton *m_backButton = nullptr;
    QPushButton *m_createButton = nullptr;
    QPushButton *m_deactivateButton = nullptr;
    std::shared_ptr<AdminUsersService> m_adminUsersService;
};

#endif // ADMINUSERSWIDGET_H
