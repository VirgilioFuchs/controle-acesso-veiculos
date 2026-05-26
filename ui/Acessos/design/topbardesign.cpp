#include "topbardesign.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QIcon>

TopBarDesign::TopBarDesign(QWidget *parent) : QWidget(parent)
{
    QHBoxLayout *topLayout = new QHBoxLayout(this);
    topLayout->setContentsMargins(0, 0, 0, 0);
    topLayout->setSpacing(12);

    setStyleSheet(
        "TopBarDesign { background-color: transparent; }"
        "QLabel { color: #e9e9e9; font-size: 14px; font-weight: 600; }"
        "QPushButton {"
        " background-color: #2b2b2b;"
        " color: #f3f3f3;"
        " border: 1px solid #4b4b4b;"
        " border-radius: 8px;"
        " min-height: 42px;"
        " padding: 0 14px;"
        " font-size: 14px;"
        " font-weight: 600;"
        "}"
        "QPushButton:hover { background-color: #363636; }"
        "QPushButton:pressed { background-color: #232323; }");

    m_btnVoltar = new QPushButton(" Voltar", this);
    m_btnVoltar->setIcon(QIcon::fromTheme("go-previous"));
    m_btnVoltar->setFixedWidth(118);

    topLayout->addWidget(m_btnVoltar);
    topLayout->addStretch();
}
