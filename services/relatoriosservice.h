#ifndef RELATORIOSSERVICE_H
#define RELATORIOSSERVICE_H

#include "relatoriosfiltros.h"
#include "relatoriosresumo.h"

class RelatoriosService
{
public:
    RelatoriosResumoSnapshot loadSnapshot(const RelatoriosFiltros &filtros) const;
    QVector<RelatoriosBarItem> loadModelosParaMarca(const RelatoriosFiltros &filtros,
                                                    const QString &marca) const;
};

#endif // RELATORIOSSERVICE_H
