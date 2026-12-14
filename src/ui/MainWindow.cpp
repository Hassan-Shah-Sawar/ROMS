#include "MainWindow.h"
#include "DashboardWidget.h"
#include "MenuWidget.h"
#include "BillingWidget.h"
#include "InventoryWidget.h"
#include "EmployeeWidget.h"
#include "StyleSheet.h"
#include "database/DatabaseManager.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFrame>
#include <QPushButton>
#include <QDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>

namespace {

    enum class NavIconType {
        Dashboard,
        Billing,
        Menu,
        Inventory,
        Employees,
        Settings,
        Reset,
        Logout
    };

    QIcon createNavIcon(NavIconType type, const QColor& color, int logicalSize = 20) {
        const qreal dpr = 2.0;
        const int pxSize = static_cast<int>(logicalSize * dpr);

        QPixmap pm(pxSize, pxSize);
        pm.fill(Qt::transparent);
        pm.setDevicePixelRatio(dpr);

        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing, true);
        QPen pen(color, 1.85, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);

        const qreal s = static_cast<qreal>(logicalSize);

        switch (type) {
        case NavIconType::Dashboard: {
            p.drawRoundedRect(QRectF(s * 0.14, s * 0.14, s * 0.31, s * 0.31), 2.2, 2.2);
            p.drawRoundedRect(QRectF(s * 0.55, s * 0.14, s * 0.31, s * 0.31), 2.2, 2.2);
            p.drawRoundedRect(QRectF(s * 0.14, s * 0.55, s * 0.31, s * 0.31), 2.2, 2.2);
            p.drawRoundedRect(QRectF(s * 0.55, s * 0.55, s * 0.31, s * 0.31), 2.2, 2.2);
            break;
        }
        case NavIconType::Billing: {
            p.drawRoundedRect(QRectF(s * 0.20, s * 0.12, s * 0.60, s * 0.76), 2.5, 2.5);
            p.drawLine(QPointF(s * 0.34, s * 0.34), QPointF(s * 0.66, s * 0.34));
            p.drawLine(QPointF(s * 0.34, s * 0.50), QPointF(s * 0.66, s * 0.50));
            p.drawLine(QPointF(s * 0.34, s * 0.66), QPointF(s * 0.54, s * 0.66));
            break;
        }
        case NavIconType::Menu: {
            QPainterPath dome;
            dome.moveTo(s * 0.18, s * 0.62);
            dome.arcTo(QRectF(s * 0.18, s * 0.30, s * 0.64, s * 0.64), 0, 180);
            p.drawPath(dome);
            p.drawLine(QPointF(s * 0.50, s * 0.21), QPointF(s * 0.50, s * 0.29));
            p.drawLine(QPointF(s * 0.14, s * 0.73), QPointF(s * 0.86, s * 0.73));
            break;
        }
        case NavIconType::Inventory: {
            p.drawRect(QRectF(s * 0.20, s * 0.32, s * 0.60, s * 0.52));
            p.drawLine(QPointF(s * 0.20, s * 0.32), QPointF(s * 0.34, s * 0.16));
            p.drawLine(QPointF(s * 0.80, s * 0.32), QPointF(s * 0.66, s * 0.16));
            p.drawLine(QPointF(s * 0.34, s * 0.16), QPointF(s * 0.66, s * 0.16));
            p.drawLine(QPointF(s * 0.42, s * 0.50), QPointF(s * 0.58, s * 0.50));
            break;
        }
        case NavIconType::Employees: {
            p.drawEllipse(QPointF(s * 0.50, s * 0.32), s * 0.16, s * 0.16);
            QPainterPath shoulders;
            shoulders.moveTo(s * 0.20, s * 0.82);
            shoulders.quadTo(s * 0.50, s * 0.54, s * 0.80, s * 0.82);
            p.drawPath(shoulders);
            break;
        }
        case NavIconType::Settings: {
            p.drawEllipse(QPointF(s * 0.50, s * 0.50), s * 0.16, s * 0.16);
            p.drawEllipse(QPointF(s * 0.50, s * 0.50), s * 0.33, s * 0.33);
            break;
        }
        case NavIconType::Reset: {
            QPainterPath arc;
            arc.moveTo(s * 0.76, s * 0.36);
            arc.arcTo(QRectF(s * 0.20, s * 0.20, s * 0.60, s * 0.60), 35, 290);
            p.drawPath(arc);
            p.drawLine(QPointF(s * 0.76, s * 0.22), QPointF(s * 0.76, s * 0.38));
            p.drawLine(QPointF(s * 0.60, s * 0.38), QPointF(s * 0.76, s * 0.38));
            break;
        }
        case NavIconType::Logout: {
            QPainterPath door;
            door.moveTo(s * 0.52, s * 0.18);
            door.lineTo(s * 0.22, s * 0.18);
            door.lineTo(s * 0.22, s * 0.82);
            door.lineTo(s * 0.52, s * 0.82);
            p.drawPath(door);
            p.drawLine(QPointF(s * 0.44, s * 0.50), QPointF(s * 0.84, s * 0.50));
            p.drawLine(QPointF(s * 0.70, s * 0.36), QPointF(s * 0.84, s * 0.50));
            p.drawLine(QPointF(s * 0.70, s * 0.64), QPointF(s * 0.84, s * 0.50));
            break;
        }
        }

