#ifndef ADMINAUDITWIDGET_H
#define ADMINAUDITWIDGET_H

#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QWidget>
#include <functional>
#include <memory>

#include "../../services/adminauditservice.h"
#include "../../services/authenticateduser.h"

class AdminUsersService;

class AdminAuditWidget : public QWidget
{
public:
    explicit AdminAuditWidget(const AuthenticatedUser &currentUser,
                              std::shared_ptr<AdminAuditService> auditService,
                              std::shared_ptr<AdminUsersService> adminUsersService = nullptr,
                              QWidget *parent = nullptr);

    std::function<void()> onVoltarClicked;

private:
    void setupUi();
    void bindExportSignals();
    void reloadData();
    void setupUserActions();
    void updateUserActionState();
    void setExportState(bool exporting, const QString &statusText = QString());
    int selectedUserId() const;
    bool deactivateSelectedUser();
    void populateDatabaseAudit();
    void populateActivityLogSelector();
    void populateActivityLog();
    void populateUsers();
    void populateCodebook();
    void exportSelectedSections();

    AuthenticatedUser m_currentUser;
    std::shared_ptr<AdminAuditService> m_auditService;
    std::shared_ptr<AdminUsersService> m_adminUsersService;
    QTableWidget *m_databaseAuditTable = nullptr;
    QTableWidget *m_activityLogTable = nullptr;
    QTableWidget *m_usersTable = nullptr;
    QTableWidget *m_codebookTable = nullptr;
    QComboBox *m_activityLogSelector = nullptr;
    QLabel *m_exportStatusLabel = nullptr;
    QPushButton *m_backButton = nullptr;
    QPushButton *m_refreshButton = nullptr;
    QPushButton *m_exportButton = nullptr;
    QPushButton *m_deactivateUserButton = nullptr;
    bool m_exportInProgress = false;
};

#endif // ADMINAUDITWIDGET_H
