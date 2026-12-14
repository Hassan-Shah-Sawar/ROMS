#include "DatabaseManager.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QCryptographicHash>
#include <QDateTime>
#include <QVariant>
#include <QDebug>
#include <QCoreApplication>
#include <QDir>
#include <QFile>

DatabaseManager& DatabaseManager::instance() {
    static DatabaseManager inst;
    return inst;
}

DatabaseManager::~DatabaseManager() {
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool DatabaseManager::initialize(const QString& dbPath) {
    if (m_db.isValid() && m_db.isOpen()) {
        return true;
    }

    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        qCritical() << "SQLite Open Error:" << m_db.lastError().text();
        return false;
    }

    // Enable Foreign Key enforcement in SQLite
    QSqlQuery pragma(m_db);
    pragma.exec("PRAGMA foreign_keys = ON;");

    if (!createTables()) {
        return false;
    }

    seedDefaultData();
    return true;
}

bool DatabaseManager::columnExists(const QString& tableName, const QString& columnName) {
    QSqlQuery q(m_db);
    if (q.exec(QString("PRAGMA table_info(%1);").arg(tableName))) {
        while (q.next()) {
            if (q.value(1).toString().compare(columnName, Qt::CaseInsensitive) == 0) {
                return true;
            }
        }
    }
    return false;
}

bool DatabaseManager::createTables() {
    QSqlQuery q(m_db);
    const QStringList ddl = {
        "CREATE TABLE IF NOT EXISTS users ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  username TEXT UNIQUE NOT NULL,"
        "  password_hash TEXT NOT NULL,"
        "  full_name TEXT NOT NULL,"
        "  role TEXT NOT NULL CHECK(role IN ('Admin', 'Staff')),"
        "  is_active INTEGER NOT NULL DEFAULT 1,"
        "  permissions TEXT NOT NULL DEFAULT 'dashboard,billing,menu,inventory,employees'"
        ");",

        "CREATE TABLE IF NOT EXISTS menu_items ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  name TEXT NOT NULL,"
        "  category TEXT NOT NULL,"
        "  price REAL NOT NULL CHECK(price >= 0),"
        "  is_available INTEGER NOT NULL DEFAULT 1,"
        "  image_path TEXT NOT NULL DEFAULT ''"
        ");",

        "CREATE TABLE IF NOT EXISTS inventory ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  name TEXT NOT NULL,"
        "  unit TEXT NOT NULL,"
        "  quantity REAL NOT NULL CHECK(quantity >= 0),"
        "  min_threshold REAL NOT NULL CHECK(min_threshold >= 0),"
        "  image_path TEXT NOT NULL DEFAULT ''"
        ");",

        "CREATE TABLE IF NOT EXISTS employees ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  full_name TEXT NOT NULL,"
        "  contact TEXT NOT NULL,"
        "  job_title TEXT NOT NULL,"
        "  status TEXT NOT NULL CHECK(status IN ('Active', 'Inactive')),"
        "  username TEXT NOT NULL DEFAULT '',"
        "  permissions TEXT NOT NULL DEFAULT '',"
        "  image_path TEXT NOT NULL DEFAULT ''"
        ");",

        "CREATE TABLE IF NOT EXISTS sales ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  created_at TEXT NOT NULL,"
        "  cashier_name TEXT NOT NULL,"
        "  customer_name TEXT NOT NULL DEFAULT 'Walk-in Guest',"
        "  table_number TEXT NOT NULL DEFAULT 'Takeaway',"
        "  status TEXT NOT NULL DEFAULT 'Placed',"
        "  total_amount REAL NOT NULL CHECK(total_amount >= 0)"
        ");",

        "CREATE TABLE IF NOT EXISTS sale_items ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  sale_id INTEGER NOT NULL,"
        "  menu_item_id INTEGER NOT NULL,"
        "  item_name TEXT NOT NULL,"
        "  quantity INTEGER NOT NULL CHECK(quantity > 0),"
        "  unit_price REAL NOT NULL CHECK(unit_price >= 0),"
        "  line_total REAL NOT NULL CHECK(line_total >= 0),"
        "  FOREIGN KEY(sale_id) REFERENCES sales(id) ON DELETE CASCADE,"
        "  FOREIGN KEY(menu_item_id) REFERENCES menu_items(id) ON DELETE RESTRICT"
        ");"
    };

    for (const QString& sql : ddl) {
        if (!q.exec(sql)) {
            qCritical() << "DDL Error:" << q.lastError().text();
            return false;
        }
        q.finish();
    }

    // Safe non-destructive schema migrations for existing databases
    struct ColumnMigration {
        QString table;
        QString column;
        QString definition;
    };
    const QList<ColumnMigration> migrations = {
        { "users", "permissions", "TEXT NOT NULL DEFAULT 'dashboard,billing,menu,inventory,employees'" },
        { "menu_items", "image_path", "TEXT NOT NULL DEFAULT ''" },
        { "inventory", "image_path", "TEXT NOT NULL DEFAULT ''" },
        { "employees", "username", "TEXT NOT NULL DEFAULT ''" },
        { "employees", "permissions", "TEXT NOT NULL DEFAULT ''" },
        { "sales", "customer_name", "TEXT NOT NULL DEFAULT 'Walk-in Guest'" },
        { "sales", "table_number", "TEXT NOT NULL DEFAULT 'Takeaway'" },
        { "sales", "status", "TEXT NOT NULL DEFAULT 'Cash Received'" },
        { "employees", "image_path", "TEXT NOT NULL DEFAULT ''" }
    };

    for (const auto& m : migrations) {
        if (!columnExists(m.table, m.column)) {
            const QString alter = QString("ALTER TABLE %1 ADD COLUMN %2 %3;")
                .arg(m.table, m.column, m.definition);
            if (!q.exec(alter)) {
                qCritical() << "Migration Error:" << q.lastError().text();
                return false;
            }
            q.finish();
        }
    }

    return true;
}

