#include "acessostablemodel.h"

#include "../validators/validators.h"

#include <QDate>
#include <QDateTime>
#include <QHash>
#include <QSqlField>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QTime>

namespace {

QDate parseDateValue(const QVariant &dateValue)
{
    if (!dateValue.isValid() || dateValue.isNull()) {
        return {};
    }

    const QString rawValue = dateValue.toString().trimmed();
    QDate parsed = QDate::fromString(rawValue, Qt::ISODate);
    if (!parsed.isValid()) {
        parsed = QDate::fromString(rawValue, "dd/MM/yyyy");
    }

    return parsed;
}

QTime parseTimeValue(const QVariant &timeValue)
{
    if (!timeValue.isValid() || timeValue.isNull()) {
        return {};
    }

    const QString rawValue = timeValue.toString().trimmed();
    QTime parsed = QTime::fromString(rawValue, "HH:mm:ss");
    if (!parsed.isValid()) {
        parsed = QTime::fromString(rawValue, "HH:mm");
    }

    return parsed;
}

QString pluralizedLabel(qint64 value, const QString &singular, const QString &plural)
{
    return value == 1 ? singular : plural;
}

}

AcessosTableModel::AcessosTableModel(QObject *parent)
    : QSqlTableModel(parent)
{
}

QVariant AcessosTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) {
        return {};
    }

    if (role == Qt::DisplayRole) {
        const QSqlRecord headerRecord = this->record();
        if (index.column() < headerRecord.count()) {
            const QString fieldName = headerRecord.fieldName(index.column());
            const QVariant value = QSqlTableModel::data(index, Qt::EditRole);

            if (fieldName == "status") {
                return statusDescricao(value);
            }

            if (fieldName == "placa") {
                return Validators::formatPlateDisplay(value.toString());
            }

            if (fieldName == "usuario_id") {
                return usuarioNome(value);
            }

            if (fieldName == "hora_entrada") {
                return horarioDisplay(value);
            }

            if (fieldName == "hora_saida") {
                const QSqlRecord rowRecord = QSqlTableModel::record(index.row());
                return saidaDisplay(rowRecord.value("data_saida"), value);
            }

            if (fieldName == "data_saida") {
                const QSqlRecord rowRecord = QSqlTableModel::record(index.row());
                return permanenciaDisplay(rowRecord);
            }
        }
    }

    return QSqlTableModel::data(index, role);
}

QVariant AcessosTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole) {
        const QSqlRecord record = this->record();
        if (section < record.count()) {
            const QString fieldName = record.fieldName(section);

            if (fieldName == "acesso_id") return "ID";
            if (fieldName == "placa") return "Placa";
            if (fieldName == "marca") return "Marca";
            if (fieldName == "modelo") return "Modelo";
            if (fieldName == "condutor") return "Condutor";
            if (fieldName == "tipo") return "Tipo";
            if (fieldName == "veiculo") return "Veiculo";
            if (fieldName == "data_acesso") return "Data Entrada";
            if (fieldName == "hora_entrada") return "Entrada";
            if (fieldName == "data_saida") return "Permanencia";
            if (fieldName == "hora_saida") return "Saida";
            if (fieldName == "status") return "Status";
            if (fieldName == "usuario_id") return "Usuario";
        }
    }

    return QSqlTableModel::headerData(section, orientation, role);
}

QString AcessosTableModel::horarioDisplay(const QVariant &timeValue) const
{
    const QTime parsed = parseTimeValue(timeValue);
    if (!parsed.isValid()) {
        return timeValue.toString();
    }

    return parsed.toString("HH:mm");
}

