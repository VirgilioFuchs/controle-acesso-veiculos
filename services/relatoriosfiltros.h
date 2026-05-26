#ifndef RELATORIOSFILTROS_H
#define RELATORIOSFILTROS_H

#include <QDate>
#include <QTime>

enum class RelatoriosRecorteModo
{
    MesReferencia = 0,
    Semestre,
    QuantidadeMeses,
    PicoHorario,
    DataEspecifica,
    RangeDias
};

enum class RelatoriosStatusFiltro
{
    Todos = -1,
    Saiu = 0,
    Entrou = 1
};

struct RelatoriosFiltros
{
    int anoReferencia = 0;
    int mesReferencia = 0;
    RelatoriosRecorteModo modo = RelatoriosRecorteModo::MesReferencia;
    RelatoriosStatusFiltro status = RelatoriosStatusFiltro::Todos;
    int semestre = 1;
    int mesInicial = 0;
    int mesFinal = 0;
    int quantidadeMeses = 3;
    QDate dataPicoHorario;
    QTime horaInicial = QTime(8, 0);
    QTime horaFinal = QTime(18, 0);
    QDate dataEspecifica;
    QDate dataInicial;
    QDate dataFinal;
    int rangeDias = 15;
    bool intervaloDiasExplicito = false;

    static RelatoriosFiltros createDefault(const QDate &referenceDate = QDate::currentDate())
    {
        RelatoriosFiltros filters;
        filters.anoReferencia = referenceDate.year();
        filters.mesReferencia = referenceDate.month();
        filters.semestre = referenceDate.month() <= 6 ? 1 : 2;
        filters.mesInicial = referenceDate.month();
        filters.mesFinal = referenceDate.month();
        filters.dataPicoHorario = referenceDate;
        filters.dataEspecifica = referenceDate;
        filters.dataInicial = referenceDate.addDays(-15);
        filters.dataFinal = referenceDate;
        filters.rangeDias = 15;
        return filters;
    }
};

#endif // RELATORIOSFILTROS_H
