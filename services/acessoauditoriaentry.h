#ifndef ACESSOAUDITORIAENTRY_H
#define ACESSOAUDITORIAENTRY_H

#include <QDate>
#include <QString>
#include <QTime>
#include <QVector>

struct AcessoAuditoriaEntry
{
    int logId = -1;
    QString acao;
    QString adicionadoPor;
    QString ator;
    QDate dataEvento;
    QTime horaEvento;
    QString resumo;
};

using AcessoAuditoriaEntries = QVector<AcessoAuditoriaEntry>;

#endif // ACESSOAUDITORIAENTRY_H