        return QIcon(pm);
    }

} // namespace

MainWindow::MainWindow(const User& currentUser, QWidget* parent)
    : QMainWindow(parent), m_user(currentUser) {
    setWindowTitle("ROMS - Restaurant Operations Management System");

    auto* central = new QWidget(this);
    auto* rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // ================= SIDEBAR SHELL =================
    auto* sidebar = new QFrame(central);
    sidebar->setObjectName("SidebarFrame");
    sidebar->setFixedWidth(256);

    auto* sidePanel = new QVBoxLayout(sidebar);
    sidePanel->setContentsMargins(16, 20, 16, 20);
    sidePanel->setSpacing(14);

    // Brand Header
    auto* brandRow = new QHBoxLayout();
    brandRow->setSpacing(10);

    auto* logoLbl = new QLabel(sidebar);
    logoLbl->setPixmap(AppTheme::createLogoPixmap(40));
    logoLbl->setFixedSize(40, 40);

    auto* brandTextCol = new QVBoxLayout();
    brandTextCol->setSpacing(1);
    auto* brandTitle = new QLabel("ROMS", sidebar);
    brandTitle->setObjectName("BrandTitle");
    auto* brandSub = new QLabel("Operations Suite", sidebar);
    brandSub->setObjectName("BrandSubtitle");
    brandTextCol->addWidget(brandTitle);
    brandTextCol->addWidget(brandSub);

    brandRow->addWidget(logoLbl);
    brandRow->addLayout(brandTextCol);
    brandRow->addStretch();
    sidePanel->addLayout(brandRow);

    // User Profile Card
    auto* userCard = new QFrame(sidebar);
    userCard->setObjectName("UserCard");
    auto* userCardLayout = new QVBoxLayout(userCard);
    userCardLayout->setContentsMargins(12, 10, 12, 10);
    userCardLayout->setSpacing(6);

    m_userNameLabel = new QLabel(m_user.fullName, userCard);
    m_userNameLabel->setObjectName("UserNameLabel");
    m_userNameLabel->setWordWrap(true);

    auto* roleRow = new QHBoxLayout();
    auto* roleBadge = new QLabel(m_user.role.toUpper(), userCard);
    roleBadge->setObjectName("UserRoleBadge");
    roleRow->addWidget(roleBadge);
    roleRow->addStretch();

    userCardLayout->addWidget(m_userNameLabel);
    userCardLayout->addLayout(roleRow);
    sidePanel->addWidget(userCard);

    // Navigation Menu with Crisp 2x HiDPI Icons & Per-User Access Control
    m_navList = new QListWidget(sidebar);
    m_navList->setObjectName("NavList");
    m_navList->setIconSize(QSize(20, 20));
    m_navList->setCursor(Qt::PointingHandCursor);

    const QColor activeColor("#e2e8f0");
    const QColor disabledColor("#475569");

    auto addNavItem = [&](const QString& label, NavIconType iconType, bool enabled) {
        auto* item = new QListWidgetItem(
            createNavIcon(iconType, enabled ? activeColor : disabledColor, 20),
            "  " + label
        );
        if (!enabled) {
            item->setFlags(Qt::NoItemFlags);
        }
        m_navList->addItem(item);
        };

    addNavItem("Dashboard", NavIconType::Dashboard, canAccessModule(0));
    addNavItem("Sales & Billing", NavIconType::Billing, canAccessModule(1));
    addNavItem("Menu Management", NavIconType::Menu, canAccessModule(2));
    addNavItem("Inventory Management", NavIconType::Inventory, canAccessModule(3));
    addNavItem("Employee Management", NavIconType::Employees, canAccessModule(4));

    sidePanel->addWidget(m_navList, 1);

    // Admin-Only Account Settings & System Reset Buttons
    if (m_user.isAdmin()) {
        auto* settingsBtn = new QPushButton("  Account Settings", sidebar);
        settingsBtn->setIcon(createNavIcon(NavIconType::Settings, QColor("#38bdf8"), 18));
        settingsBtn->setIconSize(QSize(18, 18));
        settingsBtn->setStyleSheet(
            "QPushButton {"
            "  background-color: #1e293b;"
            "  color: #7dd3fc;"
            "  border: 1px solid #334155;"
            "  border-radius: 8px;"
            "  padding: 9px 14px;"
            "  font-weight: 600;"
            "  text-align: left;"
            "}"
            "QPushButton:hover {"
            "  background-color: #0c4a6e;"
            "  color: #ffffff;"
            "  border-color: #0284c7;"
            "}"
        );
        settingsBtn->setCursor(Qt::PointingHandCursor);
        connect(settingsBtn, &QPushButton::clicked, this, &MainWindow::handleAccountSettings);
        sidePanel->addWidget(settingsBtn);

        auto* resetBtn = new QPushButton("  Reset System Data", sidebar);
        resetBtn->setIcon(createNavIcon(NavIconType::Reset, QColor("#fbbf24"), 18));
        resetBtn->setIconSize(QSize(18, 18));
        resetBtn->setStyleSheet(
            "QPushButton {"
            "  background-color: #1e293b;"
            "  color: #fbbf24;"
            "  border: 1px solid #334155;"
            "  border-radius: 8px;"
            "  padding: 9px 14px;"
            "  font-weight: 600;"
            "  text-align: left;"
            "}"
            "QPushButton:hover {"
            "  background-color: #78350f;"
            "  color: #ffffff;"
            "  border-color: #92400e;"
            "}"
        );
        resetBtn->setCursor(Qt::PointingHandCursor);
        connect(resetBtn, &QPushButton::clicked, this, &MainWindow::handleSystemReset);
        sidePanel->addWidget(resetBtn);
    }

    // Logout Button
    auto* logoutBtn = new QPushButton("  Log Out", sidebar);
    logoutBtn->setObjectName("SidebarLogoutBtn");
    logoutBtn->setIcon(createNavIcon(NavIconType::Logout, QColor("#f87171"), 18));
    logoutBtn->setIconSize(QSize(18, 18));
    logoutBtn->setCursor(Qt::PointingHandCursor);
    connect(logoutBtn, &QPushButton::clicked, this, &MainWindow::handleLogout);
    sidePanel->addWidget(logoutBtn);

    rootLayout->addWidget(sidebar);

    // ================= MODULE CONTENT STACK =================
    m_stack = new QStackedWidget(central);
    m_dashboard = new DashboardWidget(m_stack);
    m_billing = new BillingWidget(m_user.fullName, m_user.isAdmin(), m_stack);
    m_menu = new MenuWidget(canAccessModule(2), m_stack);
    m_inventory = new InventoryWidget(canAccessModule(3), m_stack);
    m_employees = new EmployeeWidget(canAccessModule(4), m_stack);

    m_stack->addWidget(m_dashboard);
    m_stack->addWidget(m_billing);
    m_stack->addWidget(m_menu);
    m_stack->addWidget(m_inventory);
    m_stack->addWidget(m_employees);

    connect(m_navList, &QListWidget::currentRowChanged,
        this, &MainWindow::onNavigationChanged);

    rootLayout->addWidget(m_stack, 1);
    setCentralWidget(central);

    // Select the first module this user has permission to view
    int initialRow = 0;
    for (int i = 0; i < 5; ++i) {
        if (canAccessModule(i)) {
            initialRow = i;
            break;
        }
    }
    m_navList->setCurrentRow(initialRow);
}

