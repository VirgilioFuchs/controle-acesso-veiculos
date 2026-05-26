#ifndef RELATORIOSRESUMO_H
#define RELATORIOSRESUMO_H

#include <QString>
#include <QStringList>
#include <QVector>

struct RelatoriosDistribuicaoItem
{
    QString label;
    int quantidade = 0;
    int mediaPermanenciaMinutos = -1;
};

struct RelatoriosTabelaLinha
{
    QString tipoLabel;
    QString condutor;
    int mediaPermanenciaMinutos = -1;
    QString entradaDataLabel;
    QString saidaDataLabel;
    QString statusLabel;
    QString veiculoLabel;
    QString marca;
    QString modelo;
    QString veiculoCategoria;
    QString condutorCategoria;
};

struct RelatoriosBarItem
{
    QString eixoLabel;
    QString categoria;
    int quantidade = 0;
};

struct RelatoriosResumoSnapshot
{
    int totalVeiculos = 0;
    int totalEntradas = 0;
    int totalSaidas = 0;
    int mediaPermanenciaMinutos = -1;
    QVector<RelatoriosDistribuicaoItem> distribuicaoCondutores;
    QVector<RelatoriosDistribuicaoItem> distribuicaoVeiculos;
    QVector<RelatoriosTabelaLinha> tabelaLinhas;
    QVector<RelatoriosBarItem> barTiposVeiculo;
    QVector<RelatoriosBarItem> barMarcas;
    QVector<RelatoriosBarItem> barModelos;
    QStringList marcasDisponiveis;
    QString eixoTemporalLabel;
};

#endif // RELATORIOSRESUMO_H
