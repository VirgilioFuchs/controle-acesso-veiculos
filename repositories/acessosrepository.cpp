#include "acessosrepository.h"

#include "../validators/validators.h"

#include <algorithm>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QDateTime>
#include <QStringList>
#include <QVariant>

namespace {

QString normalizePlate(const QString &plate)
{
    return Validators::formatPlateStorage(plate);
}

QString normalizedPlateKey(const QString &plate)
{
    return Validators::sanitizePlate(plate);
}

QString trimmed(const QString &value)
{
    return value.trimmed();
}

QString escapeSqlLiteral(const QString &input)
{
    QString escaped = input;
    escaped.replace(QStringLiteral("'"), QStringLiteral("''"));
    return escaped;
}

QString escapeFtsPhrase(const QString &input)
{
    QString escaped = input.simplified();
    escaped.replace(QStringLiteral("\""), QStringLiteral("\"\""));
    return QStringLiteral("\"%1\"").arg(escaped);
}

struct AcessoAuditSnapshot
{
    int acessoId = -1;
    int ownerUserId = -1;
    QString ownerUserName;
    QString placa;
    QString marca;
    QString modelo;
    QString condutor;
    QString tipo;
    QString veiculo;
    QString dataAcesso;
    QString horaEntrada;
    QString dataSaida;
    QString horaSaida;
    int status = -1;
};

QString actorDisplayName(int usuarioId)
{
    if (usuarioId < 0) {
        return QStringLiteral("Sistema");
    }

    QSqlQuery query;
    query.prepare("SELECT usuario_nome FROM usuarios WHERE usuario_id = ?");
    query.addBindValue(usuarioId);
    if (query.exec() && query.next()) {
        const QString fetchedName = query.value(0).toString().trimmed();
        if (!fetchedName.isEmpty()) {
            return fetchedName;
        }
    }

    return QStringLiteral("Usuario ID %1").arg(usuarioId);
}

QString snapshotSummary(const AcessoAuditSnapshot &snapshot)
{
    return QStringLiteral("ID %1 | Placa: %2 | Condutor: %3 | Tipo: %4 | Veiculo: %5 | Marca: %6 | Modelo: %7")
        .arg(snapshot.acessoId)
        .arg(Validators::formatPlateDisplay(snapshot.placa))
        .arg(snapshot.condutor)
        .arg(snapshot.tipo)
        .arg(snapshot.veiculo)
        .arg(snapshot.marca)
        .arg(snapshot.modelo);
}

QString statusLabel(int status)
{
    return status == 1 ? QStringLiteral("Entrou") : QStringLiteral("Saiu");
}

QString ownershipError(const QString &actionLabel)
{
    return QStringLiteral("Registro nao encontrado ou sem permissao para %1.").arg(actionLabel);
}

QString normalizedRole(const QString &role)
{
    return role.trimmed().compare(QStringLiteral("admin"), Qt::CaseInsensitive) == 0
        ? QStringLiteral("admin")
        : QStringLiteral("funcionario");
}

bool loadAcessoSnapshot(int acessoId, AcessoAuditSnapshot &snapshot, QString &errorMsg)
{
    QSqlQuery query;
    query.prepare(
        "SELECT a.acesso_id, a.usuario_id, COALESCE(u.usuario_nome, ''), a.placa, a.marca, a.modelo, a.condutor, a.tipo, a.veiculo, a.data_acesso, a.hora_entrada, a.data_saida, a.hora_saida, a.status "
        "FROM acessos a "
        "LEFT JOIN usuarios u ON u.usuario_id = a.usuario_id "
        "WHERE a.acesso_id = ? AND a.is_deleted = 0");
    query.addBindValue(acessoId);
    if (!query.exec()) {
        errorMsg = query.lastError().text();
        return false;
    }
    if (!query.next()) {
        errorMsg = ownershipError(QStringLiteral("localizar"));
        return false;
    }

    snapshot.acessoId = query.value(0).toInt();
    snapshot.ownerUserId = query.value(1).isNull() ? -1 : query.value(1).toInt();
    snapshot.ownerUserName = trimmed(query.value(2).toString());
    snapshot.placa = normalizePlate(query.value(3).toString());
    snapshot.marca = trimmed(query.value(4).toString());
    snapshot.modelo = trimmed(query.value(5).toString());
    snapshot.condutor = trimmed(query.value(6).toString());
    snapshot.tipo = trimmed(query.value(7).toString());
    snapshot.veiculo = trimmed(query.value(8).toString());
    snapshot.dataAcesso = query.value(9).toString();
    snapshot.horaEntrada = query.value(10).toString();
    snapshot.dataSaida = query.value(11).toString();
    snapshot.horaSaida = query.value(12).toString();
    snapshot.status = query.value(13).toInt();
    return true;
}

bool insertAuditLog(int acessoId,
                    const QString &acao,
                    int usuarioId,
                    const QString &resumo,
                    QString &errorMsg)
{
    QSqlQuery auditQuery;
    auditQuery.prepare(
        "INSERT INTO acessos_auditoria "
        "(acesso_id, acao, usuario_id, data_evento, hora_evento, resumo) "
        "VALUES (?, ?, ?, date('now', 'localtime'), time('now', 'localtime'), ?)");
    auditQuery.addBindValue(acessoId);
    auditQuery.addBindValue(acao);
    if (usuarioId >= 0) {
        auditQuery.addBindValue(usuarioId);
    } else {
        auditQuery.addBindValue(QVariant());
    }
    auditQuery.addBindValue(resumo.left(255));
    if (!auditQuery.exec()) {
        errorMsg = auditQuery.lastError().text();
        return false;
    }

    return true;
}

bool validateRequiredFields(const AcessoRegistroInput &input, QString &errorMsg)
{
    if (trimmed(input.placa).isEmpty()) {
        errorMsg = QStringLiteral("A placa do veiculo e obrigatoria.");
        return false;
    }
    if (trimmed(input.condutor).isEmpty()) {
        errorMsg = QStringLiteral("O nome do condutor e obrigatorio.");
        return false;
    }
    if (trimmed(input.tipo).isEmpty()) {
        errorMsg = QStringLiteral("O tipo do condutor e obrigatorio.");
        return false;
    }
    if (trimmed(input.veiculo).isEmpty()) {
        errorMsg = QStringLiteral("A categoria do veiculo e obrigatoria.");
        return false;
    }
    if (trimmed(input.marca).isEmpty()) {
        errorMsg = QStringLiteral("A marca do veiculo e obrigatoria.");
        return false;
    }
    if (trimmed(input.modelo).isEmpty()) {
        errorMsg = QStringLiteral("O modelo do veiculo e obrigatorio.");
        return false;
    }
    return true;
}

bool validateCoreFields(const AcessoRegistroInput &input, QString &errorMsg)
{
    if (trimmed(input.placa).isEmpty()) {
        errorMsg = QStringLiteral("A placa do veiculo e obrigatoria.");
        return false;
    }
    if (trimmed(input.condutor).isEmpty()) {
        errorMsg = QStringLiteral("O nome do condutor e obrigatorio.");
        return false;
    }
    if (trimmed(input.tipo).isEmpty()) {
        errorMsg = QStringLiteral("O tipo do condutor e obrigatorio.");
        return false;
    }
    if (trimmed(input.veiculo).isEmpty()) {
        errorMsg = QStringLiteral("A categoria do veiculo e obrigatoria.");
        return false;
    }
    return true;
}

bool registroAtualTemMarcaVazia(int acessoId, QString &errorMsg)
{
    QSqlQuery query;
    query.prepare("SELECT marca FROM acessos WHERE acesso_id = ?");
    query.addBindValue(acessoId);
    if (!query.exec()) {
        errorMsg = query.lastError().text();
        return false;
    }
    if (!query.next()) {
        errorMsg = QStringLiteral("Registro de acesso nao encontrado.");
        return false;
    }
    return trimmed(query.value(0).toString()).isEmpty();
}

bool validateInsertInput(const AcessoRegistroInput &input, QString &errorMsg)
{
    return validateRequiredFields(input, errorMsg);
}

bool validateUpdateInput(int acessoId, const AcessoRegistroInput &input, QString &errorMsg)
{
    if (!validateCoreFields(input, errorMsg)) {
        return false;
    }

    const bool hasMarca = !trimmed(input.marca).isEmpty();
    const bool hasModelo = !trimmed(input.modelo).isEmpty();
    const bool legacySemMarca = registroAtualTemMarcaVazia(acessoId, errorMsg);
    if (!errorMsg.isEmpty()) {
        return false;
    }

    if (hasMarca) {
        if (!hasModelo) {
            errorMsg = QStringLiteral("O modelo do veiculo e obrigatorio.");
            return false;
        }
        return validateRequiredFields(input, errorMsg);
    }

    if (legacySemMarca) {
        return true;
    }

    errorMsg = QStringLiteral("A marca do veiculo e obrigatoria.");
    return false;
}

bool validateEntradaNaoUltrapassaSaida(int acessoId, const AcessoRegistroInput &input, QString &errorMsg)
{
    if (!input.editarDataHoraEntrada || !input.dataAcesso.isValid() || !input.horaEntrada.isValid()) {
        return true;
    }

    QSqlQuery query;
    query.prepare("SELECT data_saida, hora_saida FROM acessos WHERE acesso_id = ?");
    query.addBindValue(acessoId);
    if (!query.exec()) {
        errorMsg = query.lastError().text();
        return false;
    }
    if (!query.next()) {
        errorMsg = QStringLiteral("Registro de acesso nao encontrado.");
        return false;
    }

    const QString dataSaida = query.value(0).toString().trimmed();
    const QString horaSaida = query.value(1).toString().trimmed();
    if (dataSaida.isEmpty() || horaSaida.isEmpty()) {
        return true;
    }

    const QDateTime entrada = QDateTime::fromString(
        input.dataAcesso.toString("yyyy-MM-dd") + " " + input.horaEntrada.toString("HH:mm:ss"),
        "yyyy-MM-dd HH:mm:ss");
    const QDateTime saida = QDateTime::fromString(
        dataSaida + " " + horaSaida,
        "yyyy-MM-dd HH:mm:ss");

    if (!entrada.isValid() || !saida.isValid()) {
        return true;
    }

    if (entrada > saida) {
        errorMsg = QStringLiteral("A data de entrada nao pode ser maior que a data de saida.");
        return false;
    }

    return true;
}

QString mapCondutorTipo(const QString &tipo)
{
    const QString normalized = trimmed(tipo).toLower();
    if (normalized == "funcionario") {
        return "func";
    }
    if (normalized == "fornecedor") {
        return "forn";
    }
    return "resp";
}

bool ensureVeiculoAtivo(const AcessoRegistroInput &input, QString &errorMsg)
{
    const QString placa = normalizePlate(input.placa);
    const QString veiculoTipo = trimmed(input.veiculo);
    const QString veiculoModelo = trimmed(input.modelo);
    const QString veiculoMarca = trimmed(input.marca);

    QSqlQuery findQuery;
    findQuery.prepare(
        "SELECT veiculo_tipo, veiculo_modelo, veiculo_marca, is_active "
        "FROM veiculos WHERE replace(veiculo_placa, '-', '') = ? LIMIT 1");
    findQuery.addBindValue(normalizedPlateKey(placa));
    if (!findQuery.exec()) {
        errorMsg = findQuery.lastError().text();
        return false;
    }

    if (findQuery.next()) {
        const QString currentTipo = findQuery.value(0).toString().trimmed();
        const QString currentModelo = findQuery.value(1).toString().trimmed();
        const QString currentMarca = findQuery.value(2).toString().trimmed();
        const bool isActive = findQuery.value(3).toInt() == 1;

        if (currentTipo == veiculoTipo &&
            currentModelo == veiculoModelo &&
            currentMarca == veiculoMarca &&
            isActive) {
            return true;
        }

        QSqlQuery updateQuery;
        updateQuery.prepare(
            "UPDATE veiculos SET veiculo_tipo = ?, veiculo_modelo = ?, veiculo_marca = ?, is_active = 1 "
            "WHERE replace(veiculo_placa, '-', '') = ?");
        updateQuery.addBindValue(veiculoTipo);
        updateQuery.addBindValue(veiculoModelo);
        updateQuery.addBindValue(veiculoMarca);
        updateQuery.addBindValue(normalizedPlateKey(placa));
        if (!updateQuery.exec()) {
            errorMsg = updateQuery.lastError().text();
            return false;
        }

        return true;
    }

    QSqlQuery query;
    query.prepare(
        "INSERT INTO veiculos (veiculo_placa, veiculo_tipo, veiculo_modelo, veiculo_marca, is_active) "
        "VALUES (?, ?, ?, ?, 1)");
    query.addBindValue(placa);
    query.addBindValue(veiculoTipo);
    query.addBindValue(veiculoModelo);
    query.addBindValue(veiculoMarca);
    if (!query.exec()) {
        errorMsg = query.lastError().text();
        return false;
    }

    return true;
}

bool ensureCondutorAtivo(const AcessoRegistroInput &input, int &condutorId, QString &errorMsg)
{
    condutorId = -1;
    const QString condutorNome = trimmed(input.condutor);
    const QString condutorTipo = mapCondutorTipo(input.tipo);

    QSqlQuery findQuery;
    findQuery.prepare(
        "SELECT condutor_id, condutor_tipo, is_active FROM condutores "
        "WHERE condutor_nome = ? "
        "ORDER BY condutor_id LIMIT 1");
    findQuery.addBindValue(condutorNome);
    if (!findQuery.exec()) {
        errorMsg = findQuery.lastError().text();
        return false;
    }

    if (findQuery.next()) {
        condutorId = findQuery.value(0).toInt();
        const QString currentTipo = findQuery.value(1).toString().trimmed();
        const bool isActive = findQuery.value(2).toInt() == 1;

        if (currentTipo == condutorTipo && isActive) {
            return true;
        }

        QSqlQuery updateQuery;
        updateQuery.prepare(
            "UPDATE condutores SET condutor_tipo = ?, is_active = 1 "
            "WHERE condutor_id = ?");
        updateQuery.addBindValue(condutorTipo);
        updateQuery.addBindValue(condutorId);
        if (!updateQuery.exec()) {
            errorMsg = updateQuery.lastError().text();
            return false;
        }

        return true;
    }

    QSqlQuery insertQuery;
    insertQuery.prepare(
        "INSERT INTO condutores (condutor_nome, condutor_tipo, is_active) "
        "VALUES (?, ?, 1)");
    insertQuery.addBindValue(condutorNome);
    insertQuery.addBindValue(condutorTipo);
    if (!insertQuery.exec()) {
        errorMsg = insertQuery.lastError().text();
        return false;
    }

    condutorId = insertQuery.lastInsertId().toInt();
    return true;
}

bool ensureVeiculoCondutorRelacao(const QString &placa, int condutorId, QString &errorMsg)
{
    if (condutorId < 0) {
        return true;
    }

    QSqlQuery veiculoQuery;
    veiculoQuery.prepare("SELECT veiculo_id FROM veiculos WHERE replace(veiculo_placa, '-', '') = ?");
    veiculoQuery.addBindValue(normalizedPlateKey(placa));
    if (!veiculoQuery.exec()) {
        errorMsg = veiculoQuery.lastError().text();
        return false;
    }

    if (!veiculoQuery.next()) {
        return true;
    }

    const int veiculoId = veiculoQuery.value(0).toInt();

    QSqlQuery relacaoQuery;
    relacaoQuery.prepare(
        "SELECT id FROM veiculo_condutores WHERE veiculo_id = ? AND condutor_id = ?");
    relacaoQuery.addBindValue(veiculoId);
    relacaoQuery.addBindValue(condutorId);
    if (!relacaoQuery.exec()) {
        errorMsg = relacaoQuery.lastError().text();
        return false;
    }

    if (relacaoQuery.next()) {
        return true;
    }

    QSqlQuery insertRelacaoQuery;
    insertRelacaoQuery.prepare(
        "INSERT INTO veiculo_condutores (veiculo_id, condutor_id) VALUES (?, ?)");
    insertRelacaoQuery.addBindValue(veiculoId);
    insertRelacaoQuery.addBindValue(condutorId);
    if (!insertRelacaoQuery.exec()) {
        errorMsg = insertRelacaoQuery.lastError().text();
        return false;
    }

    return true;
}

QString makeStandardFilterClause(const AcessosConsultaFilters &filters)
{
    QStringList conditions;

    if (!filters.placa.simplified().isEmpty() ||
        !filters.condutor.simplified().isEmpty() ||
        !filters.marca.simplified().isEmpty() ||
        !filters.modelo.simplified().isEmpty() ||
        !filters.legacySearch.simplified().isEmpty()) {
        QStringList ftsClauses;

        if (!filters.placa.simplified().isEmpty()) {
            ftsClauses << QString("placa : %1").arg(escapeFtsPhrase(filters.placa));
        }
        if (!filters.condutor.simplified().isEmpty()) {
            ftsClauses << QString("condutor : %1").arg(escapeFtsPhrase(filters.condutor));
        }
        if (!filters.marca.simplified().isEmpty()) {
            ftsClauses << QString("marca : %1").arg(escapeFtsPhrase(filters.marca));
        }
        if (!filters.modelo.simplified().isEmpty()) {
            ftsClauses << QString("modelo : %1").arg(escapeFtsPhrase(filters.modelo));
        }
        if (!filters.legacySearch.simplified().isEmpty()) {
            ftsClauses << escapeFtsPhrase(filters.legacySearch);
        }

        if (!ftsClauses.isEmpty()) {
            const QString ftsExpression = ftsClauses.join(" AND ");
            conditions << QString("acesso_id IN (SELECT rowid FROM acessos_fts WHERE acessos_fts MATCH '%1')")
                              .arg(escapeSqlLiteral(ftsExpression));
        }
    }
    if (!filters.veiculoTipo.simplified().isEmpty()) {
        conditions << QString("veiculo = '%1'").arg(escapeSqlLiteral(filters.veiculoTipo.simplified()));
    }
    if (!filters.condutorTipo.simplified().isEmpty()) {
        conditions << QString("tipo = '%1'").arg(escapeSqlLiteral(filters.condutorTipo.simplified()));
    }
    if (!filters.idText.simplified().isEmpty()) {
        bool ok = false;
        int id = filters.idText.simplified().toInt(&ok);
        if (ok) {
            conditions << QString("acesso_id = %1").arg(id);
        } else {
            conditions << QStringLiteral("0 = 1");
        }
    }

    if (conditions.isEmpty()) return QString();
    return " AND (" + conditions.join(" AND ") + ")";
}

QString makePeriodFilterClause(const AcessosConsultaFilters &filters, const QString &dateColumn)
{
    if (!filters.periodoAtivo || !filters.dataInicial.isValid() || !filters.dataFinal.isValid() || dateColumn.isEmpty()) {
        return QString();
    }
    return QString(" AND %1 >= '%2' AND %1 <= '%3'")
        .arg(dateColumn)
        .arg(filters.dataInicial.toString("yyyy-MM-dd"))
        .arg(filters.dataFinal.toString("yyyy-MM-dd"));
}

QString makePermanenceFilterClause(const AcessosConsultaFilters &filters)
{
    if (!filters.permanenciaAtiva || filters.permanenciaMinutos <= 0) {
        return QString();
    }
    return QString(" AND ((strftime('%s', data_saida || ' ' || hora_saida) - strftime('%s', data_acesso || ' ' || hora_entrada)) / 60 >= %1)")
        .arg(filters.permanenciaMinutos);
}

QString makeTimeFilterClause(const AcessosConsultaFilters &filters, const QString &timeColumn)
{
    if (!filters.horarioAtivo || !filters.horaInicial.isValid() || !filters.horaFinal.isValid() || timeColumn.isEmpty()) {
        return QString();
    }
    return QString(" AND %1 >= '%2' AND %1 <= '%3'")
        .arg(timeColumn)
        .arg(filters.horaInicial.toString("HH:mm:ss"))
        .arg(filters.horaFinal.toString("HH:mm:ss"));
}

QString makeTimeEntradaFilterClause(const AcessosConsultaFilters &filters)
{
    if (!filters.horarioEntradaAtivo || !filters.horaEntradaInicial.isValid() || !filters.horaEntradaFinal.isValid()) {
        return QString();
    }
    return QString(" AND hora_entrada >= '%1' AND hora_entrada <= '%2'")
        .arg(filters.horaEntradaInicial.toString("HH:mm:ss"))
        .arg(filters.horaEntradaFinal.toString("HH:mm:ss"));
}

QString baseFilter(const QString &filter)
{
    return QStringLiteral("is_deleted = 0 AND ") + filter;
}

QString appendOrderBy(const QString &filter, const QString &orderByClause)
{
    if (orderByClause.trimmed().isEmpty()) {
        return filter;
    }

    return filter + QStringLiteral(" ORDER BY ") + orderByClause;
}

bool insertDeleteAuditLog(int acessoId,
                          int usuarioId,
                          const QString &motivo,
                          const QString &placa,
                          const QString &condutor,
                          QString &errorMsg)
{
    if (trimmed(motivo).isEmpty()) {
        errorMsg = QStringLiteral("O motivo da exclusao e obrigatorio.");
        return false;
    }

    return insertAuditLog(
        acessoId,
        QStringLiteral("soft_delete"),
        usuarioId,
        QStringLiteral("Executor: %1 | Motivo: %2 | Placa: %3 | Condutor: %4")
            .arg(actorDisplayName(usuarioId), trimmed(motivo), placa, condutor),
        errorMsg);
}

bool validateAuthenticatedUser(const AuthenticatedUser &actor, QString &errorMsg)
{
    if (actor.isValid()) {
        return true;
    }

    errorMsg = QStringLiteral("Usuario nao autenticado.");
    return false;
}

bool authorizeMutation(const AuthenticatedUser &actor,
                       int ownerUserId,
                       bool adminOverrideApproved,
                       const QString &actionLabel,
                       QString &errorMsg)
{
    if (!validateAuthenticatedUser(actor, errorMsg)) {
        return false;
    }

    if (actor.isAdmin()) {
        if (ownerUserId >= 0 && ownerUserId != actor.id && !adminOverrideApproved) {
            errorMsg = QStringLiteral("Revalidacao administrativa obrigatoria para %1 registro de outro usuario.")
                           .arg(actionLabel);
            return false;
        }
        return true;
    }

    if (ownerUserId == actor.id) {
        return true;
    }

    errorMsg = ownershipError(actionLabel);
    return false;
}

} // namespace

