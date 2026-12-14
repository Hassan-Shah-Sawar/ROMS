#pragma once

#include <QString>
#include <QStringList>

struct User {
    int id = 0;
    QString username;
    QString fullName;
    QString role;        // "Admin" or "Staff"
    bool isActive = true;
    QString permissions; // Comma-separated: "dashboard,billing,menu,inventory,employees"

    bool isAdmin() const {
        return role.compare("Admin", Qt::CaseInsensitive) == 0;
    }

    bool hasPermission(const QString& moduleKey) const {
        if (isAdmin()) return true;
        const QStringList list = permissions.split(',', Qt::SkipEmptyParts);
        for (const QString& p : list) {
            if (p.trimmed().compare(moduleKey, Qt::CaseInsensitive) == 0) {
                return true;
            }
        }
        return false;
    }
};