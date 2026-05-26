#include "initialform.h"

#include "../navigation/navigationcatalog.h"
#include "../../services/useractivitylogger.h"

#include <QIcon>
#include <QSpacerItem>
#include <QWidget>

InitialForm::InitialForm(const AuthenticatedUser &user, QWidget *parent)
    : QMainWindow(parent)
{
    setupUi(user);
}

InitialForm::~InitialForm()
{
}

void InitialForm::setupUi(const AuthenticatedUser &user)
{
    setWindowTitle("Controle de Acesso de Veiculos - Inicio");
    resize(1024, 768);

    auto *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    auto *mainLayout = new QVBoxLayout(centralWidget);

    auto *topBarLayout = new QHBoxLayout();
    auto *topSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);
    const QString roleLabel = user.isAdmin() ? QStringLiteral("admin") : QStringLiteral("porteiro");
    lblUserName = new QLabel(QStringLiteral("Usuario logado: %1 (%2)").arg(user.name, roleLabel), this);
    QFont font = lblUserName->font();
    font.setPointSize(12);
    font.setBold(true);
    lblUserName->setFont(font);

    btnLogout = new QToolButton(this);
    btnLogout->setObjectName("btnLogout");
    btnLogout->setToolButtonStyle(Qt::ToolButtonTextOnly);
    btnLogout->setAutoRaise(true);
    btnLogout->setCursor(Qt::PointingHandCursor);
    NavigationCatalog::decorateButton(btnLogout, NavigationCatalog::homeLogout());

    topBarLayout->addItem(topSpacer);
    topBarLayout->addWidget(lblUserName);
    topBarLayout->addSpacing(12);
    topBarLayout->addWidget(btnLogout);

    auto *centerLayout = new QHBoxLayout();

    btnAcessos = new QToolButton(this);
    btnAcessos->setObjectName("btnAcessos");
    btnAcessos->setIcon(QIcon(":/images/acesso.svg"));
    btnAcessos->setIconSize(QSize(64, 64));
    btnAcessos->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    btnAcessos->setFixedSize(180, 150);
    NavigationCatalog::decorateButton(btnAcessos, NavigationCatalog::homeAccessos());

    btnRelatorios = new QToolButton(this);
    btnRelatorios->setObjectName("btnRelatorios");
    btnRelatorios->setIcon(QIcon(":/images/grafico.svg"));
    btnRelatorios->setIconSize(QSize(64, 64));
    btnRelatorios->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    btnRelatorios->setFixedSize(180, 150);
    NavigationCatalog::decorateButton(btnRelatorios, NavigationCatalog::homeRelatorios());

    centerLayout->setSpacing(28);
    centerLayout->addWidget(btnAcessos);
    centerLayout->addWidget(btnRelatorios);

    if (user.isAdmin()) {
        btnAdminUsers = new QToolButton(this);
        btnAdminUsers->setObjectName("btnAdminUsers");
        btnAdminUsers->setIcon(QIcon(":/images/admin-perfil.svg"));
        btnAdminUsers->setIconSize(QSize(64, 64));
        btnAdminUsers->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        btnAdminUsers->setFixedSize(180, 150);
        NavigationCatalog::decorateButton(btnAdminUsers, NavigationCatalog::homeAdminUsers());

        btnAdminAudit = new QToolButton(this);
        btnAdminAudit->setObjectName("btnAdminAudit");
        btnAdminAudit->setIcon(QIcon(":/images/folha-escrita.svg"));
        btnAdminAudit->setIconSize(QSize(64, 64));
        btnAdminAudit->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        btnAdminAudit->setFixedSize(180, 150);
        NavigationCatalog::decorateButton(btnAdminAudit, NavigationCatalog::homeAdminAudit());

        centerLayout->addWidget(btnAdminUsers);
        centerLayout->addWidget(btnAdminAudit);
    }

    centerLayout->setAlignment(Qt::AlignCenter);

    mainLayout->addLayout(topBarLayout);
    mainLayout->addStretch(1);
    mainLayout->addLayout(centerLayout);
    mainLayout->addStretch(1);

    connect(btnAcessos, &QToolButton::clicked, this, &InitialForm::openAcessos);
    connect(btnRelatorios, &QToolButton::clicked, this, &InitialForm::openRelatorios);

    if (btnAdminUsers) {
        connect(btnAdminUsers, &QToolButton::clicked, this, &InitialForm::openAdminUsers);
    }

    if (btnAdminAudit) {
        connect(btnAdminAudit, &QToolButton::clicked, this, &InitialForm::openAdminAudit);
    }

    connect(btnLogout, &QToolButton::clicked, this, &InitialForm::logout);
}

void InitialForm::openAcessos()
{
    UserActivityLogger::logEvent(2, 106, 202, QStringLiteral("clique_menu_acessos"));
    if (onAcessosClicked) {
        onAcessosClicked();
    }
}

void InitialForm::openRelatorios()
{
    UserActivityLogger::logEvent(2, 107, 202, QStringLiteral("clique_menu_relatorios"));
    if (onRelatoriosClicked) {
        onRelatoriosClicked();
    }
}

void InitialForm::openAdminUsers()
{
    UserActivityLogger::logEvent(8, 117, 202, QStringLiteral("clique_menu_admin_usuarios"));
    if (onAdminUsersClicked) {
        onAdminUsersClicked();
    }
}

void InitialForm::openAdminAudit()
{
    UserActivityLogger::logEvent(9, 118, 202, QStringLiteral("clique_menu_admin_auditoria"));
    if (onAdminAuditClicked) {
        onAdminAuditClicked();
    }
}

void InitialForm::logout()
{
    UserActivityLogger::logEvent(2, 108, 202, QStringLiteral("clique_logout"));
    if (onLogoutClicked) {
        onLogoutClicked();
    }
}