QStringList AcessosRepository::listarCondutoresAtivos()
{
    QStringList sugestoes;

    QSqlQuery query;
    query.prepare(
        "SELECT DISTINCT trim(condutor_nome) AS nome "
        "FROM condutores "
        "WHERE is_active = 1 AND trim(condutor_nome) <> '' "
        "ORDER BY condutor_nome COLLATE NOCASE, condutor_id");

    if (!query.exec()) {
        return sugestoes;
    }

    while (query.next()) {
        const QString nome = query.value(0).toString().trimmed();
        if (!nome.isEmpty()) {
            sugestoes << nome;
        }
    }

    return sugestoes;
}

QStringList AcessosRepository::listarPlacasAtivas()
{
    QStringList sugestoes;

    QSqlQuery query;
    query.prepare(
        "SELECT DISTINCT trim(veiculo_placa) AS placa "
        "FROM veiculos "
        "WHERE is_active = 1 AND trim(veiculo_placa) <> '' "
        "ORDER BY veiculo_placa COLLATE NOCASE");

    if (!query.exec()) {
        return sugestoes;
    }

    while (query.next()) {
        const QString placa = query.value(0).toString().trimmed();
        if (!placa.isEmpty()) {
            sugestoes << Validators::formatPlateStorage(placa);
        }
    }

    return sugestoes;
}

