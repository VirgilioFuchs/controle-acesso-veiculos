#include "relatoriosrepository.h"

#include <QDate>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QtMath>
#include <QVariant>

namespace {

struct QuerySpec
{
    QString whereClause = QStringLiteral("is_deleted = 0");
    QVariantList bindValues;
};

enum class EixoTemporal
{
    Hora,
    Dia,
    Semana,
    Mes
};

struct EixoTemporalSpec
{
    QString groupExpr;
    QString labelExpr;
    QString label;
};

void appendDateRange(QuerySpec &spec, const QString &column, const QDate &startDate, const QDate &endDate)
{
    if (!startDate.isValid() || !endDate.isValid() || column.trimmed().isEmpty()) {
        return;
    }

    const QDate normalizedStart = qMin(startDate, endDate);
    const QDate normalizedEnd = qMax(startDate, endDate);
    spec.whereClause += QStringLiteral(" AND %1 >= ? AND %1 <= ?").arg(column);
    spec.bindValues << normalizedStart.toString(Qt::ISODate) << normalizedEnd.toString(Qt::ISODate);
}

void appendTimeRange(QuerySpec &spec, const QString &column, const QTime &startTime, const QTime &endTime)
{
    if (!startTime.isValid() || !endTime.isValid() || column.trimmed().isEmpty()) {
        return;
    }

    const QTime normalizedStart = startTime <= endTime ? startTime : endTime;
    const QTime normalizedEnd = startTime <= endTime ? endTime : startTime;
    spec.whereClause += QStringLiteral(" AND %1 >= ? AND %1 <= ?").arg(column);
    spec.bindValues << normalizedStart.toString("HH:mm:ss") << normalizedEnd.toString("HH:mm:ss");
}

EixoTemporal escolherEixoTemporal(const RelatoriosFiltros &filtros)
{
    switch (filtros.modo) {
    case RelatoriosRecorteModo::PicoHorario:
    case RelatoriosRecorteModo::DataEspecifica:
        return EixoTemporal::Hora;
    case RelatoriosRecorteModo::MesReferencia:
        return EixoTemporal::Semana;
    case RelatoriosRecorteModo::Semestre:
    case RelatoriosRecorteModo::QuantidadeMeses:
        return EixoTemporal::Mes;
    case RelatoriosRecorteModo::RangeDias:
        if (filtros.dataInicial.isValid() && filtros.dataFinal.isValid()) {
            const int totalDias = qAbs(filtros.dataInicial.daysTo(filtros.dataFinal));
            if (totalDias <= 31) {
                return EixoTemporal::Dia;
            }
            if (totalDias <= 120) {
                return EixoTemporal::Semana;
            }
        }
        return EixoTemporal::Mes;
    }

    return EixoTemporal::Dia;
}

EixoTemporalSpec eixoTemporalSpec(EixoTemporal eixo)
{
    switch (eixo) {
    case EixoTemporal::Hora:
        return {
            QStringLiteral("strftime('%H', hora_entrada)"),
            QStringLiteral("strftime('%H', hora_entrada) || 'h'"),
            QStringLiteral("Hora"),
        };
    case EixoTemporal::Dia:
        return {
            QStringLiteral("strftime('%Y-%m-%d', data_acesso)"),
            QStringLiteral("strftime('%d/%m', data_acesso)"),
            QStringLiteral("Dia"),
        };
    case EixoTemporal::Semana:
        return {
            QStringLiteral("strftime('%Y-%W', data_acesso)"),
            QStringLiteral("'Sem ' || strftime('%W', data_acesso) || '/' || strftime('%Y', data_acesso)"),
            QStringLiteral("Semana"),
        };
    case EixoTemporal::Mes:
        return {
            QStringLiteral("strftime('%Y-%m', data_acesso)"),
            QStringLiteral("strftime('%m/%Y', data_acesso)"),
            QStringLiteral("Mes"),
        };
    }

    return {
        QStringLiteral("strftime('%Y-%m-%d', data_acesso)"),
        QStringLiteral("strftime('%d/%m', data_acesso)"),
        QStringLiteral("Dia"),
    };
}

QuerySpec buildQuerySpec(const RelatoriosFiltros &filtros)
{
    QuerySpec spec;

    if (filtros.status != RelatoriosStatusFiltro::Todos) {
        spec.whereClause += QStringLiteral(" AND status = ?");
        spec.bindValues << static_cast<int>(filtros.status);
    }

    switch (filtros.modo) {
    case RelatoriosRecorteModo::MesReferencia: {
        const QDate startDate(filtros.anoReferencia, qMax(1, filtros.mesReferencia), 1);
        appendDateRange(spec, QStringLiteral("data_acesso"), startDate, startDate.addMonths(1).addDays(-1));
        break;
    }
    case RelatoriosRecorteModo::Semestre: {
        const int startMonth = filtros.semestre == 2 ? 7 : 1;
        const QDate startDate(filtros.anoReferencia, startMonth, 1);
        appendDateRange(spec, QStringLiteral("data_acesso"), startDate, startDate.addMonths(6).addDays(-1));
        break;
    }
    case RelatoriosRecorteModo::QuantidadeMeses: {
        const int startMonth = qMin(filtros.mesInicial, filtros.mesFinal);
        const int endMonth = qMax(filtros.mesInicial, filtros.mesFinal);
        const QDate startDate(filtros.anoReferencia, qMax(1, startMonth), 1);
        const QDate endDate(filtros.anoReferencia, qMax(1, endMonth), 1);
        appendDateRange(spec, QStringLiteral("data_acesso"), startDate, endDate.addMonths(1).addDays(-1));
        break;
    }
    case RelatoriosRecorteModo::PicoHorario:
        appendDateRange(spec,
                        QStringLiteral("data_acesso"),
                        filtros.dataPicoHorario,
                        filtros.dataPicoHorario);
        appendTimeRange(spec,
                        QStringLiteral("hora_entrada"),
                        filtros.horaInicial,
                        filtros.horaFinal);
        break;
    case RelatoriosRecorteModo::DataEspecifica:
        appendDateRange(spec,
                        QStringLiteral("data_acesso"),
                        filtros.dataEspecifica,
                        filtros.dataEspecifica);
        break;
    case RelatoriosRecorteModo::RangeDias:
        appendDateRange(spec,
                        QStringLiteral("data_acesso"),
                        filtros.dataInicial,
                        filtros.dataFinal);
        break;
    }

    return spec;
}

bool prepareAndExec(QSqlQuery &query, const QString &sql, const QuerySpec &spec)
{
    query.prepare(sql.arg(spec.whereClause));
    for (const QVariant &value : spec.bindValues) {
        query.addBindValue(value);
    }

    return query.exec();
}

bool prepareAndExecGrouped(QSqlQuery &query,
                           const QString &sqlTemplate,
                           const EixoTemporalSpec &eixoSpec,
                           const QuerySpec &spec)
{
    query.prepare(sqlTemplate.arg(eixoSpec.groupExpr, eixoSpec.labelExpr, spec.whereClause));
    for (const QVariant &value : spec.bindValues) {
        query.addBindValue(value);
    }

    return query.exec();
}

QVector<RelatoriosDistribuicaoItem> fetchDistribution(const QString &sql, const QuerySpec &spec)
{
    QVector<RelatoriosDistribuicaoItem> items;
    QSqlQuery query;
    if (!prepareAndExec(query, sql, spec)) {
        return items;
    }

    while (query.next()) {
        RelatoriosDistribuicaoItem item;
        item.label = query.value(0).toString().trimmed();
        item.quantidade = query.value(1).toInt();
        if (!query.value(2).isNull()) {
            const double avgMinutes = query.value(2).toDouble();
            item.mediaPermanenciaMinutos = avgMinutes > 0.0 ? qCeil(avgMinutes) : 0;
        }
        if (!item.label.isEmpty() && item.quantidade > 0) {
            items.append(item);
        }
    }

    return items;
}

QVector<RelatoriosBarItem> fetchBars(const QString &sqlTemplate,
                                     const EixoTemporalSpec &eixoSpec,
                                     const QuerySpec &spec)
{
    QVector<RelatoriosBarItem> items;
    QSqlQuery query;
    if (!prepareAndExecGrouped(query, sqlTemplate, eixoSpec, spec)) {
        return items;
    }

    while (query.next()) {
        RelatoriosBarItem item;
        item.eixoLabel = query.value(1).toString().trimmed();
        item.categoria = query.value(2).toString().trimmed();
        item.quantidade = query.value(3).toInt();
        if (!item.eixoLabel.isEmpty() && !item.categoria.isEmpty() && item.quantidade > 0) {
            items.append(item);
        }
    }

    return items;
}

} // namespace

