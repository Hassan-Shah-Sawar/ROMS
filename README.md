# ROMS — Restaurant Operations Management System

**Course:** CS110 — Fundamentals of Computer Programming (FoCP)  
**Institution:** School of Electrical Engineering and Computer Science (SEECS), NUST  
**Tech Stack:** C++17, Qt6 (Widgets, Sql, PrintSupport), CMake, SQLite

## Team Members & Responsibilities
* **Muhammad Ibrahim Raja (CMS ID: 614492):** Core C++ application logic, SQLite schema/queries (`DatabaseManager`), authentication & authorization, and backend integration.
* **Hassan Shah Sawar (CMS ID: 600906):** Inventory and employee workflows, business-rule validation, test planning, and defect tracking.
* **Fahad Asif (CMS ID: 623808):** Qt Widgets user interface, forms, navigation, dashboard presentation, and usability.

## Key Features
* **Role-Based Access Control (RBAC):** Admin and Staff sign-in with SHA-256 password hashing and granular module permissions.
* **Operations Dashboard:** Live summary of revenue, completed orders, active staff, low-stock alerts, and recent sales.
* **Sales, Kitchen Queue & Billing POS:** Dish cart builder, table/takeaway assignment, order status progression (`Placed` -> `Cooking` -> `Served` -> `Cash Received`), receipt printing, and sales history.
* **Menu & Inventory Management:** Add, edit, toggle availability, adjust stock quantities, and monitor low-stock thresholds.
* **Employee Directory:** Manage staff profiles, photos, employment status, and login permissions.

## Build & Run Instructions
1. Open `CMakeLists.txt` in **Qt Creator** (or configure via CMake with Qt6 `Widgets`, `Sql`, and `PrintSupport`).
2. Build the **ROMS** target.
3. Run `ROMS` — `roms_data.db` initializes automatically with default Admin login `admin` / `admin123`.