VagasDisponiveisSnapshot AcessosRepository::carregarDisponibilidadeVagas()
{
    VagasDisponiveisSnapshot snapshot;

    QSqlQuery query;
    query.prepare(
        "SELECT "
        "SUM(CASE WHEN lower(trim(veiculo)) = 'moto' THEN 1 ELSE 0 END) AS ocupadas_moto, "
        "SUM(CASE WHEN lower(trim(veiculo)) IN ('carro', 'van') THEN 1 ELSE 0 END) AS ocupadas_carro_van "
        "FROM acessos "
        "WHERE is_deleted = 0 AND status = 1");

    if (!query.exec() || !query.next()) {
        snapshot.disponiveisCarroVan = std::max(0, snapshot.capacidadeCarroVan - snapshot.ocupadasCarroVan);
        snapshot.disponiveisMoto = std::max(0, snapshot.capacidadeMoto - snapshot.ocupadasMoto);
        snapshot.totalDisponiveis = snapshot.disponiveisCarroVan + snapshot.disponiveisMoto;
        return snapshot;
    }

    snapshot.ocupadasMoto = query.value(0).toInt();
    snapshot.ocupadasCarroVan = query.value(1).toInt();
    snapshot.disponiveisCarroVan = std::max(0, snapshot.capacidadeCarroVan - snapshot.ocupadasCarroVan);
    snapshot.disponiveisMoto = std::max(0, snapshot.capacidadeMoto - snapshot.ocupadasMoto);
    snapshot.totalDisponiveis = snapshot.disponiveisCarroVan + snapshot.disponiveisMoto;
    return snapshot;
}