RelatoriosResumoSnapshot RelatoriosRepository::carregarResumo(const RelatoriosFiltros &filtros)
{
    RelatoriosResumoSnapshot snapshot;
    const QSqlDatabase db = QSqlDatabase::database();
    if (!db.isValid() || !db.isOpen()) {
        return snapshot;
    }

    const QuerySpec spec = buildQuerySpec(filtros);
    const EixoTemporalSpec eixoSpec = eixoTemporalSpec(escolherEixoTemporal(filtros));
    snapshot.eixoTemporalLabel = eixoSpec.label;

    QSqlQuery summaryQuery;
    if (prepareAndExec(summaryQuery,
                       QStringLiteral(
                           "SELECT COUNT(*), "
                           "COALESCE(SUM(CASE WHEN status = 1 THEN 1 ELSE 0 END), 0), "
                           "COALESCE(SUM(CASE WHEN status = 0 THEN 1 ELSE 0 END), 0), "
                           "AVG(CASE "
                           "WHEN data_saida IS NOT NULL AND data_saida != '' "
                           "AND hora_saida IS NOT NULL AND hora_saida != '' "
                           "AND julianday(data_saida || ' ' || hora_saida) > julianday(data_acesso || ' ' || hora_entrada) "
                           "THEN (julianday(data_saida || ' ' || hora_saida) - julianday(data_acesso || ' ' || hora_entrada)) * 24.0 * 60.0 "
                           "END) "
                           "FROM acessos WHERE %1"),
                       spec)
         && summaryQuery.next()) {
        snapshot.totalVeiculos = summaryQuery.value(0).toInt();
        snapshot.totalEntradas = summaryQuery.value(1).toInt();
        snapshot.totalSaidas = summaryQuery.value(2).toInt();
        if (!summaryQuery.value(3).isNull()) {
            const double averageMinutes = summaryQuery.value(3).toDouble();
            snapshot.mediaPermanenciaMinutos = averageMinutes > 0.0 ? qCeil(averageMinutes) : 0;
        }
    }

    snapshot.distribuicaoCondutores = fetchDistribution(
        QStringLiteral(
            "SELECT CASE "
            "WHEN lower(trim(tipo)) = 'funcionario' THEN 'Funcionario' "
            "WHEN lower(trim(tipo)) = 'fornecedor' THEN 'Fornecedor' "
            "ELSE 'Responsavel' "
            "END AS categoria, COUNT(*), "
            "AVG(CASE "
            "WHEN data_saida IS NOT NULL AND data_saida != '' "
            "AND hora_saida IS NOT NULL AND hora_saida != '' "
            "AND julianday(data_saida || ' ' || hora_saida) > julianday(data_acesso || ' ' || hora_entrada) "
            "THEN (julianday(data_saida || ' ' || hora_saida) - julianday(data_acesso || ' ' || hora_entrada)) * 24.0 * 60.0 "
            "END) "
            "FROM acessos WHERE %1 "
            "GROUP BY categoria "
            "ORDER BY CASE categoria "
            "WHEN 'Responsavel' THEN 0 "
            "WHEN 'Funcionario' THEN 1 "
            "WHEN 'Fornecedor' THEN 2 "
            "ELSE 3 END"),
        spec);

    snapshot.distribuicaoVeiculos = fetchDistribution(
        QStringLiteral(
            "SELECT CASE "
            "WHEN trim(COALESCE(veiculo, '')) = '' THEN 'Nao informado' "
            "WHEN lower(trim(veiculo)) = 'carro' THEN 'Carro' "
            "WHEN lower(trim(veiculo)) = 'moto' THEN 'Moto' "
            "WHEN lower(trim(veiculo)) = 'van' THEN 'Van' "
            "ELSE trim(veiculo) "
            "END AS categoria, COUNT(*), "
            "AVG(CASE "
            "WHEN data_saida IS NOT NULL AND data_saida != '' "
            "AND hora_saida IS NOT NULL AND hora_saida != '' "
            "AND julianday(data_saida || ' ' || hora_saida) > julianday(data_acesso || ' ' || hora_entrada) "
            "THEN (julianday(data_saida || ' ' || hora_saida) - julianday(data_acesso || ' ' || hora_entrada)) * 24.0 * 60.0 "
            "END) "
            "FROM acessos WHERE %1 "
            "GROUP BY categoria "
            "ORDER BY CASE categoria "
            "WHEN 'Carro' THEN 0 "
            "WHEN 'Moto' THEN 1 "
            "WHEN 'Van' THEN 2 "
            "ELSE 3 END, categoria ASC"),
        spec);

    QSqlQuery tabelaQuery;
    if (prepareAndExec(tabelaQuery,
                       QStringLiteral(
                           "SELECT CASE "
                           "WHEN lower(trim(tipo)) = 'funcionario' THEN 'Funcionario' "
                           "WHEN lower(trim(tipo)) = 'fornecedor' THEN 'Fornecedor' "
                           "ELSE 'Responsavel' "
                           "END AS tipo_label, "
                           "COALESCE(NULLIF(trim(condutor), ''), 'Nao informado') AS condutor_nome, "
                           "CASE "
                           "WHEN data_saida IS NOT NULL AND data_saida != '' "
                           "AND hora_saida IS NOT NULL AND hora_saida != '' "
                           "AND julianday(data_saida || ' ' || hora_saida) > julianday(data_acesso || ' ' || hora_entrada) "
                           "THEN CAST((julianday(data_saida || ' ' || hora_saida) - julianday(data_acesso || ' ' || hora_entrada)) * 24.0 * 60.0 AS INTEGER) "
                           "ELSE -1 "
                           "END AS permanencia_minutos, "
                           "strftime('%d/%m/%Y', data_acesso) AS entrada_data_label, "
                           "CASE "
                           "WHEN data_saida IS NOT NULL AND data_saida != '' THEN strftime('%d/%m/%Y', data_saida) "
                           "ELSE '' "
                           "END AS saida_data_label, "
                           "CASE "
                           "WHEN status = 1 THEN 'Entrou' "
                           "ELSE 'Saiu' "
                           "END AS status_label, "
                           "CASE "
                           "WHEN trim(COALESCE(veiculo, '')) = '' THEN 'Nao informado' "
                           "WHEN lower(trim(veiculo)) = 'carro' THEN 'Carro' "
                           "WHEN lower(trim(veiculo)) = 'moto' THEN 'Moto' "
                           "WHEN lower(trim(veiculo)) = 'van' THEN 'Van' "
                           "ELSE trim(veiculo) "
                           "END AS veiculo_label, "
                           "COALESCE(NULLIF(trim(marca), ''), 'Nao informado') AS marca, "
                           "COALESCE(NULLIF(trim(modelo), ''), 'Nao informado') AS modelo, "
                           "lower(trim(veiculo)) AS veiculo_key, "
                           "lower(trim(tipo)) AS tipo_key "
                           "FROM acessos WHERE %1 "
                           "ORDER BY data_acesso DESC, hora_entrada DESC "
                           "LIMIT 200"),
                       spec)) {
        while (tabelaQuery.next()) {
            RelatoriosTabelaLinha linha;
            linha.tipoLabel = tabelaQuery.value(0).toString().trimmed();
            linha.condutor = tabelaQuery.value(1).toString().trimmed();
            linha.mediaPermanenciaMinutos = tabelaQuery.value(2).toInt();
            linha.entradaDataLabel = tabelaQuery.value(3).toString().trimmed();
            linha.saidaDataLabel = tabelaQuery.value(4).toString().trimmed();
            linha.statusLabel = tabelaQuery.value(5).toString().trimmed();
            linha.veiculoLabel = tabelaQuery.value(6).toString().trimmed();
            linha.marca = tabelaQuery.value(7).toString().trimmed();
            linha.modelo = tabelaQuery.value(8).toString().trimmed();
            linha.veiculoCategoria = tabelaQuery.value(9).toString().trimmed();
            linha.condutorCategoria = tabelaQuery.value(10).toString().trimmed();
            if (!linha.tipoLabel.isEmpty() && !linha.condutor.isEmpty()) {
                snapshot.tabelaLinhas.append(linha);
            }
        }
    }

    snapshot.barTiposVeiculo = fetchBars(
        QStringLiteral(
            "SELECT %1 AS eixo_ordem, "
            "%2 AS eixo_label, "
            "CASE "
            "WHEN lower(trim(veiculo)) = 'carro' THEN 'Carro' "
            "WHEN lower(trim(veiculo)) = 'moto' THEN 'Moto' "
            "WHEN lower(trim(veiculo)) = 'van' THEN 'Van' "
            "ELSE 'Outro' "
            "END AS categoria, "
            "COUNT(*) AS quantidade "
            "FROM acessos WHERE %3 "
            "GROUP BY eixo_ordem, categoria "
            "ORDER BY eixo_ordem, categoria"),
        eixoSpec,
        spec);

    snapshot.barMarcas = fetchBars(
        QStringLiteral(
            "SELECT %1 AS eixo_ordem, "
            "%2 AS eixo_label, "
            "COALESCE(NULLIF(trim(marca), ''), 'Nao informado') AS categoria, "
            "COUNT(*) AS quantidade "
            "FROM acessos WHERE %3 AND trim(COALESCE(marca, '')) != '' "
            "GROUP BY eixo_ordem, categoria "
            "ORDER BY eixo_ordem, quantidade DESC, categoria ASC"),
        eixoSpec,
        spec);

    QSqlQuery marcasQuery;
    if (prepareAndExec(marcasQuery,
                       QStringLiteral(
                           "SELECT DISTINCT trim(marca) "
                           "FROM acessos WHERE %1 AND trim(COALESCE(marca, '')) != '' "
                           "ORDER BY trim(marca)"),
                       spec)) {
        while (marcasQuery.next()) {
            const QString marca = marcasQuery.value(0).toString().trimmed();
            if (!marca.isEmpty()) {
                snapshot.marcasDisponiveis.append(marca);
            }
        }
    }

    return snapshot;
}

