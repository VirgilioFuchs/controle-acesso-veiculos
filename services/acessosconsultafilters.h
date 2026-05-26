#ifndef ACESSOSCONSULTAFILTERS_H
#define ACESSOSCONSULTAFILTERS_H

#include <QMetaType>
#include <QString>
#include <QDate>
#include <QTime>

struct AcessosConsultaFilters
{
    // Standard fields (now using escaped LIKE filtering per user feedback)
    QString marca;
    QString placa;
    QString modelo;
    QString condutor;
    QString idText;
    QString legacySearch;

    // Advanced fields
    bool periodoAtivo = false;
    QDate dataInicial;
    QDate dataFinal;

    bool permanenciaAtiva = false;
    int permanenciaMinutos = 0;

    bool horarioAtivo = false;
    QTime horaInicial;
    QTime horaFinal;

    bool horarioEntradaAtivo = false;
    QTime horaEntradaInicial;
    QTime horaEntradaFinal;

    QString veiculoTipo;
    QString condutorTipo;
};

inline bool operator==(const AcessosConsultaFilters &lhs, const AcessosConsultaFilters &rhs)
{
    return lhs.marca == rhs.marca &&
           lhs.placa == rhs.placa &&
           lhs.modelo == rhs.modelo &&
           lhs.condutor == rhs.condutor &&
           lhs.idText == rhs.idText &&
           lhs.legacySearch == rhs.legacySearch &&
           lhs.periodoAtivo == rhs.periodoAtivo &&
           lhs.dataInicial == rhs.dataInicial &&
           lhs.dataFinal == rhs.dataFinal &&
           lhs.permanenciaAtiva == rhs.permanenciaAtiva &&
           lhs.permanenciaMinutos == rhs.permanenciaMinutos &&
           lhs.horarioAtivo == rhs.horarioAtivo &&
           lhs.horaInicial == rhs.horaInicial &&
           lhs.horaFinal == rhs.horaFinal &&
           lhs.horarioEntradaAtivo == rhs.horarioEntradaAtivo &&
           lhs.horaEntradaInicial == rhs.horaEntradaInicial &&
           lhs.horaEntradaFinal == rhs.horaEntradaFinal &&
           lhs.veiculoTipo == rhs.veiculoTipo &&
           lhs.condutorTipo == rhs.condutorTipo;
}

inline bool operator!=(const AcessosConsultaFilters &lhs, const AcessosConsultaFilters &rhs)
{
    return !(lhs == rhs);
}

Q_DECLARE_METATYPE(AcessosConsultaFilters)

#endif // ACESSOSCONSULTAFILTERS_H
