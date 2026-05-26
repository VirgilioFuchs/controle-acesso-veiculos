#ifndef ACESSOSREPOSITORY_H
#define ACESSOSREPOSITORY_H

#include <QSqlTableModel>
#include <QString>
#include <QStringList>

#include "../services/acessoregistroinput.h"
#include "../services/acessoauditoriaentry.h"
#include "../services/acessosconsultafilters.h"
#include "../services/authenticateduser.h"

struct VagasDisponiveisSnapshot
{
    int capacidadeCarroVan = 100;
    int capacidadeMoto = 20;
    int ocupadasCarroVan = 0;
    int ocupadasMoto = 0;
    int disponiveisCarroVan = 100;
    int disponiveisMoto = 20;
    int totalDisponiveis = 120;
};

class AcessosRepository
{
public:
    static QStringList listarCondutoresAtivos();
    static QStringList listarPlacasAtivas();
    static VagasDisponiveisSnapshot carregarDisponibilidadeVagas();

    static bool inserirAcesso(const AcessoRegistroInput &input, const AuthenticatedUser &actor, QString &errorMsg);
    static bool excluirAcesso(int id, const QString &motivo, const AuthenticatedUser &actor, bool adminOverrideApproved, QString &errorMsg);
    static bool concluirSaida(int id, const AuthenticatedUser &actor, bool adminOverrideApproved, QString &errorMsg);
    static bool alterarAcesso(int id, const AcessoRegistroInput &input, const AuthenticatedUser &actor, bool adminOverrideApproved, QString &errorMsg);
    static AcessoAuditoriaEntries listarAuditoriaPorAcesso(int acessoId, QString &errorMsg);
    static AcessoAuditoriaEntries listarAuditoriaGeral(QString &errorMsg);

    static void carregarModeloEntrada(QSqlTableModel *model, const AcessosConsultaFilters &filters = AcessosConsultaFilters());
    static void carregarModeloEntrada(QSqlTableModel *model, const QString &search);

    static void carregarModeloSaida(QSqlTableModel *model, const AcessosConsultaFilters &filters = AcessosConsultaFilters());
    static void carregarModeloSaida(QSqlTableModel *model, const QString &search);

    static void carregarModeloFinalizados(QSqlTableModel *model, const AcessosConsultaFilters &filters = AcessosConsultaFilters());
    static void carregarModeloFinalizados(QSqlTableModel *model, const QString &search);
};

#endif // ACESSOSREPOSITORY_H

