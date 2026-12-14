#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QLabel>
#include "models/User.h"

class LoginDialog : public QDialog {
    Q_OBJECT
public:
    explicit LoginDialog(QWidget* parent = nullptr);
    User authenticatedUser() const { return m_user; }

private slots:
    void handleLogin();

private:
    QLineEdit* m_usernameEdit;
    QLineEdit* m_passwordEdit;
    QLabel* m_statusLabel;
    User m_user;
};