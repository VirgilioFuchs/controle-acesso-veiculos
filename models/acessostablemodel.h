#ifndef ACESSOSTABLEMODEL_H
#define ACESSOSTABLEMODEL_H

#include <QSqlRecord>
#include <QSqlTableModel>

class AcessosTableModel : public QSqlTableModel
{
public:
    explicit AcessosTableModel(QObject *parent = nullptr);

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

private:
    QString horarioDisplay(const QVariant &timeValue) const;
    QString saidaDisplay(const QVariant &dateValue, const QVariant &timeValue) const;
    QString permanenciaDisplay(const QSqlRecord &rowRecord) const;
    QString usuarioNome(const QVariant &usuarioIdValue) const;
    QString statusDescricao(const QVariant &statusValue) const;
};

#endif // ACESSOSTABLEMODEL_H
