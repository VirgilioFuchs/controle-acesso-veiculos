#ifndef NAVIGATIONCATALOG_H
#define NAVIGATIONCATALOG_H

#include <QAbstractButton>
#include <QAction>
#include <QKeySequence>
#include <QString>
#include <functional>

#include "../../services/authenticateduser.h"

namespace NavigationCatalog {

enum class Visibility {
    All,
    AdminOnly,
};

struct ActionSpec
{
    QString id;
    QString label;
    QKeySequence shortcut;
    Visibility visibility = Visibility::All;
};

const ActionSpec &homeAccessos();
const ActionSpec &homeRelatorios();
const ActionSpec &homeAdminUsers();
const ActionSpec &homeAdminAudit();
const ActionSpec &homeLogout();

const ActionSpec &accessInserir();
const ActionSpec &accessAlterar();
const ActionSpec &accessExcluir();
const ActionSpec &accessConcluirSaida();

const ActionSpec &adminUsersCriar();
const ActionSpec &adminUsersDesativar();

const ActionSpec &adminAuditAtualizar();
const ActionSpec &adminAuditExportar();
const ActionSpec &adminAuditDesativar();

QString shortcutText(const ActionSpec &spec);
QString buttonText(const ActionSpec &spec);
bool isVisibleFor(const ActionSpec &spec, const AuthenticatedUser &user);
void decorateButton(QAbstractButton *button, const ActionSpec &spec, bool attachShortcut = true);
QAction *createAction(QObject *parent,
                      const ActionSpec &spec,
                      const QString &objectName,
                      const std::function<void()> &callback);

} // namespace NavigationCatalog

#endif // NAVIGATIONCATALOG_H
