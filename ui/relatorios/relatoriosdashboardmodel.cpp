#include "relatoriosdashboardmodel.h"

#include "../../services/relatoriosservice.h"

#include <QLatin1Char>
#include <QStringList>
#include <QVariantList>

#include <memory>
#include <utility>

namespace {

QString formatDurationMinutes(int totalMinutes)
{
    if (totalMinutes < 0) {
        return QStringLiteral("--");
    }

    const int hours = totalMinutes / 60;
    const int minutes = totalMinutes % 60;
    return QStringLiteral("%1h %2min")
        .arg(hours)
        .arg(minutes, 2, 10, QLatin1Char('0'));
}

QString normalizedCategoryKey(const QString &label)
{
    const QString normalized = label.normalized(QString::NormalizationForm_D);
    QString key;
    key.reserve(normalized.size());

    for (const QChar ch : normalized) {
        switch (ch.category()) {
        case QChar::Mark_NonSpacing:
        case QChar::Mark_SpacingCombining:
        case QChar::Mark_Enclosing:
            continue;
        default:
            key.append(ch.toCaseFolded());
            break;
        }
    }

    return key.trimmed();
}

QString colorForLabel(const QString &label)
{
    const QString normalized = normalizedCategoryKey(label);
    if (normalized == QStringLiteral("responsavel")) {
        return QStringLiteral("#2d9cdb");
    }
    if (normalized == QStringLiteral("funcionario")) {
        return QStringLiteral("#27ae60");
    }
    if (normalized == QStringLiteral("fornecedor")) {
        return QStringLiteral("#f2994a");
    }
    if (normalized == QStringLiteral("carro")) {
        return QStringLiteral("#4f7cff");
    }
    if (normalized == QStringLiteral("moto")) {
        return QStringLiteral("#ff8a4c");
    }
    if (normalized == QStringLiteral("van")) {
        return QStringLiteral("#34c3b3");
    }

    return QStringLiteral("#8fc2d6");
}

QVariantList distributionItems(const QVector<RelatoriosDistribuicaoItem> &items,
                               const QString &selectionType,
                               const QString &selectionValue,
                               const QString &type)
{
    QVariantList values;
    values.reserve(items.size());

    for (const RelatoriosDistribuicaoItem &item : items) {
        const bool selected = selectionType == type && selectionValue == item.label;
        const bool faded = !selectionType.isEmpty() && !selected;

        QVariantMap value;
        value.insert(QStringLiteral("label"), item.label);
        value.insert(QStringLiteral("value"), item.quantidade);
        value.insert(QStringLiteral("mediaPermanencia"), item.mediaPermanenciaMinutos);
        value.insert(QStringLiteral("color"), colorForLabel(item.label));
        value.insert(QStringLiteral("selected"), selected);
        value.insert(QStringLiteral("faded"), faded);
        values.append(value);
    }

    return values;
}

QVariantList tableItems(const QVector<RelatoriosTabelaLinha> &items)
{
    QVariantList values;
    values.reserve(items.size());

    for (const RelatoriosTabelaLinha &item : items) {
        QVariantMap value;
        value.insert(QStringLiteral("tipoLabel"), item.tipoLabel);
        value.insert(QStringLiteral("condutor"), item.condutor);
        value.insert(QStringLiteral("mediaPermanencia"),
                     item.mediaPermanenciaMinutos < 0
                         ? QStringLiteral("--")
                         : formatDurationMinutes(item.mediaPermanenciaMinutos));
        value.insert(QStringLiteral("entradaDataLabel"), item.entradaDataLabel);
        value.insert(QStringLiteral("saidaDataLabel"), item.saidaDataLabel);
        value.insert(QStringLiteral("statusLabel"), item.statusLabel);
        value.insert(QStringLiteral("veiculoLabel"), item.veiculoLabel);
        value.insert(QStringLiteral("marca"), item.marca);
        value.insert(QStringLiteral("modelo"), item.modelo);
        value.insert(QStringLiteral("veiculoCategoria"), item.veiculoCategoria);
        value.insert(QStringLiteral("condutorCategoria"), item.condutorCategoria);
        values.append(value);
    }

    return values;
}

QVariantList barItems(const QVector<RelatoriosBarItem> &items)
{
    QVariantList values;
    values.reserve(items.size());

    for (const RelatoriosBarItem &item : items) {
        QVariantMap value;
        value.insert(QStringLiteral("eixoLabel"), item.eixoLabel);
        value.insert(QStringLiteral("categoria"), item.categoria);
        value.insert(QStringLiteral("quantidade"), item.quantidade);
        values.append(value);
    }

    return values;
}

} // namespace

