#ifndef ACESSOREGISTROINPUT_H
#define ACESSOREGISTROINPUT_H

#include <QDate>
#include <QString>
#include <QTime>

struct AcessoRegistroInput
{
    QString placa;
    QString marca;
    QString modelo;
    QString condutor;
    QString tipo;
    QString veiculo;
    QDate dataAcesso;
    QTime horaEntrada;
    bool editarDataHoraEntrada = false;
};

#endif // ACESSOREGISTROINPUT_H
