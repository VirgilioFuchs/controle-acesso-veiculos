#include "deleteaccessdialog.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

DeleteAccessDialog::DeleteAccessDialog(QWidget *parent)
    : QDialog(parent)
    , m_summaryLabel(new QLabel(this))
    , m_reasonEdit(new QPlainTextEdit(this))
    , m_buttonBox(new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this))
{
    setModal(true);
    setWindowTitle(QStringLiteral("Excluir registro"));
    setMinimumWidth(520);
    setStyleSheet(
        "QDialog { background-color: #151515; color: #f1f1f1; }"
        "QLabel { color: #efefef; font-size: 14px; }"
        "QPlainTextEdit {"
        " background-color: #202020;"
        " color: #f2f2f2;"
        " border: 1px solid #3f3f3f;"
        " border-radius: 6px;"
        " padding: 8px 10px;"
        " selection-background-color: #4f5f68;"
        " selection-color: #ffffff;"
        "}"
        "QPlainTextEdit:focus { border: 1px solid #71838d; }"
        "QPushButton {"
        " min-height: 38px;"
        " padding: 0 16px;"
        " border-radius: 7px;"
        " border: 1px solid #4c4c4c;"
        " background-color: #2b2b2b;"
        " color: #f2f2f2;"
        " font-weight: 600;"
        "}"
        "QPushButton:hover { background-color: #343434; }"
        "QPushButton:pressed { background-color: #232323; }");

    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(16, 16, 16, 16);
    rootLayout->setSpacing(12);

    m_summaryLabel->setWordWrap(true);
    m_summaryLabel->setObjectName("deleteAccessSummary");
    m_summaryLabel->setText(QStringLiteral("Confirme os dados da exclusao."));

    m_reasonEdit->setObjectName("deleteAccessReason");
    m_reasonEdit->setPlaceholderText(QStringLiteral("Explique o motivo da exclusao"));
    m_reasonEdit->setMinimumHeight(110);

    m_buttonBox->button(QDialogButtonBox::Ok)->setText(QStringLiteral("Excluir"));
    m_buttonBox->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("Cancelar"));

    connect(m_buttonBox, &QDialogButtonBox::accepted, this, &DeleteAccessDialog::accept);
    connect(m_buttonBox, &QDialogButtonBox::rejected, this, &DeleteAccessDialog::reject);

    rootLayout->addWidget(m_summaryLabel);
    rootLayout->addWidget(m_reasonEdit);
    rootLayout->addWidget(m_buttonBox);
}

void DeleteAccessDialog::setRecordSummary(const QString &summary)
{
    m_summaryLabel->setText(summary.trimmed().isEmpty() ? QStringLiteral("Confirme os dados da exclusao.") : summary.trimmed());
}

QString DeleteAccessDialog::reasonText() const
{
    return m_reasonEdit->toPlainText().trimmed();
}

bool DeleteAccessDialog::validateLocalState(QString &errorMsg) const
{
    if (reasonText().isEmpty()) {
        errorMsg = QStringLiteral("O motivo da exclusao e obrigatorio.");
        return false;
    }
    return true;
}

void DeleteAccessDialog::accept()
{
    QString errorMsg;
    if (!validateLocalState(errorMsg)) {
        QMessageBox::warning(this, QStringLiteral("Aviso"), errorMsg);
        return;
    }

    QDialog::accept();
}