QString DatabaseManager::hashPassword(const QString& plainText) const {
    const QByteArray hashed = QCryptographicHash::hash(
        plainText.toUtf8(),
        QCryptographicHash::Sha256
    );
    return QString::fromLatin1(hashed.toHex());
}

void DatabaseManager::seedDefaultData() {
    // Seed ONLY the default Admin account (admin / admin123) on first launch
    QSqlQuery check(m_db);
    if (check.exec("SELECT COUNT(*) FROM users WHERE role = 'Admin';") && check.next()) {
        if (check.value(0).toInt() == 0) {
            check.finish();
            QSqlQuery ins(m_db);
            ins.prepare("INSERT INTO users (username, password_hash, full_name, role, is_active, permissions) "
                "VALUES (:u, :p, :n, 'Admin', 1, 'dashboard,billing,menu,inventory,employees')");
            ins.bindValue(":u", "admin");
            ins.bindValue(":p", hashPassword("admin123"));
            ins.bindValue(":n", "System Administrator");
            ins.exec();
        }
    }
}

std::optional<User> DatabaseManager::authenticateUser(const QString& username,
    const QString& password) {
    QSqlQuery q(m_db);
    q.prepare("SELECT id, username, full_name, role, is_active, permissions FROM users "
        "WHERE username = :u AND password_hash = :p AND is_active = 1");
    q.bindValue(":u", username.trimmed());
    q.bindValue(":p", hashPassword(password));

    if (q.exec() && q.next()) {
        User user;
        user.id = q.value(0).toInt();
        user.username = q.value(1).toString();
        user.fullName = q.value(2).toString();
        user.role = q.value(3).toString();
        user.isActive = q.value(4).toBool();
        user.permissions = q.value(5).toString();
        return user;
    }
    return std::nullopt;
}

bool DatabaseManager::updateAdminCredentials(int adminUserId,
    const QString& currentPassword,
    const QString& newUsername,
    const QString& newPassword,
    QString& errorOut) {
    const QString cleanUser = newUsername.trimmed();
    if (cleanUser.isEmpty()) {
        errorOut = "New username cannot be empty.";
        return false;
    }
    if (newPassword.length() < 4) {
        errorOut = "New password must be at least 4 characters long.";
        return false;
    }

    QSqlQuery verify(m_db);
    verify.prepare("SELECT id FROM users WHERE id = :id AND role = 'Admin' AND password_hash = :p");
    verify.bindValue(":id", adminUserId);
    verify.bindValue(":p", hashPassword(currentPassword));
    if (!verify.exec() || !verify.next()) {
        errorOut = "Current password is incorrect.";
        return false;
    }
    verify.finish();

    // Ensure new username does not collide with another user
    QSqlQuery dup(m_db);
    dup.prepare("SELECT id FROM users WHERE username = :u AND id != :id");
    dup.bindValue(":u", cleanUser);
    dup.bindValue(":id", adminUserId);
    if (dup.exec() && dup.next()) {
        errorOut = "That username is already taken by another account.";
        return false;
    }
    dup.finish();

    QSqlQuery upd(m_db);
    upd.prepare("UPDATE users SET username = :u, password_hash = :p WHERE id = :id");
    upd.bindValue(":u", cleanUser);
    upd.bindValue(":p", hashPassword(newPassword));
    upd.bindValue(":id", adminUserId);
    if (!upd.exec()) {
        errorOut = "Failed to update credentials: " + upd.lastError().text();
        return false;
    }
    return true;
}

