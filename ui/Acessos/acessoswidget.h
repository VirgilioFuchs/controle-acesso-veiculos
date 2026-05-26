#ifndef ACESSOSWIDGET_H
#define ACESSOSWIDGET_H

#include <QDateTime>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include <QTableView>
#include <QWidget>
#include <functional>
#include <memory>

#include "../../controller/acessoscontroller.h"
#include "../../services/authenticateduser.h"
#include "../navigation/navigationcatalog.h"
#include "design/consultafiltrospanel.h"
#include "design/manualaccessdialog.h"
#include "design/tabentradadesign.h"
#include "design/topbardesign.h"

class AccessRevalidationService;
class DeleteAccessDialog;

class AcessosWidget : public QWidget
{
public:
    explicit AcessosWidget(std::shared_ptr<AcessosController> controller,
                           const AuthenticatedUser &currentUser = AuthenticatedUser(),
                           std::shared_ptr<AccessRevalidationService> accessRevalidationService = nullptr,
                           QWidget *parent = nullptr);
    ~AcessosWidget() override;

    std::function<void()> onVoltarClicked;
    std::function<void(const AuthenticatedUser &)> onCurrentUserChanged;

private:
    QWidget *createTabPage(QTableView *&tableView, QLabel *&emptyLabel);
    QPushButton *createActionButton(const NavigationCatalog::ActionSpec &spec) const;
    void setupUi();
    void setupModels();
    void setupConnections();
    void setupShortcuts();
    void configureTableView(QTableView *tableView);
    void applyTablePresentation(QTableView *tableView) const;
    void applyHiddenColumns(QTableView *tableView) const;
    void refreshSelection(QTableView *tableView) const;
    void updateEmptyStates();
    void updateActionButtons() const;
    void updateParkingAvailabilityCard();
    bool shortcutsBlocked() const;
    void releaseEditableFocus();
    void triggerInsertAction();
    void triggerAlterAction();
    void triggerDeleteAction();
    void triggerConcluirSaidaAction();
    void triggerTabSwitch(int tabIndex);
    void alterRecordFromTable(QTableView *tableView, QSqlTableModel *model, int targetTabIndex);
    void deleteRecordFromTable(QTableView *tableView, QSqlTableModel *model);
    bool promptAccessRevalidation(const QString &actionLabel, QString &errorMsg);
    bool canReuseDeleteRevalidation() const;
    bool promptDeleteRevalidation(QString &errorMsg);
    bool canReuseAdminRevalidation() const;
    bool promptAdminRevalidation(int ownerUserId, QString &errorMsg);
    bool adminOverrideApprovedForSelection(QTableView *tableView, QSqlTableModel *model, QString &errorMsg);
    QString emptyStateText(int tabIndex, bool hasSearch) const;
    void updateEmptyStateLabel(QLabel *label, int tabIndex, int rowCount, bool hasSearch) const;
    int findColumnIndex(QTableView *tableView, const QString &fieldName) const;
    int selectedRecordId(QTableView *tableView, QSqlTableModel *model) const;
    int selectedRecordOwnerId(QTableView *tableView, QSqlTableModel *model) const;
    AcessoRegistroInput selectedRecordData(QTableView *tableView, QSqlTableModel *model) const;
    bool validateHistoricalEditDates(QTableView *tableView,
                                     QSqlTableModel *model,
                                     const AcessoRegistroInput &editedData,
                                     QString &errorMsg) const;
    int selectedEntradaId() const;
    AcessoRegistroInput selectedEntradaData() const;

    std::shared_ptr<AcessosController> m_controller;
    std::shared_ptr<AccessRevalidationService> m_accessRevalidationService;

    TopBarDesign *m_topBar;
    QTabWidget *m_tabWidget;
    TabEntradaDesign *m_tabEntrada;
    ConsultaFiltrosPanel *m_filterEntrada;

    QWidget *m_tabSaida;
    QTableView *m_tvSaida;
    QLabel *m_lblNenhumVeiculoSaida;
    QPushButton *m_btnAlterarSaida;
    QPushButton *m_btnExcluirSaida;
    ConsultaFiltrosPanel *m_filterSaida;

    QWidget *m_tabFinalizados;
    QTableView *m_tvFinalizados;
    QLabel *m_lblNenhumVeiculoFinalizado;
    QPushButton *m_btnAlterarFinalizados;
    QPushButton *m_btnExcluirFinalizados;
    ConsultaFiltrosPanel *m_filterFinalizados;

    AuthenticatedUser m_currentUser;
    QDateTime m_lastDeleteRevalidationAt;
    int m_lastDeleteRevalidationUserId;
    QDateTime m_lastAdminRevalidationAt;
    int m_lastAdminRevalidationUserId;
};

#endif // ACESSOSWIDGET_H
