#ifndef DELETEACCESSDIALOG_H
#define DELETEACCESSDIALOG_H

#include <QDialog>
#include <QString>

class QDialogButtonBox;
class QLabel;
class QPlainTextEdit;

class DeleteAccessDialog : public QDialog
{
public:
    explicit DeleteAccessDialog(QWidget *parent = nullptr);

    void setRecordSummary(const QString &summary);
    QString reasonText() const;

protected:
    void accept() override;

private:
    bool validateLocalState(QString &errorMsg) const;

    QLabel *m_summaryLabel;
    QPlainTextEdit *m_reasonEdit;
    QDialogButtonBox *m_buttonBox;
};

#endif // DELETEACCESSDIALOG_H
