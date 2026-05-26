#include "relatoriosservice.h"

#include "../repositories/relatoriosrepository.h"

RelatoriosResumoSnapshot RelatoriosService::loadSnapshot(const RelatoriosFiltros &filtros) const
{
    return RelatoriosRepository::carregarResumo(filtros);
}

QVector<RelatoriosBarItem> RelatoriosService::loadModelosParaMarca(const RelatoriosFiltros &filtros,
                                                                   const QString &marca) const
{
    return RelatoriosRepository::carregarModelosParaMarca(filtros, marca);
}