bool AcessosRepository::inserirAcesso(const AcessoRegistroInput &input, const AuthenticatedUser &actor, QString &errorMsg)
{
    if (!validateAuthenticatedUser(actor, errorMsg)) {
        return false;
    }
    if (!validateInsertInput(input, errorMsg)) {
        return false;
    }

    QSqlDatabase db = QSqlDatabase::database();
    if (!db.transaction()) {
        errorMsg = db.lastError().text();
        return false;
    }

    int condutorId = -1;
    if (!ensureVeiculoAtivo(input, errorMsg) ||
        !ensureCondutorAtivo(input, condutorId, errorMsg) ||
        !ensureVeiculoCondutorRelacao(input.placa, condutorId, errorMsg)) {
        db.rollback();
        return false;
    }

    QSqlQuery query;
    query.prepare(
        "INSERT INTO acessos (placa, marca, modelo, condutor, tipo, veiculo, data_acesso, hora_entrada, status, is_deleted, usuario_id) "
        "VALUES (?, ?, ?, ?, ?, ?, date('now', 'localtime'), time('now', 'localtime'), 1, 0, ?)");
    query.addBindValue(normalizePlate(input.placa));
    query.addBindValue(trimmed(input.marca));
    query.addBindValue(trimmed(input.modelo));
    query.addBindValue(trimmed(input.condutor));
    query.addBindValue(trimmed(input.tipo));
    query.addBindValue(trimmed(input.veiculo));
    if (actor.id >= 0) {
        query.addBindValue(actor.id);
    } else {
        query.addBindValue(QVariant());
    }

    if (!query.exec()) {
        db.rollback();
        errorMsg = query.lastError().text();
        return false;
    }

    const int acessoId = query.lastInsertId().toInt();
    if (!insertAuditLog(
            acessoId,
            QStringLiteral("insert"),
            actor.id,
            QStringLiteral("Cadastro criado por %1 | Placa: %2 | Condutor: %3 | Tipo: %4 | Veiculo: %5 | Marca: %6 | Modelo: %7")
                .arg(actorDisplayName(actor.id),
                     Validators::formatPlateDisplay(normalizePlate(input.placa)),
                     trimmed(input.condutor),
                     trimmed(input.tipo),
                     trimmed(input.veiculo),
                     trimmed(input.marca),
                     trimmed(input.modelo)),
            errorMsg)) {
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        errorMsg = db.lastError().text();
        db.rollback();
        return false;
    }

    return true;
}

