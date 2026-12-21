#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// Usuario de la aplicación.
class Session : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QVariantList users READ users CONSTANT) // name, roleText
    Q_PROPERTY(bool loggedIn READ loggedIn NOTIFY changed)
    Q_PROPERTY(QString userName READ userName NOTIFY changed)
    Q_PROPERTY(QString roleText READ roleText NOTIFY changed)
    Q_PROPERTY(Role role READ role NOTIFY changed)
    Q_PROPERTY(bool isTechnician READ isTechnician NOTIFY changed) // O administrador

public:
    enum Role { None, Operator, Technician, Administrator };
    Q_ENUM(Role)

    using QObject::QObject;

    QVariantList users() const;
    bool loggedIn() const { return m_current >= 0; }
    QString userName() const;
    QString roleText() const;
    Role role() const;
    bool isTechnician() const { return role() == Technician || role() == Administrator; }

    Q_INVOKABLE bool login(int userIndex, const QString &pin); // false si el PIN no es correcto
    Q_INVOKABLE void logout();

signals:
    void changed();

private:
    int m_current = -1;
};