RelatoriosDashboardModel::RelatoriosDashboardModel(QObject *parent)
    : RelatoriosDashboardModel(std::make_shared<RelatoriosService>(), parent)
{
}

RelatoriosDashboardModel::RelatoriosDashboardModel(std::shared_ptr<RelatoriosService> relatoriosService, QObject *parent)
    : RelatoriosDashboardModel(
          [relatoriosService](const RelatoriosFiltros &filtros) {
              return relatoriosService->loadSnapshot(filtros);
          },
          [relatoriosService](const RelatoriosFiltros &filtros, const QString &marca) {
              return relatoriosService->loadModelosParaMarca(filtros, marca);
          },
          parent)
{
}

RelatoriosDashboardModel::RelatoriosDashboardModel(SnapshotProvider snapshotProvider,
                                                   ModelosProvider modelosProvider,
                                                   QObject *parent)
    : QObject(parent)
    , m_filtros(RelatoriosFiltros::createDefault())
    , m_snapshotProvider(snapshotProvider ? std::move(snapshotProvider) : SnapshotProvider())
    , m_modelosProvider(modelosProvider ? std::move(modelosProvider) : ModelosProvider())
{
}

QVariantMap RelatoriosDashboardModel::snapshot() const
{
    return buildSnapshot();
}

void RelatoriosDashboardModel::setFiltros(const RelatoriosFiltros &filtros)
{
    if (m_hasLoadedSnapshot && filtrosIguais(filtros)) {
        return;
    }

    m_filtros = filtros;
    reload();
}

void RelatoriosDashboardModel::selectCondutor(const QString &categoria)
{
    setSelection(QStringLiteral("condutor"), categoria);
}

void RelatoriosDashboardModel::selectVeiculo(const QString &categoria)
{
    setSelection(QStringLiteral("veiculo"), categoria);
}

void RelatoriosDashboardModel::selectMarca(const QString &marca)
{
    const QString normalizedMarca = marca.trimmed();
    if (normalizedMarca.isEmpty()) {
        setMarcaSelecionada(QString());
        return;
    }

    if (m_marcaSelecionada == normalizedMarca) {
        m_marcaSelecionada.clear();
        m_resumo.barModelos.clear();
        emit snapshotChanged();
        return;
    }

    m_marcaSelecionada = normalizedMarca;
    if (m_modelosProvider) {
        m_resumo.barModelos = m_modelosProvider(m_filtros, m_marcaSelecionada);
    }
    emit snapshotChanged();
}

void RelatoriosDashboardModel::setMarcaSelecionada(const QString &marca)
{
    const QString normalizedMarca = marca.trimmed();
    if (normalizedMarca.isEmpty()) {
        if (m_marcaSelecionada.isEmpty() && m_resumo.barModelos.isEmpty()) {
            return;
        }

        m_marcaSelecionada.clear();
        m_resumo.barModelos.clear();
        emit snapshotChanged();
        return;
    }

    if (m_marcaSelecionada == normalizedMarca) {
        if (m_modelosProvider) {
            m_resumo.barModelos = m_modelosProvider(m_filtros, m_marcaSelecionada);
        }
        emit snapshotChanged();
        return;
    }

    m_marcaSelecionada = normalizedMarca;
    if (m_modelosProvider) {
        m_resumo.barModelos = m_modelosProvider(m_filtros, m_marcaSelecionada);
    }
    emit snapshotChanged();
}

void RelatoriosDashboardModel::selectCard(const QString &cardId)
{
    setSelection(QStringLiteral("card"), cardId);
}

void RelatoriosDashboardModel::clearSelection()
{
    if (m_selectionType.isEmpty() && m_selectionValue.isEmpty()) {
        return;
    }

    m_selectionType.clear();
    m_selectionValue.clear();
    emit snapshotChanged();
}

void RelatoriosDashboardModel::reload()
{
    if (m_snapshotProvider) {
        m_resumo = m_snapshotProvider(m_filtros);
    } else {
        m_resumo = {};
    }
    m_hasLoadedSnapshot = true;

    if (!m_marcaSelecionada.isEmpty()) {
        if (m_modelosProvider) {
            m_resumo.barModelos = m_modelosProvider(m_filtros, m_marcaSelecionada);
        }
    }

    emit snapshotChanged();
}