bool AcessosRepository::excluirAcesso(int id,
                                      const QString &motivo,
                                      const AuthenticatedUser &actor,
                                      bool adminOverrideApproved,
                                      QString &errorMsg)
{
    if (!validateAuthenticatedUser(actor, errorMsg)) {
        return false;
    }
    if (trimmed(motivo).isEmpty()) {
        errorMsg = QStringLiteral("O motivo da exclusao e obrigatorio.");
        return false;
    }

    QSqlDatabase db = QSqlDatabase::database();
    if (!db.transaction()) {
        errorMsg = db.lastError().text();
        return false;
    }

    AcessoAuditSnapshot snapshot;
    if (!loadAcessoSnapshot(id, snapshot, errorMsg)) {
        db.rollback();
        return false;
    }
    if (!authorizeMutation(actor, snapshot.ownerUserId, adminOverrideApproved, QStringLiteral("excluir"), errorMsg)) {
        db.rollback();
        return false;
    }

    QSqlQuery deleteQuery;
    deleteQuery.prepare("UPDATE acessos SET is_deleted = 1 WHERE acesso_id = ? AND is_deleted = 0");
    deleteQuery.addBindValue(id);
    if (!deleteQuery.exec()) {
        errorMsg = deleteQuery.lastError().text();
        db.rollback();
        return false;
    }
    if (deleteQuery.numRowsAffected() == 0) {
        errorMsg = ownershipError(QStringLiteral("excluir"));
        db.rollback();
        return false;
    }


    if (!insertDeleteAuditLog(id, actor.id, motivo, snapshot.placa, snapshot.condutor, errorMsg)) {
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        errorMsg = db.lastError().text();
        db.rollback();
        return false;
    }

    return true;
}

