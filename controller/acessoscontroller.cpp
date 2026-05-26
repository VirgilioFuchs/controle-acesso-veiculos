#include "acessoscontroller.h"

#include "../models/acessostablemodel.h"
#include "../repositories/acessosrepository.h"

#include <QSqlRecord>

AcessosController::AcessosController(const AuthenticatedUser &currentUser, QObject *parent)
    : QObject(parent)
    , m_modelEntrada(new AcessosTableModel(this))
    , m_modelSaida(new AcessosTableModel(this))
    , m_modelFinalizados(new AcessosTableModel(this))
    , m_currentUser(currentUser)
{
}

AcessosController::~AcessosController() = default;

QSqlTableModel *AcessosController::modelEntrada() const { return m_modelEntrada; }
QSqlTableModel *AcessosController::modelSaida() const { return m_modelSaida; }
QSqlTableModel *AcessosController::modelFinalizados() const { return m_modelFinalizados; }
QStringList AcessosController::condutorSuggestions() const { return AcessosRepository::listarCondutoresAtivos(); }
QStringList AcessosController::placaSuggestions() const { return AcessosRepository::listarPlacasAtivas(); }
int AcessosController::currentUserId() const { return m_currentUser.id; }
QString AcessosController::currentUserName() const { return m_currentUser.name; }
AuthenticatedUser AcessosController::currentUser() const { return m_currentUser; }
void AcessosController::setCurrentUser(const AuthenticatedUser &currentUser)
{
    m_currentUser = currentUser;
}
VagasDisponiveisSnapshot AcessosController::disponibilidadeVagas() const
{
    return AcessosRepository::carregarDisponibilidadeVagas();
}

void AcessosController::updateFilters(const AcessosConsultaFilters &filters, int tabIndex)
{
    if (tabIndex == 0) {
        m_filtersEntrada = filters;
    } else if (tabIndex == 1) {
        m_filtersSaida = filters;
    } else {
        m_filtersFinalizados = filters;
    }
    refreshModelForTab(tabIndex);
}

void AcessosController::updateFilters(const QString &search, int tabIndex)
{
    AcessosConsultaFilters filters;
    filters.legacySearch = search;
    updateFilters(filters, tabIndex);
}

bool AcessosController::inserirAcesso(const AcessoRegistroInput &input, QString &errorMsg)
{
    if (!AcessosRepository::inserirAcesso(input, m_currentUser, errorMsg)) {
        return false;
    }

    refreshAllModels();
    return true;
}

bool AcessosController::excluirAcesso(int id, const QString &motivo, bool adminOverrideApproved, QString &errorMsg)
{
    if (!AcessosRepository::excluirAcesso(id, motivo, m_currentUser, adminOverrideApproved, errorMsg)) {
        return false;
    }

    refreshAllModels();
    return true;
}

bool AcessosController::concluirSaida(int id, bool adminOverrideApproved, QString &errorMsg)
{
    if (!AcessosRepository::concluirSaida(id, m_currentUser, adminOverrideApproved, errorMsg)) {
        return false;
    }

    refreshAllModels();
    return true;
}

bool AcessosController::alterarAcesso(int id,
                                      const AcessoRegistroInput &input,
                                      bool adminOverrideApproved,
                                      QString &errorMsg)
{
    if (!AcessosRepository::alterarAcesso(id, input, m_currentUser, adminOverrideApproved, errorMsg)) {
        return false;
    }

    refreshAllModels();
    return true;
}

void AcessosController::ensureTabLoaded(int tabIndex)
{
    if (isTabLoaded(tabIndex)) {
        return;
    }

    refreshModelForTab(tabIndex);
}

void AcessosController::refreshAllModels()
{
    refreshModelForTab(0);
    refreshModelForTab(1);
    refreshModelForTab(2);
}

void AcessosController::refreshModelForTab(int tabIndex)
{
    if (tabIndex == 0) {
        AcessosRepository::carregarModeloEntrada(m_modelEntrada, m_filtersEntrada);
        applyHeaders(m_modelEntrada);
        setTabLoaded(tabIndex, true);
        return;
    }

    if (tabIndex == 1) {
        AcessosRepository::carregarModeloSaida(m_modelSaida, m_filtersSaida);
        applyHeaders(m_modelSaida);
        setTabLoaded(tabIndex, true);
        return;
    }

    AcessosRepository::carregarModeloFinalizados(m_modelFinalizados, m_filtersFinalizados);
    applyHeaders(m_modelFinalizados);
    setTabLoaded(tabIndex, true);
}

void AcessosController::applyHeaders(AcessosTableModel *model) const
{
    if (!model) {
        return;
    }

    const QSqlRecord record = model->record();
    for (int section = 0; section < record.count(); ++section) {
        model->setHeaderData(section, Qt::Horizontal, model->headerData(section, Qt::Horizontal));
    }
}

bool AcessosController::isTabLoaded(int tabIndex) const
{
    if (tabIndex == 0) {
        return m_loadedEntrada;
    }
    if (tabIndex == 1) {
        return m_loadedSaida;
    }
    return m_loadedFinalizados;
}

void AcessosController::setTabLoaded(int tabIndex, bool loaded)
{
    if (tabIndex == 0) {
        m_loadedEntrada = loaded;
        return;
    }
    if (tabIndex == 1) {
        m_loadedSaida = loaded;
        return;
    }
    m_loadedFinalizados = loaded;
}

