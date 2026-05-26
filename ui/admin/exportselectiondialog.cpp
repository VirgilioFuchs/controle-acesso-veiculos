#include "exportselectiondialog.h"

#include <QDate>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QVBoxLayout>

ExportSelectionDialog::ExportSelectionDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Selecionar exportacao"));
    resize(420, 320);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(QStringLiteral("Selecione os blocos que devem entrar na exportacao:"), this));

    m_usersCheck = new QCheckBox(QStringLiteral("Usuarios"), this);
    m_usersCheck->setChecked(true);
    m_databaseAuditCheck = new QCheckBox(QStringLiteral("Auditoria do banco"), this);
    m_databaseAuditCheck->setChecked(true);
    m_activityLogCheck = new QCheckBox(QStringLiteral("Log de atividade"), this);
    m_activityLogCheck->setChecked(true);
    m_formatCombo = new QComboBox(this);
    m_formatCombo->addItem(QStringLiteral("CSV"));
    m_formatCombo->addItem(QStringLiteral("PDF"));
    m_formatCombo->addItem(QStringLiteral("XLSX"));

    layout->addWidget(m_usersCheck);
    layout->addWidget(m_databaseAuditCheck);
    layout->addWidget(m_activityLogCheck);
    layout->addWidget(new QLabel(QStringLiteral("Formato da exportacao:"), this));
    layout->addWidget(m_formatCombo);

    auto *dateGroup = new QGroupBox(QStringLiteral("Filtro de data da exportacao"), this);
    auto *dateLayout = new QVBoxLayout(dateGroup);

    m_singleDayRadio = new QRadioButton(QStringLiteral("Um dia especifico"), dateGroup);
    m_rangeRadio = new QRadioButton(QStringLiteral("Periodo entre duas datas"), dateGroup);
    m_singleDayRadio->setChecked(true);

    m_singleDayEdit = new QDateEdit(QDate::currentDate(), dateGroup);
    m_singleDayEdit->setCalendarPopup(true);
    m_singleDayEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));

    m_startDateEdit = new QDateEdit(QDate::currentDate().addDays(-7), dateGroup);
    m_startDateEdit->setCalendarPopup(true);
    m_startDateEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));

    m_endDateEdit = new QDateEdit(QDate::currentDate(), dateGroup);
    m_endDateEdit->setCalendarPopup(true);
    m_endDateEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));

    auto *singleDayForm = new QFormLayout();
    singleDayForm->addRow(QStringLiteral("Dia:"), m_singleDayEdit);

    auto *rangeForm = new QFormLayout();
    rangeForm->addRow(QStringLiteral("De:"), m_startDateEdit);
    rangeForm->addRow(QStringLiteral("Ate:"), m_endDateEdit);

    dateLayout->addWidget(m_singleDayRadio);
    dateLayout->addLayout(singleDayForm);
    dateLayout->addWidget(m_rangeRadio);
    dateLayout->addLayout(rangeForm);
    layout->addWidget(dateGroup);
    layout->addStretch(1);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_singleDayRadio, &QRadioButton::toggled, this, [this]() {
        syncDateMode();
    });
    connect(m_rangeRadio, &QRadioButton::toggled, this, [this]() {
        syncDateMode();
    });
    layout->addWidget(buttons);

    syncDateMode();
}

bool ExportSelectionDialog::includeUsers() const
{
    return m_usersCheck && m_usersCheck->isChecked();
}

bool ExportSelectionDialog::includeDatabaseAudit() const
{
    return m_databaseAuditCheck && m_databaseAuditCheck->isChecked();
}

bool ExportSelectionDialog::includeActivityLog() const
{
    return m_activityLogCheck && m_activityLogCheck->isChecked();
}

ExportSelectionDialog::ExportFormat ExportSelectionDialog::exportFormat() const
{
    if (!m_formatCombo) {
        return ExportFormat::Csv;
    }

    switch (m_formatCombo->currentIndex()) {
    case 1:
        return ExportFormat::Pdf;
    case 2:
        return ExportFormat::Xlsx;
    default:
        return ExportFormat::Csv;
    }
}

bool ExportSelectionDialog::useSingleDay() const
{
    return m_singleDayRadio && m_singleDayRadio->isChecked();
}

QDate ExportSelectionDialog::startDate() const
{
    if (useSingleDay()) {
        return m_singleDayEdit ? m_singleDayEdit->date() : QDate::currentDate();
    }

    return m_startDateEdit ? m_startDateEdit->date() : QDate::currentDate();
}

QDate ExportSelectionDialog::endDate() const
{
    if (useSingleDay()) {
        return m_singleDayEdit ? m_singleDayEdit->date() : QDate::currentDate();
    }

    return m_endDateEdit ? m_endDateEdit->date() : QDate::currentDate();
}

void ExportSelectionDialog::syncDateMode()
{
    const bool singleDay = useSingleDay();
    if (m_singleDayEdit) {
        m_singleDayEdit->setEnabled(singleDay);
    }
    if (m_startDateEdit) {
        m_startDateEdit->setEnabled(!singleDay);
    }
    if (m_endDateEdit) {
        m_endDateEdit->setEnabled(!singleDay);
    }
}