bool RelatoriosDashboardModel::filtrosIguais(const RelatoriosFiltros &filtros) const
{
    return m_filtros.anoReferencia == filtros.anoReferencia
           && m_filtros.mesReferencia == filtros.mesReferencia
           && m_filtros.modo == filtros.modo
           && m_filtros.status == filtros.status
           && m_filtros.semestre == filtros.semestre
           && m_filtros.mesInicial == filtros.mesInicial
           && m_filtros.mesFinal == filtros.mesFinal
           && m_filtros.quantidadeMeses == filtros.quantidadeMeses
           && m_filtros.dataPicoHorario == filtros.dataPicoHorario
           && m_filtros.horaInicial == filtros.horaInicial
           && m_filtros.horaFinal == filtros.horaFinal
           && m_filtros.dataEspecifica == filtros.dataEspecifica
           && m_filtros.dataInicial == filtros.dataInicial
           && m_filtros.dataFinal == filtros.dataFinal
           && m_filtros.rangeDias == filtros.rangeDias
           && m_filtros.intervaloDiasExplicito == filtros.intervaloDiasExplicito;
}

void RelatoriosDashboardModel::setSelection(const QString &type, const QString &value)
{
    const QString normalizedValue = value.trimmed();
    if (normalizedValue.isEmpty()) {
        clearSelection();
        return;
    }

    if (m_selectionType == type && m_selectionValue == normalizedValue) {
        clearSelection();
        return;
    }

    m_selectionType = type;
    m_selectionValue = normalizedValue;
    emit snapshotChanged();
}

QVariantMap RelatoriosDashboardModel::buildSnapshot() const
{
    int currentTotalVeiculos = m_resumo.totalVeiculos;
    int currentMediaPermanencia = m_resumo.mediaPermanenciaMinutos;

    if (!m_selectionType.isEmpty() && !m_selectionValue.isEmpty()) {
        const QVector<RelatoriosDistribuicaoItem> *items = nullptr;
        if (m_selectionType == QStringLiteral("condutor")) {
            items = &m_resumo.distribuicaoCondutores;
        } else if (m_selectionType == QStringLiteral("veiculo")) {
            items = &m_resumo.distribuicaoVeiculos;
        }

        if (items) {
            for (const auto &item : *items) {
                if (item.label == m_selectionValue) {
                    currentTotalVeiculos = item.quantidade;
                    currentMediaPermanencia = item.mediaPermanenciaMinutos;
                    break;
                }
            }
        }
    }

    QVariantMap value;
    value.insert(QStringLiteral("totalVeiculos"), currentTotalVeiculos);
    value.insert(QStringLiteral("totalEntradas"), m_resumo.totalEntradas);
    value.insert(QStringLiteral("totalSaidas"), m_resumo.totalSaidas);
    value.insert(QStringLiteral("mediaPermanencia"), formatDurationMinutes(currentMediaPermanencia));
    value.insert(QStringLiteral("condutores"),
                 distributionItems(m_resumo.distribuicaoCondutores,
                                   m_selectionType,
                                   m_selectionValue,
                                   QStringLiteral("condutor")));
    value.insert(QStringLiteral("veiculos"),
                 distributionItems(m_resumo.distribuicaoVeiculos,
                                   m_selectionType,
                                   m_selectionValue,
                                   QStringLiteral("veiculo")));
    value.insert(QStringLiteral("tabelaLinhas"), tableItems(m_resumo.tabelaLinhas));
    value.insert(QStringLiteral("barTiposVeiculo"), barItems(m_resumo.barTiposVeiculo));
    value.insert(QStringLiteral("barMarcas"), barItems(m_resumo.barMarcas));
    value.insert(QStringLiteral("barModelos"), barItems(m_resumo.barModelos));
    value.insert(QStringLiteral("marcasDisponiveis"), m_resumo.marcasDisponiveis);
    value.insert(QStringLiteral("eixoTemporalLabel"), m_resumo.eixoTemporalLabel);
    value.insert(QStringLiteral("marcaSelecionada"), m_marcaSelecionada);
    value.insert(QStringLiteral("selectionType"), m_selectionType);
    value.insert(QStringLiteral("selectionValue"), m_selectionValue);
    value.insert(QStringLiteral("isEmpty"),
                 m_resumo.totalVeiculos == 0
                     && m_resumo.distribuicaoCondutores.isEmpty()
                     && m_resumo.distribuicaoVeiculos.isEmpty()
                     && m_resumo.tabelaLinhas.isEmpty()
                     && m_resumo.barTiposVeiculo.isEmpty()
                     && m_resumo.barMarcas.isEmpty()
                     && m_resumo.barModelos.isEmpty());

    return value;
}
