#pragma once

#include <QMainWindow>
#include <QListWidget>
#include <QStackedWidget>
#include <QLabel>
#include "models/User.h"

class DashboardWidget;
class MenuWidget;
class BillingWidget;
class InventoryWidget;
class EmployeeWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(const User& currentUser, QWidget* parent = nullptr);
    bool wasLoggedOut() const { return m_loggedOut; }

private slots:
    void onNavigationChanged(int index);
    void handleAccountSettings();
    void handleSystemReset();
    void handleLogout();

private:
    bool canAccessModule(int index) const;

    User m_user;
    bool m_loggedOut = false;

    QLabel* m_userNameLabel;
    QListWidget* m_navList;
    QStackedWidget* m_stack;

    DashboardWidget* m_dashboard;
    BillingWidget* m_billing;
    MenuWidget* m_menu;
    InventoryWidget* m_inventory;
    EmployeeWidget* m_employees;
};