QString AcessosTableModel::saidaDisplay(const QVariant &dateValue, const QVariant &timeValue) const
{
    if ((!dateValue.isValid() || dateValue.isNull()) && (!timeValue.isValid() || timeValue.isNull())) {
        return {};
    }

    const QDate parsedDate = parseDateValue(dateValue);
    const QString dateRaw = dateValue.toString();
    const QString timeRaw = horarioDisplay(timeValue);

    const QString formattedDate = parsedDate.isValid() ? parsedDate.toString("dd/MM/yyyy") : dateRaw;
    if (formattedDate.isEmpty()) {
        return timeRaw;
    }
    if (timeRaw.isEmpty()) {
        return formattedDate;
    }

    return formattedDate + " " + timeRaw;
}

QString AcessosTableModel::permanenciaDisplay(const QSqlRecord &rowRecord) const
{
    const QDate dataEntrada = parseDateValue(rowRecord.value("data_acesso"));
    const QTime horaEntrada = parseTimeValue(rowRecord.value("hora_entrada"));
    const QDate dataSaida = parseDateValue(rowRecord.value("data_saida"));
    const QTime horaSaida = parseTimeValue(rowRecord.value("hora_saida"));

    if (!dataSaida.isValid() || !horaSaida.isValid()) {
        return QStringLiteral("Em andamento");
    }

    if (!dataEntrada.isValid() || !horaEntrada.isValid()) {
        return {};
    }

    const QDateTime entrada(dataEntrada, horaEntrada);
    const QDateTime saida(dataSaida, horaSaida);
    if (!entrada.isValid() || !saida.isValid() || entrada > saida) {
        return {};
    }

    const qint64 totalMinutes = entrada.secsTo(saida) / 60;
    if (totalMinutes < 60) {
        return QStringLiteral("%1 %2")
            .arg(totalMinutes)
            .arg(pluralizedLabel(totalMinutes, QStringLiteral("minuto"), QStringLiteral("minutos")));
    }

    const qint64 totalDays = totalMinutes / (24 * 60);
    const qint64 remainingMinutes = totalMinutes % (24 * 60);
    const qint64 totalHours = remainingMinutes / 60;
    const qint64 minutes = remainingMinutes % 60;

    if (totalDays >= 1) {
        return QStringLiteral("%1 %2 %3 %4 e %5 %6")
            .arg(totalDays)
            .arg(pluralizedLabel(totalDays, QStringLiteral("dia"), QStringLiteral("dias")))
            .arg(totalHours)
            .arg(pluralizedLabel(totalHours, QStringLiteral("hora"), QStringLiteral("horas")))
            .arg(minutes)
            .arg(pluralizedLabel(minutes, QStringLiteral("minuto"), QStringLiteral("minutos")));
    }

    return QStringLiteral("%1 %2 e %3 %4")
        .arg(totalHours)
        .arg(pluralizedLabel(totalHours, QStringLiteral("hora"), QStringLiteral("horas")))
        .arg(minutes)
        .arg(pluralizedLabel(minutes, QStringLiteral("minuto"), QStringLiteral("minutos")));
}

QString AcessosTableModel::usuarioNome(const QVariant &usuarioIdValue) const
{
    static QHash<int, QString> cache;

    if (!usuarioIdValue.isValid() || usuarioIdValue.isNull()) {
        return {};
    }

    bool ok = false;
    const int usuarioId = usuarioIdValue.toInt(&ok);
    if (!ok) {
        return usuarioIdValue.toString();
    }

    const auto cached = cache.constFind(usuarioId);
    if (cached != cache.cend()) {
        return *cached;
    }

    QSqlQuery query;
    query.prepare("SELECT usuario_nome FROM usuarios WHERE usuario_id = ?");
    query.addBindValue(usuarioId);
    if (query.exec() && query.next()) {
        const QString nome = query.value(0).toString();
        cache.insert(usuarioId, nome);
        return nome;
    }

    return QString::number(usuarioId);
}

QString AcessosTableModel::statusDescricao(const QVariant &statusValue) const
{
    if (!statusValue.isValid() || statusValue.isNull()) {
        return {};
    }

    return statusValue.toInt() == 1 ? "Entrou" : "Saiu";
}