bool AcessosRepository::concluirSaida(int id,
                                      const AuthenticatedUser &actor,
                                      bool adminOverrideApproved,
                                      QString &errorMsg)
{
    Q_UNUSED(adminOverrideApproved);

    if (!validateAuthenticatedUser(actor, errorMsg)) {
        return false;
    }

    QSqlDatabase db = QSqlDatabase::database();
    if (!db.transaction()) {
        errorMsg = db.lastError().text();
        return false;
    }

    AcessoAuditSnapshot snapshot;
    if (!loadAcessoSnapshot(id, snapshot, errorMsg)) {
        db.rollback();
        return false;
    }

    QSqlQuery query;
    query.prepare(
        "UPDATE acessos "
        "SET status = 0, data_saida = date('now', 'localtime'), hora_saida = time('now', 'localtime') "
        "WHERE acesso_id = ? AND is_deleted = 0 AND status = 1 AND (data_saida IS NULL OR data_saida = '')");
    query.addBindValue(id);
    if (!query.exec()) {
        errorMsg = query.lastError().text();
        db.rollback();
        return false;
    }
    if (query.numRowsAffected() == 0) {
        errorMsg = ownershipError(QStringLiteral("concluir a saida"));
        db.rollback();
        return false;
    }

    if (!insertAuditLog(
            id,
            QStringLiteral("concluir_saida"),
            actor.id,
            QStringLiteral("Saida concluida por %1 | %2 | Status anterior: %3")
                .arg(actorDisplayName(actor.id), snapshotSummary(snapshot), statusLabel(snapshot.status)),
            errorMsg)) {
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        errorMsg = db.lastError().text();
        db.rollback();
        return false;
    }
    return true;
}

