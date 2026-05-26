#include "auditlogdialog.h"

#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

AuditLogDialog::AuditLogDialog(QWidget *parent)
    : QDialog(parent)
    , m_summaryLabel(new QLabel(this))
    , m_emptyLabel(new QLabel(QStringLiteral("Nenhum log encontrado para este registro."), this))
    , m_table(new QTableWidget(this))
{
    setModal(true);
    setWindowTitle(QStringLiteral("Auditoria do registro"));
    resize(920, 460);
    setStyleSheet(
        "QDialog { background-color: #151515; color: #f1f1f1; }"
        "QLabel { color: #efefef; font-size: 14px; }"
        "QTableWidget {"
        " background-color: #191919;"
        " color: #f3f3f3;"
        " border: 1px solid #303030;"
        " gridline-color: #353535;"
        " selection-background-color: #4f5f68;"
        " selection-color: #ffffff;"
        "}"
        "QHeaderView::section {"
        " background-color: #2a2a2a;"
        " color: #f3f3f3;"
        " padding: 6px 8px;"
        " border: 1px solid #3a3a3a;"
        " font-weight: 600;"
        "}"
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
    m_summaryLabel->setText(QStringLiteral("Registro selecionado."));

    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setStyleSheet(QStringLiteral("color: #cfcfcf; font-size: 15px; font-weight: 600;"));
    m_emptyLabel->hide();

    m_table->setColumnCount(6);
    m_table->setHorizontalHeaderLabels({
        QStringLiteral("Data"),
        QStringLiteral("Hora"),
        QStringLiteral("Adicionado por"),
        QStringLiteral("Ator"),
        QStringLiteral("Acao"),
        QStringLiteral("Resumo")
    });
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(true);
    m_table->setWordWrap(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);

    auto *closeButton = new QPushButton(QStringLiteral("Fechar"), this);
    connect(closeButton, &QPushButton::clicked, this, &AuditLogDialog::accept);

    rootLayout->addWidget(m_summaryLabel);
    rootLayout->addWidget(m_emptyLabel);
    rootLayout->addWidget(m_table, 1);
    rootLayout->addWidget(closeButton, 0, Qt::AlignRight);
}

void AuditLogDialog::setRecordSummary(const QString &summary)
{
    m_summaryLabel->setText(summary.trimmed().isEmpty() ? QStringLiteral("Registro selecionado.") : summary.trimmed());
}

void AuditLogDialog::setEntries(const AcessoAuditoriaEntries &entries)
{
    m_table->setRowCount(entries.size());

    for (int row = 0; row < entries.size(); ++row) {
        const auto &entry = entries.at(row);
        m_table->setItem(row, 0, new QTableWidgetItem(entry.dataEvento.isValid() ? entry.dataEvento.toString(QStringLiteral("dd/MM/yyyy")) : QString()));
        m_table->setItem(row, 1, new QTableWidgetItem(entry.horaEvento.isValid() ? entry.horaEvento.toString(QStringLiteral("HH:mm:ss")) : QString()));
        m_table->setItem(row, 2, new QTableWidgetItem(entry.adicionadoPor));
        m_table->setItem(row, 3, new QTableWidgetItem(entry.ator));
        m_table->setItem(row, 4, new QTableWidgetItem(entry.acao));
        m_table->setItem(row, 5, new QTableWidgetItem(entry.resumo));
    }

    const bool hasEntries = !entries.isEmpty();
    m_table->setVisible(hasEntries);
    m_emptyLabel->setVisible(!hasEntries);
}
