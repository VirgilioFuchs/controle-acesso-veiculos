#ifndef RELATORIOSREPOSITORY_H
#define RELATORIOSREPOSITORY_H

#include "../services/relatoriosfiltros.h"
#include "../services/relatoriosresumo.h"

class RelatoriosRepository
{
public:
    static RelatoriosResumoSnapshot carregarResumo(const RelatoriosFiltros &filtros);
    static QVector<RelatoriosBarItem> carregarModelosParaMarca(const RelatoriosFiltros &filtros,
                                                               const QString &marca);
};

#endif // RELATORIOSREPOSITORY_H
