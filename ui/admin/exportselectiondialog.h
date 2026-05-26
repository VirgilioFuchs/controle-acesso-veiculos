#ifndef EXPORTSELECTIONDIALOG_H
#define EXPORTSELECTIONDIALOG_H

#include <QCheckBox>
#include <QDate>
#include <QDateEdit>
#include <QDialog>
#include <QComboBox>
#include <QRadioButton>

class ExportSelectionDialog : public QDialog
{
public:
    enum class ExportFormat
    {
        Csv,
        Pdf,
        Xlsx
    };

    explicit ExportSelectionDialog(QWidget *parent = nullptr);

    bool includeUsers() const;
    bool includeDatabaseAudit() const;
    bool includeActivityLog() const;
    ExportFormat exportFormat() const;
    bool useSingleDay() const;
    QDate startDate() const;
    QDate endDate() const;

private:
    void syncDateMode();

    QCheckBox *m_usersCheck = nullptr;
    QCheckBox *m_databaseAuditCheck = nullptr;
    QCheckBox *m_activityLogCheck = nullptr;
    QComboBox *m_formatCombo = nullptr;
    QRadioButton *m_singleDayRadio = nullptr;
    QRadioButton *m_rangeRadio = nullptr;
    QDateEdit *m_singleDayEdit = nullptr;
    QDateEdit *m_startDateEdit = nullptr;
    QDateEdit *m_endDateEdit = nullptr;
};

#endif // EXPORTSELECTIONDIALOG_H