// ============================================================================
// Menu Management
// ============================================================================

bool DatabaseManager::addMenuItem(const MenuItem& item) {
    if (item.name.trimmed().isEmpty() || item.category.trimmed().isEmpty() || item.price < 0.0) {
        return false;
    }

    QSqlQuery q(m_db);
    q.prepare("INSERT INTO menu_items (name, category, price, is_available, image_path) "
        "VALUES (:n, :c, :p, :a, :img)");
    q.bindValue(":n", item.name.trimmed());
    q.bindValue(":c", item.category.trimmed());
    q.bindValue(":p", item.price);
    q.bindValue(":a", item.isAvailable ? 1 : 0);
    q.bindValue(":img", item.imagePath.trimmed());

    if (!q.exec()) {
        qCritical() << "addMenuItem Error:" << q.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::updateMenuItem(const MenuItem& item) {
    if (item.id <= 0 || item.name.trimmed().isEmpty() || item.category.trimmed().isEmpty() || item.price < 0.0) {
        return false;
    }

    QSqlQuery q(m_db);
    q.prepare("UPDATE menu_items SET name=:n, category=:c, price=:p, is_available=:a, image_path=:img "
        "WHERE id=:id");
    q.bindValue(":n", item.name.trimmed());
    q.bindValue(":c", item.category.trimmed());
    q.bindValue(":p", item.price);
    q.bindValue(":a", item.isAvailable ? 1 : 0);
    q.bindValue(":img", item.imagePath.trimmed());
    q.bindValue(":id", item.id);

    if (!q.exec()) {
        qCritical() << "updateMenuItem Error:" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool DatabaseManager::deleteMenuItem(int id, QString& errorOut) {
    if (id <= 0) {
        errorOut = "Invalid menu item ID.";
        return false;
    }

    QSqlQuery q(m_db);
    q.prepare("DELETE FROM menu_items WHERE id = :id");
    q.bindValue(":id", id);
    if (!q.exec()) {
        errorOut = "Cannot delete this dish because it is referenced by existing order records. "
            "Clear sales history first or mark the dish Inactive.";
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool DatabaseManager::setMenuItemAvailability(int id, bool available) {
    if (id <= 0) return false;

    QSqlQuery q(m_db);
    q.prepare("UPDATE menu_items SET is_available=:a WHERE id=:id");
    q.bindValue(":a", available ? 1 : 0);
    q.bindValue(":id", id);

    if (!q.exec()) {
        qCritical() << "setMenuItemAvailability Error:" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

QList<MenuItem> DatabaseManager::getAllMenuItems(bool onlyAvailable) {
    QList<MenuItem> list;
    QSqlQuery q(m_db);
    QString sql = "SELECT id, name, category, price, is_available, image_path FROM menu_items";
    if (onlyAvailable) {
        sql += " WHERE is_available = 1";
    }
    sql += " ORDER BY category, name;";

    if (q.exec(sql)) {
        while (q.next()) {
            list.append({
                q.value(0).toInt(),
                q.value(1).toString(),
                q.value(2).toString(),
                q.value(3).toDouble(),
                q.value(4).toBool(),
                q.value(5).toString()
                });
        }
    }
    else {
        qCritical() << "getAllMenuItems Error:" << q.lastError().text();
    }
    return list;
}

// ============================================================================
// Orders, Sales & Billing Lifecycle
// ============================================================================

bool DatabaseManager::recordSale(const SaleRecord& sale, QString& errorOut) {
    if (sale.cashierName.trimmed().isEmpty()) {
        errorOut = "Operator name is required.";
        return false;
    }
    if (sale.items.isEmpty()) {
        errorOut = "Cannot place an empty order.";
        return false;
    }

    if (!m_db.transaction()) {
        errorOut = "Could not start database transaction: " + m_db.lastError().text();
        return false;
    }

    int saleId = -1;

    {
        QList<SaleLineItem> verifiedLines;
        verifiedLines.reserve(sale.items.size());
        double verifiedTotal = 0.0;

        QSqlQuery checkMenu(m_db);
        checkMenu.prepare("SELECT name, price, is_available FROM menu_items WHERE id = :mid");

        for (const auto& line : sale.items) {
            if (line.menuItemId <= 0 || line.quantity <= 0) {
                errorOut = "Invalid menu item or quantity in order.";
                checkMenu.finish();
                m_db.rollback();
                return false;
            }

            checkMenu.bindValue(":mid", line.menuItemId);
            if (!checkMenu.exec() || !checkMenu.next()) {
                errorOut = QString("Menu item '%1' no longer exists.").arg(line.itemName);
                checkMenu.finish();
                m_db.rollback();
                return false;
            }

            const QString liveName = checkMenu.value(0).toString();
            const double livePrice = checkMenu.value(1).toDouble();
            const bool isAvailable = checkMenu.value(2).toBool();
            checkMenu.finish();

            if (!isAvailable) {
                errorOut = QString("'%1' is currently marked inactive/unavailable.").arg(liveName);
                m_db.rollback();
                return false;
            }

            SaleLineItem verified;
            verified.menuItemId = line.menuItemId;
            verified.itemName = liveName;
            verified.quantity = line.quantity;
            verified.unitPrice = livePrice;
            verified.recalculate();

            verifiedTotal += verified.lineTotal;
            verifiedLines.append(verified);
        }

        const QString buyer = sale.customerName.trimmed().isEmpty()
            ? QStringLiteral("Walk-in Guest")
            : sale.customerName.trimmed();
        const QString table = sale.tableNumber.trimmed().isEmpty()
            ? QStringLiteral("Takeaway")
            : sale.tableNumber.trimmed();
        const QString initialStatus = sale.status.trimmed().isEmpty()
            ? QStringLiteral("Placed")
            : sale.status.trimmed();

        QSqlQuery q(m_db);
        q.prepare("INSERT INTO sales (created_at, cashier_name, customer_name, table_number, status, total_amount) "
            "VALUES (:ts, :c, :cust, :tbl, :st, :tot)");
        q.bindValue(":ts", QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
        q.bindValue(":c", sale.cashierName.trimmed());
        q.bindValue(":cust", buyer);
        q.bindValue(":tbl", table);
        q.bindValue(":st", initialStatus);
        q.bindValue(":tot", verifiedTotal);

        if (!q.exec()) {
            errorOut = q.lastError().text();
            q.finish();
            m_db.rollback();
            return false;
        }
        saleId = q.lastInsertId().toInt();
        q.finish();

        QSqlQuery itemQ(m_db);
        itemQ.prepare("INSERT INTO sale_items (sale_id, menu_item_id, item_name, "
            "quantity, unit_price, line_total) "
            "VALUES (:sid, :mid, :name, :qty, :up, :lt)");

        for (const auto& line : verifiedLines) {
            itemQ.bindValue(":sid", saleId);
            itemQ.bindValue(":mid", line.menuItemId);
            itemQ.bindValue(":name", line.itemName);
            itemQ.bindValue(":qty", line.quantity);
            itemQ.bindValue(":up", line.unitPrice);
            itemQ.bindValue(":lt", line.lineTotal);

            if (!itemQ.exec()) {
                errorOut = itemQ.lastError().text();
                itemQ.finish();
                m_db.rollback();
                return false;
            }
            itemQ.finish();
        }
    }

    if (!m_db.commit()) {
        errorOut = "Failed to commit transaction: " + m_db.lastError().text();
        m_db.rollback();
        return false;
    }
    return true;
}

bool DatabaseManager::updateOrderStatus(int saleId,
    const QString& newStatus,
    const QString& actorName,
    QString& errorOut) {
    if (saleId <= 0) {
        errorOut = "Invalid order ID.";
        return false;
    }

    QSqlQuery q(m_db);
    if (newStatus.compare("Cash Received", Qt::CaseInsensitive) == 0) {
        q.prepare("UPDATE sales SET status = :st, cashier_name = :c, created_at = :ts WHERE id = :id");
        q.bindValue(":st", "Cash Received");
        q.bindValue(":c", actorName.trimmed());
        q.bindValue(":ts", QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
        q.bindValue(":id", saleId);
    }
    else {
        q.prepare("UPDATE sales SET status = :st WHERE id = :id");
        q.bindValue(":st", newStatus.trimmed());
        q.bindValue(":id", saleId);
    }

    if (!q.exec()) {
        errorOut = "Failed to update order status: " + q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

QList<SaleRecord> DatabaseManager::getActiveOrders() {
    QList<SaleRecord> list;
    QSqlQuery q(m_db);
    if (q.exec("SELECT id, created_at, cashier_name, customer_name, table_number, status, total_amount "
        "FROM sales WHERE status != 'Cash Received' ORDER BY id ASC;")) {
        while (q.next()) {
            SaleRecord rec;
            rec.id = q.value(0).toInt();
            rec.timestamp = q.value(1).toString();
            rec.cashierName = q.value(2).toString();
            rec.customerName = q.value(3).toString();
            rec.tableNumber = q.value(4).toString();
            rec.status = q.value(5).toString();
            rec.totalAmount = q.value(6).toDouble();
            rec.items = getSaleItems(rec.id);
            list.append(rec);
        }
    }
    return list;
}

QList<SaleRecord> DatabaseManager::getCompletedSales() {
    QList<SaleRecord> list;
    QSqlQuery q(m_db);
    if (q.exec("SELECT id, created_at, cashier_name, customer_name, table_number, status, total_amount "
        "FROM sales WHERE status = 'Cash Received' ORDER BY id DESC;")) {
        while (q.next()) {
            SaleRecord rec;
            rec.id = q.value(0).toInt();
            rec.timestamp = q.value(1).toString();
            rec.cashierName = q.value(2).toString();
            rec.customerName = q.value(3).toString();
            rec.tableNumber = q.value(4).toString();
            rec.status = q.value(5).toString();
            rec.totalAmount = q.value(6).toDouble();
            list.append(rec);
        }
    }
    return list;
}

QList<SaleRecord> DatabaseManager::getAllSales() {
    return getCompletedSales();
}

QList<SaleLineItem> DatabaseManager::getSaleItems(int saleId) {
    QList<SaleLineItem> items;
    QSqlQuery q(m_db);
    q.prepare("SELECT menu_item_id, item_name, quantity, unit_price, line_total "
        "FROM sale_items WHERE sale_id = :sid");
    q.bindValue(":sid", saleId);

    if (q.exec()) {
        while (q.next()) {
            items.append({
                q.value(0).toInt(),
                q.value(1).toString(),
                q.value(2).toInt(),
                q.value(3).toDouble(),
                q.value(4).toDouble()
                });
        }
    }
    return items;
}

bool DatabaseManager::clearSalesHistory(const QString& adminUsername,
    const QString& adminPassword,
    QString& errorOut) {
    auto userOpt = authenticateUser(adminUsername, adminPassword);
    if (!userOpt.has_value() || !userOpt->isAdmin()) {
        errorOut = "Invalid Admin username or password.";
        return false;
    }

    if (!m_db.transaction()) {
        errorOut = "Could not start database transaction: " + m_db.lastError().text();
        return false;
    }

    {
        QSqlQuery q(m_db);
        if (!q.exec("DELETE FROM sales WHERE status = 'Cash Received';")) {
            errorOut = "Failed to clear sales history: " + q.lastError().text();
            q.finish();
            m_db.rollback();
            return false;
        }
        q.finish();
    }

    if (!m_db.commit()) {
        errorOut = "Failed to commit sales cleanup: " + m_db.lastError().text();
        m_db.rollback();
        return false;
    }
    return true;
}

// ============================================================================
// Inventory Management
// ============================================================================

bool DatabaseManager::addInventoryItem(const InventoryItem& item) {
    if (!item.isValid()) {
        return false;
    }

    QSqlQuery q(m_db);
    q.prepare("INSERT INTO inventory (name, unit, quantity, min_threshold, image_path) "
        "VALUES (:n, :u, :q, :t, :img)");
    q.bindValue(":n", item.name.trimmed());
    q.bindValue(":u", item.unit.trimmed());
    q.bindValue(":q", item.quantity);
    q.bindValue(":t", item.minThreshold);
    q.bindValue(":img", item.imagePath.trimmed());

    if (!q.exec()) {
        qCritical() << "addInventoryItem Error:" << q.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::updateInventoryItem(const InventoryItem& item) {
    if (item.id <= 0 || !item.isValid()) {
        return false;
    }

    QSqlQuery q(m_db);
    q.prepare("UPDATE inventory SET name=:n, unit=:u, quantity=:q, min_threshold=:t, image_path=:img "
        "WHERE id=:id");
    q.bindValue(":n", item.name.trimmed());
    q.bindValue(":u", item.unit.trimmed());
    q.bindValue(":q", item.quantity);
    q.bindValue(":t", item.minThreshold);
    q.bindValue(":img", item.imagePath.trimmed());
    q.bindValue(":id", item.id);

    if (!q.exec()) {
        qCritical() << "updateInventoryItem Error:" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool DatabaseManager::deleteInventoryItem(int id, QString& errorOut) {
    if (id <= 0) {
        errorOut = "Invalid ingredient ID.";
        return false;
    }

    QSqlQuery q(m_db);
    q.prepare("DELETE FROM inventory WHERE id = :id");
    q.bindValue(":id", id);
    if (!q.exec()) {
        errorOut = "Failed to delete ingredient: " + q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool DatabaseManager::adjustStock(int id, double delta, QString& errorOut) {
    if (id <= 0) {
        errorOut = "Invalid inventory item ID.";
        return false;
    }

    if (!m_db.transaction()) {
        errorOut = "Could not start transaction: " + m_db.lastError().text();
        return false;
    }

    {
        QSqlQuery sel(m_db);
        sel.prepare("SELECT quantity FROM inventory WHERE id = :id");
        sel.bindValue(":id", id);

        if (!sel.exec() || !sel.next()) {
            errorOut = "Inventory item not found.";
            sel.finish();
            m_db.rollback();
            return false;
        }

        const double currentQty = sel.value(0).toDouble();
        sel.finish();

        const double newQty = currentQty + delta;
        if (newQty < 0.0) {
            errorOut = "Stock adjustment cannot reduce quantity below 0.";
            m_db.rollback();
            return false;
        }

        QSqlQuery upd(m_db);
        upd.prepare("UPDATE inventory SET quantity = :q WHERE id = :id");
        upd.bindValue(":q", newQty);
        upd.bindValue(":id", id);

        if (!upd.exec()) {
            errorOut = upd.lastError().text();
            upd.finish();
            m_db.rollback();
            return false;
        }
        upd.finish();
    }

    if (!m_db.commit()) {
        errorOut = "Failed to commit stock update: " + m_db.lastError().text();
        m_db.rollback();
        return false;
    }
    return true;
}

QList<InventoryItem> DatabaseManager::getAllInventory() {
    QList<InventoryItem> list;
    QSqlQuery q(m_db);
    if (q.exec("SELECT id, name, unit, quantity, min_threshold, image_path FROM inventory ORDER BY name;")) {
        while (q.next()) {
            list.append({
                q.value(0).toInt(),
                q.value(1).toString(),
                q.value(2).toString(),
                q.value(3).toDouble(),
                q.value(4).toDouble(),
                q.value(5).toString()
                });
        }
    }
    return list;
}

QList<InventoryItem> DatabaseManager::getLowStockItems() {
    QList<InventoryItem> list;
    QSqlQuery q(m_db);
    if (q.exec("SELECT id, name, unit, quantity, min_threshold, image_path FROM inventory "
        "WHERE quantity <= min_threshold ORDER BY quantity ASC;")) {
        while (q.next()) {
            list.append({
                q.value(0).toInt(),
                q.value(1).toString(),
                q.value(2).toString(),
                q.value(3).toDouble(),
                q.value(4).toDouble(),
                q.value(5).toString()
                });
        }
    }
    return list;
}

// ============================================================================
// Employee Management & Software Access Control
// ============================================================================

bool DatabaseManager::addEmployee(const Employee& emp,
    const QString& loginPassword,
    QString& errorOut) {
    if (!emp.isValid()) {
        errorOut = "Employee full name, role, contact, and status are required.";
        return false;
    }

    const QString cleanUser = emp.username.trimmed();
    if (!cleanUser.isEmpty() && loginPassword.length() < 4) {
        errorOut = "Login password must be at least 4 characters when assigning a username.";
        return false;
    }

    if (!m_db.transaction()) {
        errorOut = "Could not start transaction: " + m_db.lastError().text();
        return false;
    }

    {
        if (!cleanUser.isEmpty()) {
            QSqlQuery dup(m_db);
            dup.prepare("SELECT id FROM users WHERE username = :u");
            dup.bindValue(":u", cleanUser);
            if (dup.exec() && dup.next()) {
                errorOut = QString("Username '%1' is already in use.").arg(cleanUser);
                dup.finish();
                m_db.rollback();
                return false;
            }
            dup.finish();

            QSqlQuery uIns(m_db);
            uIns.prepare("INSERT INTO users (username, password_hash, full_name, role, is_active, permissions) "
                "VALUES (:u, :p, :n, 'Staff', :act, :perm)");
            uIns.bindValue(":u", cleanUser);
            uIns.bindValue(":p", hashPassword(loginPassword));
            uIns.bindValue(":n", emp.fullName.trimmed());
            uIns.bindValue(":act", emp.isEmployed() ? 1 : 0);
            uIns.bindValue(":perm", emp.permissions.trimmed());
            if (!uIns.exec()) {
                errorOut = "Failed to create login account: " + uIns.lastError().text();
                uIns.finish();
                m_db.rollback();
                return false;
            }
            uIns.finish();
        }

        QSqlQuery q(m_db);
        q.prepare("INSERT INTO employees (full_name, contact, job_title, status, username, permissions, image_path) "
            "VALUES (:n, :c, :j, :s, :u, :perm, :img)");
        q.bindValue(":n", emp.fullName.trimmed());
        q.bindValue(":c", emp.contact.trimmed());
        q.bindValue(":j", emp.jobTitle.trimmed());
        q.bindValue(":s", emp.status);
        q.bindValue(":u", cleanUser);
        q.bindValue(":perm", emp.permissions.trimmed());
        q.bindValue(":img", emp.imagePath.trimmed());

        if (!q.exec()) {
            errorOut = "Failed to add employee: " + q.lastError().text();
            q.finish();
            m_db.rollback();
            return false;
        }
        q.finish();
    }

    if (!m_db.commit()) {
        errorOut = "Failed to commit employee record: " + m_db.lastError().text();
        m_db.rollback();
        return false;
    }
    return true;
}

bool DatabaseManager::updateEmployee(const Employee& emp,
    const QString& newLoginPassword,
    QString& errorOut) {
    if (emp.id <= 0 || !emp.isValid()) {
        errorOut = "Select a valid employee and fill all required fields.";
        return false;
    }

    if (!m_db.transaction()) {
        errorOut = "Could not start transaction: " + m_db.lastError().text();
        return false;
    }

    {
        QString oldUsername;
        QSqlQuery oldQ(m_db);
        oldQ.prepare("SELECT username FROM employees WHERE id = :id");
        oldQ.bindValue(":id", emp.id);
        if (oldQ.exec() && oldQ.next()) {
            oldUsername = oldQ.value(0).toString().trimmed();
        }
        oldQ.finish();

        const QString cleanUser = emp.username.trimmed();

        if (!oldUsername.isEmpty() && oldUsername != cleanUser) {
            QSqlQuery delU(m_db);
            delU.prepare("DELETE FROM users WHERE username = :u AND role = 'Staff'");
            delU.bindValue(":u", oldUsername);
            delU.exec();
            delU.finish();
        }

        if (!cleanUser.isEmpty()) {
            QSqlQuery dup(m_db);
            dup.prepare("SELECT id, role FROM users WHERE username = :u");
            dup.bindValue(":u", cleanUser);
            const bool exists = (dup.exec() && dup.next());
            const QString existingRole = exists ? dup.value(1).toString() : QString();
            dup.finish();

            if (exists && existingRole == QLatin1String("Admin")) {
                errorOut = "Cannot assign the Admin username to an employee.";
                m_db.rollback();
                return false;
            }

            if (exists) {
                if (!newLoginPassword.isEmpty() && newLoginPassword.length() < 4) {
                    errorOut = "New password must be at least 4 characters.";
                    m_db.rollback();
                    return false;
                }

                QSqlQuery updU(m_db);
                if (!newLoginPassword.isEmpty()) {
                    updU.prepare("UPDATE users SET full_name=:n, password_hash=:p, is_active=:act, permissions=:perm "
                        "WHERE username=:u AND role='Staff'");
                    updU.bindValue(":p", hashPassword(newLoginPassword));
                }
                else {
                    updU.prepare("UPDATE users SET full_name=:n, is_active=:act, permissions=:perm "
                        "WHERE username=:u AND role='Staff'");
                }
                updU.bindValue(":n", emp.fullName.trimmed());
                updU.bindValue(":act", emp.isEmployed() ? 1 : 0);
                updU.bindValue(":perm", emp.permissions.trimmed());
                updU.bindValue(":u", cleanUser);
                updU.exec();
                updU.finish();
            }
            else {
                if (newLoginPassword.length() < 4) {
                    errorOut = "Password (min 4 characters) is required when creating a new login username.";
                    m_db.rollback();
                    return false;
                }
                QSqlQuery insU(m_db);
                insU.prepare("INSERT INTO users (username, password_hash, full_name, role, is_active, permissions) "
                    "VALUES (:u, :p, :n, 'Staff', :act, :perm)");
                insU.bindValue(":u", cleanUser);
                insU.bindValue(":p", hashPassword(newLoginPassword));
                insU.bindValue(":n", emp.fullName.trimmed());
                insU.bindValue(":act", emp.isEmployed() ? 1 : 0);
                insU.bindValue(":perm", emp.permissions.trimmed());
                if (!insU.exec()) {
                    errorOut = "Failed to create login account: " + insU.lastError().text();
                    insU.finish();
                    m_db.rollback();
                    return false;
                }
                insU.finish();
            }
        }

        QSqlQuery q(m_db);
        q.prepare("UPDATE employees SET full_name=:n, contact=:c, job_title=:j, status=:s, "
            "username=:u, permissions=:perm, image_path=:img WHERE id=:id");
        q.bindValue(":n", emp.fullName.trimmed());
        q.bindValue(":c", emp.contact.trimmed());
        q.bindValue(":j", emp.jobTitle.trimmed());
        q.bindValue(":s", emp.status);
        q.bindValue(":u", cleanUser);
        q.bindValue(":perm", emp.permissions.trimmed());
        q.bindValue(":img", emp.imagePath.trimmed());
        q.bindValue(":id", emp.id);

        if (!q.exec()) {
            errorOut = "Failed to update employee: " + q.lastError().text();
            q.finish();
            m_db.rollback();
            return false;
        }
        q.finish();
    }

    if (!m_db.commit()) {
        errorOut = "Failed to commit employee update: " + m_db.lastError().text();
        m_db.rollback();
        return false;
    }
    return true;
}

bool DatabaseManager::deleteEmployee(int id, QString& errorOut) {
    if (id <= 0) {
        errorOut = "Invalid employee ID.";
        return false;
    }

    if (!m_db.transaction()) {
        errorOut = "Could not start transaction: " + m_db.lastError().text();
        return false;
    }

    {
        QString linkedUser;
        QSqlQuery sel(m_db);
        sel.prepare("SELECT username FROM employees WHERE id = :id");
        sel.bindValue(":id", id);
        if (sel.exec() && sel.next()) {
            linkedUser = sel.value(0).toString().trimmed();
        }
        sel.finish();

        if (!linkedUser.isEmpty()) {
            QSqlQuery delU(m_db);
            delU.prepare("DELETE FROM users WHERE username = :u AND role = 'Staff'");
            delU.bindValue(":u", linkedUser);
            delU.exec();
            delU.finish();
        }

        QSqlQuery delE(m_db);
        delE.prepare("DELETE FROM employees WHERE id = :id");
        delE.bindValue(":id", id);
        if (!delE.exec() || delE.numRowsAffected() == 0) {
            errorOut = "Failed to delete employee record.";
            delE.finish();
            m_db.rollback();
            return false;
        }
        delE.finish();
    }

    if (!m_db.commit()) {
        errorOut = "Failed to commit deletion: " + m_db.lastError().text();
        m_db.rollback();
        return false;
    }
    return true;
}

QList<Employee> DatabaseManager::getAllEmployees() {
    QList<Employee> list;
    QSqlQuery q(m_db);
    if (q.exec("SELECT id, full_name, contact, job_title, status, username, permissions, image_path "
        "FROM employees ORDER BY full_name;")) {
        while (q.next()) {
            list.append({
                q.value(0).toInt(),
                q.value(1).toString(),
                q.value(2).toString(),
                q.value(3).toString(),
                q.value(4).toString(),
                q.value(5).toString(),
                q.value(6).toString(),
                q.value(7).toString()
                });
        }
    }
    return list;
}

// ============================================================================
// Dashboard Aggregations (Completed 'Cash Received' Sales Only)
// ============================================================================

double DatabaseManager::getTotalRevenue() {
    QSqlQuery q(m_db);
    if (q.exec("SELECT COALESCE(SUM(total_amount), 0.0) FROM sales WHERE status = 'Cash Received';") && q.next()) {
        return q.value(0).toDouble();
    }
    return 0.0;
}

int DatabaseManager::getTotalTransactionCount() {
    QSqlQuery q(m_db);
    if (q.exec("SELECT COUNT(*) FROM sales WHERE status = 'Cash Received';") && q.next()) {
        return q.value(0).toInt();
    }
    return 0;
}

// ============================================================================
// System Reset (Admin-Authenticated)
// ============================================================================

bool DatabaseManager::resetSystemData(const QString& adminUsername,
    const QString& adminPassword,
    QString& errorOut) {
    auto userOpt = authenticateUser(adminUsername, adminPassword);
    if (!userOpt.has_value() || !userOpt->isAdmin()) {
        errorOut = "Invalid Admin username or password.";
        return false;
    }

    if (!m_db.transaction()) {
        errorOut = "Could not start database transaction: " + m_db.lastError().text();
        return false;
    }

    {
        QSqlQuery q(m_db);
        const QStringList cleanupQueries = {
            "DELETE FROM sale_items;",
            "DELETE FROM sales;",
            "DELETE FROM menu_items;",
            "DELETE FROM inventory;",
            "DELETE FROM employees;",
            "DELETE FROM users WHERE role != 'Admin';",
            "DELETE FROM sqlite_sequence WHERE name IN ('sale_items', 'sales', 'menu_items', 'inventory', 'employees');"
        };

        for (const QString& sql : cleanupQueries) {
            if (!q.exec(sql)) {
                errorOut = "Reset failed: " + q.lastError().text();
                q.finish();
                m_db.rollback();
                return false;
            }
            q.finish();
        }
    }

    if (!m_db.commit()) {
        errorOut = "Failed to commit system reset: " + m_db.lastError().text();
        m_db.rollback();
        return false;
    }

    // Clear uploaded menu & inventory images
    const QStringList subDirs = {
    "/resources/menu_images",
    "/resources/inventory_images",
    "/resources/employee_images"
    };
    for (const QString& sub : subDirs) {
        QDir dir(QCoreApplication::applicationDirPath() + sub);
        if (dir.exists()) {
            const QStringList files = dir.entryList(QDir::Files);
            for (const QString& file : files) {
                dir.remove(file);
            }
        }
    }

    return true;
}