QVector<RelatoriosBarItem> RelatoriosRepository::carregarModelosParaMarca(const RelatoriosFiltros &filtros,
                                                                          const QString &marca)
{
    QVector<RelatoriosBarItem> items;
    const QSqlDatabase db = QSqlDatabase::database();
    if (!db.isValid() || !db.isOpen()) {
        return items;
    }

    const QString marcaNormalizada = marca.trimmed();
    if (marcaNormalizada.isEmpty()) {
        return items;
    }

    QuerySpec spec = buildQuerySpec(filtros);
    spec.whereClause += QStringLiteral(" AND lower(trim(marca)) = lower(trim(?))");
    spec.bindValues << marcaNormalizada;

    QSqlQuery query;
    if (!prepareAndExec(query,
                        QStringLiteral(
                            "SELECT COALESCE(NULLIF(trim(modelo), ''), 'Nao informado') AS modelo, "
                            "COUNT(*) AS quantidade "
                            "FROM acessos WHERE %1 "
                            "GROUP BY modelo "
                            "ORDER BY quantidade DESC, modelo ASC"),
                        spec)) {
        return items;
    }

    while (query.next()) {
        RelatoriosBarItem item;
        item.categoria = query.value(0).toString().trimmed();
        item.quantidade = query.value(1).toInt();
        if (!item.categoria.isEmpty() && item.quantidade > 0) {
            items.append(item);
        }
    }

    return items;
}