bool MainWindow::canAccessModule(int index) const {
    if (m_user.isAdmin()) return true;
    switch (index) {
    case 0: return m_user.hasPermission("dashboard");
    case 1: return m_user.hasPermission("billing");
    case 2: return m_user.hasPermission("menu");
    case 3: return m_user.hasPermission("inventory");
    case 4: return m_user.hasPermission("employees");
    default: return false;
    }
}

void MainWindow::onNavigationChanged(int index) {
    if (index < 0 || index >= m_stack->count()) return;

    if (!canAccessModule(index)) {
        return;
    }

    m_stack->setCurrentIndex(index);
    if (index == 0) m_dashboard->refreshData();
    else if (index == 1) m_billing->refreshMenuCache();
    else if (index == 2) m_menu->refreshTable();
    else if (index == 3) m_inventory->refreshTable();
    else if (index == 4) m_employees->refreshTable();
}

void MainWindow::handleAccountSettings() {
    if (!m_user.isAdmin()) return;

    QDialog dlg(this);
    dlg.setWindowTitle("Admin Account Settings");
    dlg.setFixedWidth(430);

    auto* outer = new QVBoxLayout(&dlg);
    outer->setContentsMargins(24, 24, 24, 24);

    auto* card = new QFrame(&dlg);
    card->setObjectName("CardFrame");
    auto* lay = new QVBoxLayout(card);
    lay->setContentsMargins(22, 22, 22, 22);
    lay->setSpacing(12);

    auto* title = new QLabel("Update Admin Credentials", card);
    title->setObjectName("PageTitle");
    lay->addWidget(title);

    auto* sub = new QLabel("Change your Admin sign-in username and password:", card);
    sub->setObjectName("PageSubtitle");
    sub->setWordWrap(true);
    lay->addWidget(sub);

    auto* currPassEdit = new QLineEdit(card);
    currPassEdit->setEchoMode(QLineEdit::Password);
    currPassEdit->setPlaceholderText("Current Password");

    auto* newUserEdit = new QLineEdit(card);
    newUserEdit->setText(m_user.username);
    newUserEdit->setPlaceholderText("New Admin Username");

    auto* newPassEdit = new QLineEdit(card);
    newPassEdit->setEchoMode(QLineEdit::Password);
    newPassEdit->setPlaceholderText("New Password (min 4 characters)");

    auto* confirmPassEdit = new QLineEdit(card);
    confirmPassEdit->setEchoMode(QLineEdit::Password);
    confirmPassEdit->setPlaceholderText("Confirm New Password");

    auto* errLbl = new QLabel(card);
    errLbl->setStyleSheet("color: #b91c1c; font-weight: 500;");
    errLbl->setWordWrap(true);
    errLbl->hide();

    lay->addWidget(currPassEdit);
    lay->addWidget(newUserEdit);
    lay->addWidget(newPassEdit);
    lay->addWidget(confirmPassEdit);
    lay->addWidget(errLbl);

    auto* btnRow = new QHBoxLayout();
    auto* cancelBtn = new QPushButton("Cancel", card);
    cancelBtn->setAutoDefault(false);
    cancelBtn->setDefault(false);

    auto* saveBtn = new QPushButton("Save Credentials", card);
    saveBtn->setObjectName("PrimaryBtn");
    saveBtn->setAutoDefault(false);
    saveBtn->setDefault(false);

    btnRow->addStretch();
    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(saveBtn);
    lay->addLayout(btnRow);

    outer->addWidget(card);

    connect(cancelBtn, &QPushButton::clicked, &dlg, &QDialog::reject);
    connect(currPassEdit, &QLineEdit::returnPressed, &dlg, [&]() { newUserEdit->setFocus(); });
    connect(newUserEdit, &QLineEdit::returnPressed, &dlg, [&]() { newPassEdit->setFocus(); });
    connect(newPassEdit, &QLineEdit::returnPressed, &dlg, [&]() { confirmPassEdit->setFocus(); });

    auto saveCredentials = [&]() {
        if (newPassEdit->text() != confirmPassEdit->text()) {
            errLbl->setText("New password and confirmation do not match.");
            errLbl->show();
            return;
        }

        QString errorOut;
        if (DatabaseManager::instance().updateAdminCredentials(
            m_user.id, currPassEdit->text(), newUserEdit->text(), newPassEdit->text(), errorOut)) {
            m_user.username = newUserEdit->text().trimmed();
            dlg.accept();
        }
        else {
            errLbl->setText(errorOut);
            errLbl->show();
        }
        };

    connect(confirmPassEdit, &QLineEdit::returnPressed, &dlg, saveCredentials);
    connect(saveBtn, &QPushButton::clicked, &dlg, saveCredentials);

    currPassEdit->setFocus();
    if (dlg.exec() == QDialog::Accepted) {
        QMessageBox::information(
            this,
            "Credentials Updated",
            QString("Admin login updated successfully. Use username '%1' next time you sign in.")
            .arg(m_user.username)
        );
    }
}

