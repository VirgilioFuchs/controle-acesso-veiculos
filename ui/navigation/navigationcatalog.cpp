#include "navigationcatalog.h"

namespace NavigationCatalog {

namespace {

const ActionSpec &specHomeAccessos()
{
    static const ActionSpec spec{
        QStringLiteral("home_accessos"),
        QStringLiteral("Acessos"),
        QKeySequence(QStringLiteral("Ctrl+1")),
        Visibility::All,
    };
    return spec;
}

const ActionSpec &specHomeRelatorios()
{
    static const ActionSpec spec{
        QStringLiteral("home_relatorios"),
        QStringLiteral("Relatorios"),
        QKeySequence(QStringLiteral("Ctrl+2")),
        Visibility::All,
    };
    return spec;
}

const ActionSpec &specHomeAdminUsers()
{
    static const ActionSpec spec{
        QStringLiteral("home_admin_users"),
        QStringLiteral("Usuarios"),
        QKeySequence(QStringLiteral("Ctrl+3")),
        Visibility::AdminOnly,
    };
    return spec;
}

const ActionSpec &specHomeAdminAudit()
{
    static const ActionSpec spec{
        QStringLiteral("home_admin_audit"),
        QStringLiteral("Auditoria"),
        QKeySequence(QStringLiteral("Ctrl+4")),
        Visibility::AdminOnly,
    };
    return spec;
}

const ActionSpec &specHomeLogout()
{
    static const ActionSpec spec{
        QStringLiteral("home_logout"),
        QStringLiteral("Sair"),
        QKeySequence(QStringLiteral("Ctrl+Q")),
        Visibility::All,
    };
    return spec;
}

const ActionSpec &specAccessInserir()
{
    static const ActionSpec spec{
        QStringLiteral("access_inserir"),
        QStringLiteral("Inserir"),
        QKeySequence(QStringLiteral("Ctrl+N")),
        Visibility::All,
    };
    return spec;
}

const ActionSpec &specAccessAlterar()
{
    static const ActionSpec spec{
        QStringLiteral("access_alterar"),
        QStringLiteral("Alterar"),
        QKeySequence(QStringLiteral("F2")),
        Visibility::All,
    };
    return spec;
}

const ActionSpec &specAccessExcluir()
{
    static const ActionSpec spec{
        QStringLiteral("access_excluir"),
        QStringLiteral("Excluir"),
        QKeySequence(QStringLiteral("Delete")),
        Visibility::All,
    };
    return spec;
}

const ActionSpec &specAccessConcluirSaida()
{
    static const ActionSpec spec{
        QStringLiteral("access_concluir_saida"),
        QStringLiteral("Concluir Saida"),
        QKeySequence(QStringLiteral("Ctrl+Return")),
        Visibility::All,
    };
    return spec;
}

const ActionSpec &specAdminUsersCriar()
{
    static const ActionSpec spec{
        QStringLiteral("admin_users_criar"),
        QStringLiteral("Criar usuario"),
        QKeySequence(QStringLiteral("Ctrl+U")),
        Visibility::AdminOnly,
    };
    return spec;
}

const ActionSpec &specAdminUsersDesativar()
{
    static const ActionSpec spec{
        QStringLiteral("admin_users_desativar"),
        QStringLiteral("Desativar selecionado"),
        QKeySequence(QStringLiteral("Delete")),
        Visibility::AdminOnly,
    };
    return spec;
}

const ActionSpec &specAdminAuditAtualizar()
{
    static const ActionSpec spec{
        QStringLiteral("admin_audit_atualizar"),
        QStringLiteral("Atualizar"),
        QKeySequence(QStringLiteral("F5")),
        Visibility::AdminOnly,
    };
    return spec;
}

const ActionSpec &specAdminAuditExportar()
{
    static const ActionSpec spec{
        QStringLiteral("admin_audit_exportar"),
        QStringLiteral("Exportar"),
        QKeySequence(QStringLiteral("Ctrl+E")),
        Visibility::AdminOnly,
    };
    return spec;
}

const ActionSpec &specAdminAuditDesativar()
{
    static const ActionSpec spec{
        QStringLiteral("admin_audit_desativar"),
        QStringLiteral("Desativar selecionado"),
        QKeySequence(QStringLiteral("Ctrl+D")),
        Visibility::AdminOnly,
    };
    return spec;
}

} // namespace

const ActionSpec &homeAccessos() { return specHomeAccessos(); }
const ActionSpec &homeRelatorios() { return specHomeRelatorios(); }
const ActionSpec &homeAdminUsers() { return specHomeAdminUsers(); }
const ActionSpec &homeAdminAudit() { return specHomeAdminAudit(); }
const ActionSpec &homeLogout() { return specHomeLogout(); }

const ActionSpec &accessInserir() { return specAccessInserir(); }
const ActionSpec &accessAlterar() { return specAccessAlterar(); }
const ActionSpec &accessExcluir() { return specAccessExcluir(); }
const ActionSpec &accessConcluirSaida() { return specAccessConcluirSaida(); }

const ActionSpec &adminUsersCriar() { return specAdminUsersCriar(); }
const ActionSpec &adminUsersDesativar() { return specAdminUsersDesativar(); }

const ActionSpec &adminAuditAtualizar() { return specAdminAuditAtualizar(); }
const ActionSpec &adminAuditExportar() { return specAdminAuditExportar(); }
const ActionSpec &adminAuditDesativar() { return specAdminAuditDesativar(); }

QString shortcutText(const ActionSpec &spec)
{
    return spec.shortcut.isEmpty() ? QString() : spec.shortcut.toString(QKeySequence::NativeText);
}

QString buttonText(const ActionSpec &spec)
{
    const QString shortcut = shortcutText(spec);
    if (shortcut.isEmpty()) {
        return spec.label;
    }

    return QStringLiteral("%1\n%2").arg(spec.label, shortcut);
}

bool isVisibleFor(const ActionSpec &spec, const AuthenticatedUser &user)
{
    if (spec.visibility == Visibility::All) {
        return true;
    }

    return user.isAdmin();
}

void decorateButton(QAbstractButton *button, const ActionSpec &spec, bool attachShortcut)
{
    if (!button) {
        return;
    }

    button->setText(buttonText(spec));
    if (attachShortcut) {
        button->setShortcut(spec.shortcut);
    }
    button->setToolTip(spec.shortcut.isEmpty()
                           ? spec.label
                           : QStringLiteral("%1 (%2)").arg(spec.label, shortcutText(spec)));
}

QAction *createAction(QObject *parent,
                      const ActionSpec &spec,
                      const QString &objectName,
                      const std::function<void()> &callback)
{
    auto *action = new QAction(spec.label, parent);
    action->setObjectName(objectName);
    action->setShortcut(spec.shortcut);
    action->setShortcutVisibleInContextMenu(true);
    action->setToolTip(spec.shortcut.isEmpty()
                           ? spec.label
                           : QStringLiteral("%1 (%2)").arg(spec.label, shortcutText(spec)));
    if (callback) {
        QObject::connect(action, &QAction::triggered, parent, [callback]() {
            callback();
        });
    }

    return action;
}

} // namespace NavigationCatalog
