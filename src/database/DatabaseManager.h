#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QList>
#include <optional>

#include "models/User.h"
#include "models/MenuItem.h"
#include "models/InventoryItem.h"
#include "models/Employee.h"
#include "models/SaleRecord.h"

class DatabaseManager {
public:
    static DatabaseManager& instance();

    // Prevent copying or moving the Singleton instance
    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;
    DatabaseManager(DatabaseManager&&) = delete;
    DatabaseManager& operator=(DatabaseManager&&) = delete;

    bool initialize(const QString& dbPath = "roms_data.db");

    // Authentication & Admin Account Settings
    std::optional<User> authenticateUser(const QString& username, const QString& password);
    bool updateAdminCredentials(int adminUserId,
        const QString& currentPassword,
        const QString& newUsername,
        const QString& newPassword,
        QString& errorOut);
    QString hashPassword(const QString& plainText) const;

    // Menu Management
    bool addMenuItem(const MenuItem& item);
    bool updateMenuItem(const MenuItem& item);
    bool deleteMenuItem(int id, QString& errorOut);
    bool setMenuItemAvailability(int id, bool available);
    QList<MenuItem> getAllMenuItems(bool onlyAvailable = false);

    // Orders, Sales & Billing Lifecycle
    bool recordSale(const SaleRecord& sale, QString& errorOut);
    bool updateOrderStatus(int saleId, const QString& newStatus, const QString& actorName, QString& errorOut);
    QList<SaleRecord> getActiveOrders();
    QList<SaleRecord> getCompletedSales();
    QList<SaleRecord> getAllSales();
    QList<SaleLineItem> getSaleItems(int saleId);
    bool clearSalesHistory(const QString& adminUsername, const QString& adminPassword, QString& errorOut);

    // Inventory Management
    bool addInventoryItem(const InventoryItem& item);
    bool updateInventoryItem(const InventoryItem& item);
    bool deleteInventoryItem(int id, QString& errorOut);
    bool adjustStock(int id, double delta, QString& errorOut);
    QList<InventoryItem> getAllInventory();
    QList<InventoryItem> getLowStockItems();

    // Employee Management & Software Access Control
    bool addEmployee(const Employee& emp, const QString& loginPassword, QString& errorOut);
    bool updateEmployee(const Employee& emp, const QString& newLoginPassword, QString& errorOut);
    bool deleteEmployee(int id, QString& errorOut);
    QList<Employee> getAllEmployees();

    // Dashboard Summaries (counts only 'Cash Received' completed sales)
    double getTotalRevenue();
    int getTotalTransactionCount();

    // Admin System Reset (wipes operational data & images, preserves Admin account)
    bool resetSystemData(const QString& adminUsername, const QString& adminPassword, QString& errorOut);

private:
    DatabaseManager() = default;
    ~DatabaseManager();

    bool createTables();
    bool columnExists(const QString& tableName, const QString& columnName);
    void seedDefaultData();

    QSqlDatabase m_db;
};