void MainWindow::handleSystemReset() {
    if (!m_user.isAdmin()) return;

    QDialog dlg(this);
    dlg.setWindowTitle("Confirm System Reset");
    dlg.setFixedWidth(440);

    auto* outer = new QVBoxLayout(&dlg);
    outer->setContentsMargins(24, 24, 24, 24);

    auto* card = new QFrame(&dlg);
    card->setObjectName("CardFrame");
    auto* lay = new QVBoxLayout(card);
    lay->setContentsMargins(22, 22, 22, 22);
    lay->setSpacing(12);

    auto* title = new QLabel("Factory Reset Operational Data", card);
    title->setObjectName("PageTitle");
    lay->addWidget(title);

    auto* warn = new QLabel(
        "This will permanently delete all sales, menu items, dish/ingredient images, inventory, and employee accounts. "
        "Your Admin account will be preserved.\n\nEnter Admin credentials to authorize:",
        card
    );
    warn->setObjectName("PageSubtitle");
    warn->setWordWrap(true);
    lay->addWidget(warn);

    auto* userEdit = new QLineEdit(card);
    userEdit->setPlaceholderText("Admin Username");

    auto* passEdit = new QLineEdit(card);
    passEdit->setEchoMode(QLineEdit::Password);
    passEdit->setPlaceholderText("Admin Password");

    auto* errLbl = new QLabel(card);
    errLbl->setStyleSheet("color: #b91c1c; font-weight: 500;");
    errLbl->setWordWrap(true);
    errLbl->hide();

    lay->addWidget(userEdit);
    lay->addWidget(passEdit);
    lay->addWidget(errLbl);

    auto* btnRow = new QHBoxLayout();
    auto* cancelBtn = new QPushButton("Cancel", card);
    cancelBtn->setAutoDefault(false);
    cancelBtn->setDefault(false);

    auto* confirmBtn = new QPushButton("Wipe && Reset Data", card);
    confirmBtn->setObjectName("DangerBtn");
    confirmBtn->setAutoDefault(false);
    confirmBtn->setDefault(false);

    btnRow->addStretch();
    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(confirmBtn);
    lay->addLayout(btnRow);

    outer->addWidget(card);

    connect(cancelBtn, &QPushButton::clicked, &dlg, &QDialog::reject);

    // Enter in Username -> move cursor to Password
    connect(userEdit, &QLineEdit::returnPressed, &dlg, [&]() {
        if (!userEdit->text().trimmed().isEmpty()) {
            passEdit->setFocus();
        }
        });

    auto attemptReset = [&]() {
        const QString u = userEdit->text().trimmed();
        const QString p = passEdit->text();
        if (u.isEmpty() || p.isEmpty()) {
            errLbl->setText("Please enter both Admin username and password.");
            errLbl->show();
            return;
        }

        auto authOpt = DatabaseManager::instance().authenticateUser(u, p);
        if (!authOpt.has_value() || !authOpt->isAdmin()) {
            errLbl->setText("Invalid Admin username or password.");
            errLbl->show();
            passEdit->clear();
            passEdit->setFocus();
            return;
        }

        // Mouse-only final confirmation dialog (immune to Enter / Spacebar)
        QDialog confirmDlg(&dlg);
        confirmDlg.setWindowTitle("Final Confirmation Required");
        confirmDlg.setFixedWidth(400);

        auto* cOuter = new QVBoxLayout(&confirmDlg);
        cOuter->setContentsMargins(20, 20, 20, 20);

        auto* cCard = new QFrame(&confirmDlg);
        cCard->setObjectName("CardFrame");
        auto* cLay = new QVBoxLayout(cCard);
        cLay->setContentsMargins(20, 20, 20, 20);
        cLay->setSpacing(12);

        auto* cTitle = new QLabel("Are You Completely Sure?", cCard);
        cTitle->setObjectName("SectionTitle");
        cLay->addWidget(cTitle);

        auto* cMsg = new QLabel(
            "All operational records and uploaded images will be permanently erased.\n"
            "Click \"Yes, Wipe Everything\" with your mouse to confirm.",
            cCard
        );
        cMsg->setObjectName("PageSubtitle");
        cMsg->setWordWrap(true);
        cLay->addWidget(cMsg);

        auto* cBtnRow = new QHBoxLayout();
        auto* noBtn = new QPushButton("No, Keep Data", cCard);
        noBtn->setAutoDefault(false);
        noBtn->setDefault(false);
        noBtn->setFocusPolicy(Qt::NoFocus);
        noBtn->setCursor(Qt::PointingHandCursor);

        auto* yesBtn = new QPushButton("Yes, Wipe Everything", cCard);
        yesBtn->setObjectName("DangerBtn");
        yesBtn->setAutoDefault(false);
        yesBtn->setDefault(false);
        yesBtn->setFocusPolicy(Qt::NoFocus);
        yesBtn->setCursor(Qt::PointingHandCursor);

        cBtnRow->addStretch();
        cBtnRow->addWidget(noBtn);
        cBtnRow->addWidget(yesBtn);
        cLay->addLayout(cBtnRow);

        cOuter->addWidget(cCard);

        connect(noBtn, &QPushButton::clicked, &confirmDlg, &QDialog::reject);
        connect(yesBtn, &QPushButton::clicked, &confirmDlg, &QDialog::accept);

        passEdit->clearFocus();
        if (confirmDlg.exec() != QDialog::Accepted) {
            return;
        }

        QString errorOut;
        if (DatabaseManager::instance().resetSystemData(u, p, errorOut)) {
            dlg.accept();
        }
        else {
            errLbl->setText(errorOut);
            errLbl->show();
        }
        };

    connect(passEdit, &QLineEdit::returnPressed, &dlg, attemptReset);
    connect(confirmBtn, &QPushButton::clicked, &dlg, attemptReset);

    userEdit->setFocus();
    if (dlg.exec() == QDialog::Accepted) {
        m_dashboard->refreshData();
        m_billing->refreshMenuCache();
        m_menu->refreshTable();
        m_inventory->refreshTable();
        m_employees->refreshTable();
        m_navList->setCurrentRow(0);
        QMessageBox::information(
            this,
            "System Reset Complete",
            "All operational data and uploaded images have been cleared."
        );
    }
}

void MainWindow::handleLogout() {
    m_loggedOut = true;
    close();
}