bool AcessosRepository::alterarAcesso(int id,
                                      const AcessoRegistroInput &input,
                                      const AuthenticatedUser &actor,
                                      bool adminOverrideApproved,
                                      QString &errorMsg)
{
    if (!validateAuthenticatedUser(actor, errorMsg)) {
        return false;
    }
    if (!validateUpdateInput(id, input, errorMsg)) {
        return false;
    }

    QSqlDatabase db = QSqlDatabase::database();
    if (!db.transaction()) {
        errorMsg = db.lastError().text();
        return false;
    }

    AcessoAuditSnapshot previousSnapshot;
    if (!loadAcessoSnapshot(id, previousSnapshot, errorMsg)) {
        db.rollback();
        return false;
    }
    if (!authorizeMutation(actor, previousSnapshot.ownerUserId, adminOverrideApproved, QStringLiteral("alterar"), errorMsg)) {
        db.rollback();
        return false;
    }

    int condutorId = -1;
    if (!ensureVeiculoAtivo(input, errorMsg) ||
        !ensureCondutorAtivo(input, condutorId, errorMsg) ||
        !ensureVeiculoCondutorRelacao(input.placa, condutorId, errorMsg)) {
        db.rollback();
        return false;
    }

    QSqlQuery query;
    if (input.editarDataHoraEntrada && input.dataAcesso.isValid() && input.horaEntrada.isValid()) {
        query.prepare(
            "UPDATE acessos "
            "SET placa = ?, marca = ?, modelo = ?, condutor = ?, tipo = ?, veiculo = ?, data_acesso = ?, hora_entrada = ? "
            "WHERE acesso_id = ? AND is_deleted = 0");
        query.addBindValue(normalizePlate(input.placa));
        query.addBindValue(trimmed(input.marca).isEmpty() ? QVariant() : QVariant(trimmed(input.marca)));
        query.addBindValue(trimmed(input.modelo).isEmpty() ? QVariant() : QVariant(trimmed(input.modelo)));
        query.addBindValue(trimmed(input.condutor));
        query.addBindValue(trimmed(input.tipo));
        query.addBindValue(trimmed(input.veiculo));
        query.addBindValue(input.dataAcesso.toString("yyyy-MM-dd"));
        query.addBindValue(input.horaEntrada.toString("HH:mm:ss"));
        query.addBindValue(id);
    } else {
        query.prepare(
            "UPDATE acessos "
            "SET placa = ?, marca = ?, modelo = ?, condutor = ?, tipo = ?, veiculo = ? "
            "WHERE acesso_id = ? AND is_deleted = 0");
        query.addBindValue(normalizePlate(input.placa));
        query.addBindValue(trimmed(input.marca).isEmpty() ? QVariant() : QVariant(trimmed(input.marca)));
        query.addBindValue(trimmed(input.modelo).isEmpty() ? QVariant() : QVariant(trimmed(input.modelo)));
        query.addBindValue(trimmed(input.condutor));
        query.addBindValue(trimmed(input.tipo));
        query.addBindValue(trimmed(input.veiculo));
        query.addBindValue(id);
    }

    if (!query.exec()) {
        db.rollback();
        errorMsg = query.lastError().text();
        return false;
    }
    if (query.numRowsAffected() == 0) {
        db.rollback();
        errorMsg = ownershipError(QStringLiteral("alterar"));
        return false;
    }

    const QString previousSummary = snapshotSummary(previousSnapshot);
    const QString newSummary = QStringLiteral("ID %1 | Placa: %2 | Condutor: %3 | Tipo: %4 | Veiculo: %5 | Marca: %6 | Modelo: %7")
        .arg(id)
        .arg(Validators::formatPlateDisplay(normalizePlate(input.placa)))
        .arg(trimmed(input.condutor))
        .arg(trimmed(input.tipo))
        .arg(trimmed(input.veiculo))
        .arg(trimmed(input.marca))
        .arg(trimmed(input.modelo));
    if (!insertAuditLog(
            id,
            QStringLiteral("update"),
            actor.id,
            QStringLiteral("Alterado por %1 | Antes: %2 | Depois: %3")
                .arg(actorDisplayName(actor.id), previousSummary, newSummary),
            errorMsg)) {
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        errorMsg = db.lastError().text();
        db.rollback();
        return false;
    }

    return true;
}

AcessoAuditoriaEntries AcessosRepository::listarAuditoriaPorAcesso(int acessoId, QString &errorMsg)
{
    AcessoAuditoriaEntries entries;
    QSqlQuery query;
    query.prepare(
        "SELECT a.log_id, a.acao, a.usuario_id, a.data_evento, a.hora_evento, a.resumo, u.usuario_nome, acc.usuario_id, owner.usuario_nome "
        "FROM acessos_auditoria a "
        "LEFT JOIN usuarios u ON u.usuario_id = a.usuario_id "
        "LEFT JOIN acessos acc ON acc.acesso_id = a.acesso_id "
        "LEFT JOIN usuarios owner ON owner.usuario_id = acc.usuario_id "
        "WHERE a.acesso_id = ? "
        "ORDER BY a.data_evento DESC, a.hora_evento DESC, a.log_id DESC");
    query.addBindValue(acessoId);
    if (!query.exec()) {
        errorMsg = query.lastError().text();
        return entries;
    }

    while (query.next()) {
        AcessoAuditoriaEntry entry;
        entry.logId = query.value(0).toInt();
        entry.acao = query.value(1).toString();
        const int usuarioId = query.value(2).isNull() ? -1 : query.value(2).toInt();
        const QString usuarioNome = trimmed(query.value(6).toString());
        const int ownerId = query.value(7).isNull() ? -1 : query.value(7).toInt();
        const QString ownerNome = trimmed(query.value(8).toString());
        entry.ator = usuarioNome.isEmpty() ? actorDisplayName(usuarioId) : usuarioNome;
        entry.adicionadoPor = ownerNome.isEmpty() ? actorDisplayName(ownerId) : ownerNome;
        entry.dataEvento = QDate::fromString(query.value(3).toString(), Qt::ISODate);
        entry.horaEvento = QTime::fromString(query.value(4).toString(), QStringLiteral("HH:mm:ss"));
        entry.resumo = query.value(5).toString();
        entries.append(entry);
    }

    return entries;
}

