#ifndef ACESSOSCONTROLLER_H
#define ACESSOSCONTROLLER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QSqlTableModel>

#include "../services/acessoregistroinput.h"
#include "../services/acessosconsultafilters.h"
#include "../services/authenticateduser.h"
#include "../repositories/acessosrepository.h"

class AcessosTableModel;

class AcessosController : public QObject
{
public:
    explicit AcessosController(const AuthenticatedUser &currentUser = AuthenticatedUser(),
                               QObject *parent = nullptr);
    ~AcessosController() override;

    QSqlTableModel *modelEntrada() const;
    QSqlTableModel *modelSaida() const;
    QSqlTableModel *modelFinalizados() const;
    QStringList condutorSuggestions() const;
    QStringList placaSuggestions() const;
    int currentUserId() const;
    QString currentUserName() const;
    AuthenticatedUser currentUser() const;
    void setCurrentUser(const AuthenticatedUser &currentUser);
    VagasDisponiveisSnapshot disponibilidadeVagas() const;

    void updateFilters(const AcessosConsultaFilters &filters, int tabIndex);
    void updateFilters(const QString &search, int tabIndex);

    bool inserirAcesso(const AcessoRegistroInput &input, QString &errorMsg);
    bool excluirAcesso(int id, const QString &motivo, bool adminOverrideApproved, QString &errorMsg);
    bool concluirSaida(int id, bool adminOverrideApproved, QString &errorMsg);
    bool alterarAcesso(int id, const AcessoRegistroInput &input, bool adminOverrideApproved, QString &errorMsg);
    void ensureTabLoaded(int tabIndex);

private:
    void refreshAllModels();
    void refreshModelForTab(int tabIndex);
    void applyHeaders(AcessosTableModel *model) const;
    bool isTabLoaded(int tabIndex) const;
    void setTabLoaded(int tabIndex, bool loaded);

    AcessosTableModel *m_modelEntrada;
    AcessosTableModel *m_modelSaida;
    AcessosTableModel *m_modelFinalizados;

    AcessosConsultaFilters m_filtersEntrada;
    AcessosConsultaFilters m_filtersSaida;
    AcessosConsultaFilters m_filtersFinalizados;

    AuthenticatedUser m_currentUser;
    bool m_loadedEntrada = false;
    bool m_loadedSaida = false;
    bool m_loadedFinalizados = false;
};

#endif // ACESSOSCONTROLLER_H
