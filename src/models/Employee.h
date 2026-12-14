#pragma once

#include <QString>

struct Employee {
    int id = 0;
    QString fullName;
    QString contact;
    QString jobTitle;    // "Manager", "Chef", "Cashier", "Waiter"
    QString status;      // "Active" or "Inactive"
    QString username;    // Optional login username for software access
    QString permissions; // Comma-separated: "dashboard,billing,menu,inventory,employees"
    QString imagePath;   // Relative path e.g. "resources/employee_images/emp_123.png"

    bool isEmployed() const {
        return status.compare("Active", Qt::CaseInsensitive) == 0;
    }

    bool isValid() const {
        return !fullName.trimmed().isEmpty() &&
            !contact.trimmed().isEmpty() &&
            !jobTitle.trimmed().isEmpty() &&
            (status == "Active" || status == "Inactive");
    }
};