AcessoAuditoriaEntries AcessosRepository::listarAuditoriaGeral(QString &errorMsg)
{
    AcessoAuditoriaEntries entries;
    QSqlQuery query;
    query.prepare(
        "SELECT a.log_id, a.acao, a.usuario_id, a.data_evento, a.hora_evento, "
        "a.resumo, u.usuario_nome, acc.usuario_id, owner.usuario_nome "
        "FROM acessos_auditoria a "
        "LEFT JOIN usuarios u ON u.usuario_id = a.usuario_id "
        "LEFT JOIN acessos acc ON acc.acesso_id = a.acesso_id "
        "LEFT JOIN usuarios owner ON owner.usuario_id = acc.usuario_id "
        "ORDER BY a.data_evento DESC, a.hora_evento DESC, a.log_id DESC "
        "LIMIT 500");
    if (!query.exec()) {
        errorMsg = query.lastError().text();
        return entries;
    }

    while (query.next()) {
        AcessoAuditoriaEntry entry;
        entry.logId = query.value(0).toInt();
        entry.acao = query.value(1).toString();
        const int usuarioId = query.value(2).isNull() ? -1 : query.value(2).toInt();
        const QString usuarioNome = trimmed(query.value(6).toString());
        const int ownerId = query.value(7).isNull() ? -1 : query.value(7).toInt();
        const QString ownerNome = trimmed(query.value(8).toString());
        entry.ator = usuarioNome.isEmpty() ? actorDisplayName(usuarioId) : usuarioNome;
        entry.adicionadoPor = ownerNome.isEmpty() ? actorDisplayName(ownerId) : ownerNome;
        entry.dataEvento = QDate::fromString(query.value(3).toString(), Qt::ISODate);
        entry.horaEvento = QTime::fromString(query.value(4).toString(), QStringLiteral("HH:mm:ss"));
        entry.resumo = query.value(5).toString();
        entries.append(entry);
    }

    return entries;
}

void AcessosRepository::carregarModeloEntrada(QSqlTableModel *model, const AcessosConsultaFilters &filters)
{
    if (!model) {
        return;
    }

    model->setTable("acessos");

    QString dynamicFilters = makeStandardFilterClause(filters)
                           + makePeriodFilterClause(filters, "data_acesso")
                           + makeTimeEntradaFilterClause(filters);

    model->setFilter(
        appendOrderBy(
            baseFilter("status = 1") + dynamicFilters,
            "data_acesso DESC, hora_entrada DESC, acesso_id DESC"));
    model->select();
}

void AcessosRepository::carregarModeloSaida(QSqlTableModel *model, const AcessosConsultaFilters &filters)
{
    if (!model) {
        return;
    }

    model->setTable("acessos");

    QString dynamicFilters = makeStandardFilterClause(filters)
                           + makePeriodFilterClause(filters, "data_saida")
                           + makeTimeFilterClause(filters, "hora_saida")
                           + makeTimeEntradaFilterClause(filters)
                           + makePermanenceFilterClause(filters);

    QString base = filters.periodoAtivo
        ? baseFilter("status = 0")
        : baseFilter("status = 0 AND data_saida = date('now', 'localtime')");

    model->setFilter(
        appendOrderBy(
            base + dynamicFilters,
            "data_saida DESC, hora_saida DESC, acesso_id DESC"));
    model->select();
}

void AcessosRepository::carregarModeloFinalizados(QSqlTableModel *model, const AcessosConsultaFilters &filters)
{
    if (!model) {
        return;
    }

    model->setTable("acessos");

    QString dynamicFilters = makeStandardFilterClause(filters)
                           + makePeriodFilterClause(filters, "data_saida")
                           + makeTimeFilterClause(filters, "hora_saida")
                           + makeTimeEntradaFilterClause(filters)
                           + makePermanenceFilterClause(filters);

    model->setFilter(
        appendOrderBy(
            baseFilter("status = 0") + dynamicFilters,
            "data_saida DESC, hora_saida DESC, acesso_id DESC"));
    model->select();
}

void AcessosRepository::carregarModeloEntrada(QSqlTableModel *model, const QString &search)
{
    AcessosConsultaFilters filters;
    filters.legacySearch = search;
    carregarModeloEntrada(model, filters);
}

void AcessosRepository::carregarModeloSaida(QSqlTableModel *model, const QString &search)
{
    AcessosConsultaFilters filters;
    filters.legacySearch = search;
    carregarModeloSaida(model, filters);
}

void AcessosRepository::carregarModeloFinalizados(QSqlTableModel *model, const QString &search)
{
    AcessosConsultaFilters filters;
    filters.legacySearch = search;
    carregarModeloFinalizados(model, filters);
}


