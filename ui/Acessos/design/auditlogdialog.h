#ifndef AUDITLOGDIALOG_H
#define AUDITLOGDIALOG_H

#include "../../../services/acessoauditoriaentry.h"

#include <QDialog>

class QLabel;
class QTableWidget;

class AuditLogDialog : public QDialog
{
public:
    explicit AuditLogDialog(QWidget *parent = nullptr);

    void setRecordSummary(const QString &summary);
    void setEntries(const AcessoAuditoriaEntries &entries);

private:
    QLabel *m_summaryLabel;
    QLabel *m_emptyLabel;
    QTableWidget *m_table;
};

#endif // AUDITLOGDIALOG_H
