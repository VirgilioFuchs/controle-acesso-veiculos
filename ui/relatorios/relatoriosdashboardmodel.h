#ifndef RELATORIOSDASHBOARDMODEL_H
#define RELATORIOSDASHBOARDMODEL_H

#include "../../services/relatoriosfiltros.h"
#include "../../services/relatoriosresumo.h"

#include <QObject>
#include <QVariantMap>

#include <functional>
#include <memory>

class RelatoriosService;

class RelatoriosDashboardModel : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap snapshot READ snapshot NOTIFY snapshotChanged)

public:
    using SnapshotProvider = std::function<RelatoriosResumoSnapshot(const RelatoriosFiltros &)>;
    using ModelosProvider = std::function<QVector<RelatoriosBarItem>(const RelatoriosFiltros &, const QString &)>;

    explicit RelatoriosDashboardModel(QObject *parent = nullptr);
    explicit RelatoriosDashboardModel(std::shared_ptr<RelatoriosService> relatoriosService, QObject *parent = nullptr);
    explicit RelatoriosDashboardModel(SnapshotProvider snapshotProvider,
                                      ModelosProvider modelosProvider = ModelosProvider(),
                                      QObject *parent = nullptr);

    QVariantMap snapshot() const;
    void setFiltros(const RelatoriosFiltros &filtros);

    Q_INVOKABLE void selectCondutor(const QString &categoria);
    Q_INVOKABLE void selectVeiculo(const QString &categoria);
    Q_INVOKABLE void selectMarca(const QString &marca);
    Q_INVOKABLE void setMarcaSelecionada(const QString &marca);
    Q_INVOKABLE void selectCard(const QString &cardId);
    Q_INVOKABLE void clearSelection();

signals:
    void snapshotChanged();

private:
    void reload();
    void setSelection(const QString &type, const QString &value);
    QVariantMap buildSnapshot() const;
    bool filtrosIguais(const RelatoriosFiltros &filtros) const;

    RelatoriosFiltros m_filtros;
    RelatoriosResumoSnapshot m_resumo;
    SnapshotProvider m_snapshotProvider;
    ModelosProvider m_modelosProvider;
    QString m_selectionType;
    QString m_selectionValue;
    QString m_marcaSelecionada;
    bool m_hasLoadedSnapshot = false;
};

#endif // RELATORIOSDASHBOARDMODEL_H
