#include "session.h"

#include <QVariantMap>

#include <iterator>

namespace {
struct User
{
    QString name;
    Session::Role role;
    QString pin;
};

// Lista de usuaerios con su contraseña.
const User Users[] = {
    {QStringLiteral("Pedro Ortega"), Session::Operator, QStringLiteral("1111")},
    {QStringLiteral("Ramón Rodríguez"), Session::Operator, QStringLiteral("1234")},
    {QStringLiteral("Diego"), Session::Operator, QStringLiteral("0000")},
    {QStringLiteral("Técnicos"), Session::Technician, QStringLiteral("2222")},
    {QStringLiteral("Administrador"), Session::Administrator, QStringLiteral("3333")},
};

// Texto para mostrar una vez resgistrado (superior derecha) (ej. Usuario: Pepe, Categoría: Operario)
QString textOf(Session::Role role)
{
    switch (role) {
    case Session::Operator: return QStringLiteral("Operador");
    case Session::Technician: return QStringLiteral("Técnico");
    case Session::Administrator: return QStringLiteral("Administrador");
    case Session::None: break;
    }
    return {};
}
}

QVariantList Session::users() const
{
    QVariantList list;
    for (const User &user : Users)
        list.append(QVariantMap{{"name", user.name}, {"roleText", textOf(user.role)}});
    return list;
}

QString Session::userName() const { return loggedIn() ? Users[m_current].name : QString(); }
Session::Role Session::role() const { return loggedIn() ? Users[m_current].role : None; }
QString Session::roleText() const { return textOf(role()); }

bool Session::login(int userIndex, const QString &pin)
{
    if (userIndex < 0 || userIndex >= int(std::size(Users)) || Users[userIndex].pin != pin)
        return false;
    m_current = userIndex;
    emit changed();
    return true;
}

void Session::logout()
{
    m_current = -1;
    emit changed();
}
