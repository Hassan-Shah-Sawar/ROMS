#include "EmployeeWidget.h"
#include "ImageLoader.h"
#include "database/DatabaseManager.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QPushButton>
#include <QMessageBox>
#include <QFileDialog>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDateTime>
#include <QImageReader>
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <functional>

namespace {

    QPixmap createCircularAvatar(const QString& fullPath, int logicalSize = 68) {
        const qreal dpr = 2.0;
        const int pxSize = static_cast<int>(logicalSize * dpr);

        QPixmap out(pxSize, pxSize);
        out.fill(Qt::transparent);
        out.setDevicePixelRatio(dpr);

        QPainter p(&out);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);

        const qreal s = static_cast<qreal>(logicalSize);

        QPainterPath circle;
        circle.addEllipse(QRectF(1, 1, s - 2, s - 2));
        p.setClipPath(circle);

        if (!fullPath.trimmed().isEmpty()) {
            QPixmap src = QPixmap::fromImage(ImageLoader::loadAnyImage(fullPath));
            if (!src.isNull()) {
                QPixmap scaled = src.scaled(pxSize, pxSize, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
                const int x = (scaled.width() - pxSize) / 2;
                const int y = (scaled.height() - pxSize) / 2;
                QPixmap cropped = scaled.copy(x, y, pxSize, pxSize);
                cropped.setDevicePixelRatio(dpr);
                p.drawPixmap(QRect(0, 0, logicalSize, logicalSize), cropped);

                p.setClipping(false);
                p.setPen(QPen(QColor("#cbd5e1"), 1.5));
                p.setBrush(Qt::NoBrush);
                p.drawEllipse(QRectF(1, 1, s - 2, s - 2));
                return out;
            }
        }

        // Default clean slate avatar silhouette
        p.fillRect(QRectF(0, 0, s, s), QColor("#e2e8f0"));
        QPen pen(QColor("#64748b"), 2.1, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(QPointF(s * 0.50, s * 0.38), s * 0.16, s * 0.16);

        QPainterPath shoulders;
        shoulders.moveTo(s * 0.22, s * 0.84);
        shoulders.quadTo(s * 0.50, s * 0.56, s * 0.78, s * 0.84);
        p.drawPath(shoulders);

        return out;
    }

    class StaffCardWidget : public QFrame {
    public:
        StaffCardWidget(const Employee& emp, bool isSelected, std::function<void()> onClick, QWidget* parent = nullptr)
            : QFrame(parent), m_onClick(std::move(onClick)) {
            setCursor(Qt::PointingHandCursor);
            setFixedHeight(192);
            setMinimumWidth(275);

            const bool active = emp.isEmployed();

            setStyleSheet(
                isSelected
                ? "QFrame { background-color: #ffffff; border: 2.5px solid #0d9488; border-radius: 12px; }"
                : "QFrame { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 12px; }"
                "QFrame:hover { border: 1.5px solid #94a3b8; }"
            );

            auto* lay = new QVBoxLayout(this);
            lay->setContentsMargins(16, 14, 16, 14);
            lay->setSpacing(10);

            // Top Row: Circular Portrait + Name, Role & Status Pill
            auto* topRow = new QHBoxLayout();
            topRow->setSpacing(12);

            auto* avatarLbl = new QLabel(this);
            avatarLbl->setFixedSize(68, 68);
            avatarLbl->setStyleSheet("border: none; background: transparent;");
            const QString fullPath = emp.imagePath.trimmed().isEmpty()
                ? QString()
                : (QCoreApplication::applicationDirPath() + "/" + emp.imagePath);
            avatarLbl->setPixmap(createCircularAvatar(fullPath, 68));

            auto* infoCol = new QVBoxLayout();
            infoCol->setSpacing(4);

            auto* nameLbl = new QLabel(emp.fullName, this);
            nameLbl->setStyleSheet("font-size: 15px; font-weight: 700; color: #0f172a; border: none;");

            auto* roleRow = new QHBoxLayout();
            roleRow->setSpacing(6);

            auto* roleLbl = new QLabel(emp.jobTitle, this);
            roleLbl->setStyleSheet(
                "background-color: #f1f5f9; color: #334155; font-size: 11px; font-weight: 700; "
                "padding: 2px 8px; border-radius: 7px; border: none;"
            );

            auto* statusPill = new QLabel(emp.status, this);
            statusPill->setStyleSheet(
                active
                ? "background-color: #dcfce7; color: #15803d; font-size: 11px; font-weight: 700; padding: 2px 8px; border-radius: 7px; border: none;"
                : "background-color: #fee2e2; color: #b91c1c; font-size: 11px; font-weight: 700; padding: 2px 8px; border-radius: 7px; border: none;"
            );

            roleRow->addWidget(roleLbl);
            roleRow->addWidget(statusPill);
            roleRow->addStretch();

            auto* phoneLbl = new QLabel(QString("Phone: %1").arg(emp.contact), this);
            phoneLbl->setStyleSheet("font-size: 12px; color: #64748b; border: none;");

            infoCol->addWidget(nameLbl);
            infoCol->addLayout(roleRow);
            infoCol->addWidget(phoneLbl);

            topRow->addWidget(avatarLbl);
            topRow->addLayout(infoCol, 1);
            lay->addLayout(topRow);

            // Divider Line
            auto* line = new QFrame(this);
            line->setFrameShape(QFrame::HLine);
            line->setStyleSheet("background-color: #f1f5f9; max-height: 1px; border: none;");
            lay->addWidget(line);

            // Bottom Metadata: Login Username & Allowed Software Modules
            const QString userTxt = emp.username.trimmed().isEmpty()
                ? QStringLiteral("Login: Disabled")
                : QString("Login: @%1").arg(emp.username);
            const QString permTxt = emp.permissions.trimmed().isEmpty()
                ? QStringLiteral("Access: None")
                : QString("Access: %1").arg(emp.permissions);

            auto* userLbl = new QLabel(userTxt, this);
            userLbl->setStyleSheet(
                emp.username.trimmed().isEmpty()
                ? "font-size: 11px; color: #94a3b8; font-weight: 600; border: none;"
                : "font-size: 11px; color: #0d9488; font-weight: 700; border: none;"
            );

            auto* permLbl = new QLabel(permTxt, this);
            permLbl->setStyleSheet("font-size: 11px; color: #475569; border: none;");
            permLbl->setWordWrap(true);

            lay->addWidget(userLbl);
            lay->addWidget(permLbl);
        }

    protected:
        void mousePressEvent(QMouseEvent* event) override {
            if (event->button() == Qt::LeftButton && m_onClick) {
                m_onClick();
            }
            QFrame::mousePressEvent(event);
        }

    private:
        std::function<void()> m_onClick;
    };

} // namespace

EmployeeWidget::EmployeeWidget(bool canEdit, QWidget* parent)
    : QWidget(parent), m_canEdit(canEdit) {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(24, 22, 24, 22);
    mainLayout->setSpacing(16);

    // Header Row
    auto* titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    auto* titleLbl = new QLabel("Employee Directory & Access Control", this);
    titleLbl->setObjectName("PageTitle");
    auto* subLbl = new QLabel(
        "Click any staff card to edit profile photo, login credentials, and module permissions",
        this
    );
    subLbl->setObjectName("PageSubtitle");
    titleCol->addWidget(titleLbl);
    titleCol->addWidget(subLbl);
    mainLayout->addLayout(titleCol);

    // Scrollable 3-Column Staff Card Grid
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setStyleSheet("QScrollArea { background: transparent; border: none; }");

    m_gridContainer = new QWidget(m_scrollArea);
    m_gridContainer->setStyleSheet("background: transparent;");
    m_gridLayout = new QGridLayout(m_gridContainer);
    m_gridLayout->setContentsMargins(2, 2, 8, 8);
    m_gridLayout->setSpacing(16);

    m_scrollArea->setWidget(m_gridContainer);
    mainLayout->addWidget(m_scrollArea, 1);

    // Spacious Three-Row Admin Editor Card
    if (m_canEdit) {
        auto* formCard = new QFrame(this);
        formCard->setObjectName("CardFrame");
        auto* formLayout = new QVBoxLayout(formCard);
        formLayout->setContentsMargins(18, 14, 18, 14);
        formLayout->setSpacing(12);

        auto* formTitle = new QLabel("Employee Profile, Photo, Login & Permissions", formCard);
        formTitle->setObjectName("SectionTitle");
        formLayout->addWidget(formTitle);

        // Row 1: Circular Avatar Preview + Choose Photo + Full Name + Role + Phone + Active
        auto* profileRow = new QHBoxLayout();
        profileRow->setSpacing(10);

        m_imagePreviewLabel = new QLabel(formCard);
        m_imagePreviewLabel->setFixedSize(52, 52);
        m_imagePreviewLabel->setPixmap(createCircularAvatar(QString(), 52));

        auto* imgBtn = new QPushButton("Choose Photo...", formCard);
        imgBtn->setMinimumWidth(125);
        imgBtn->setCursor(Qt::PointingHandCursor);
        connect(imgBtn, &QPushButton::clicked, this, &EmployeeWidget::handleChooseImage);

        m_nameEdit = new QLineEdit(formCard);
        m_nameEdit->setPlaceholderText("Full Name (e.g., Ali Raza)");

        m_roleCombo = new QComboBox(formCard);
        m_roleCombo->setEditable(true);
        m_roleCombo->setMinimumWidth(135);
        m_roleCombo->addItems({ "Manager", "Chef", "Cashier", "Waiter" });

        m_phoneEdit = new QLineEdit(formCard);
        m_phoneEdit->setPlaceholderText("Phone Number");

        m_activeCheck = new QCheckBox("Active", formCard);
        m_activeCheck->setChecked(true);

        profileRow->addWidget(m_imagePreviewLabel);
        profileRow->addWidget(imgBtn);
        profileRow->addWidget(m_nameEdit, 2);
        profileRow->addWidget(m_roleCombo, 1);
        profileRow->addWidget(m_phoneEdit, 1);
        profileRow->addWidget(m_activeCheck);
        formLayout->addLayout(profileRow);

        // Row 2: Software Login Credentials + Granular Module Checkboxes
        auto* accessRow = new QHBoxLayout();
        accessRow->setSpacing(10);

        m_usernameEdit = new QLineEdit(formCard);
        m_usernameEdit->setPlaceholderText("Login Username (optional)");

        m_passwordEdit = new QLineEdit(formCard);
        m_passwordEdit->setEchoMode(QLineEdit::Password);
        m_passwordEdit->setPlaceholderText("Password (min 4 chars)");

        auto* permLbl = new QLabel("Allowed Modules:", formCard);
        permLbl->setObjectName("SectionTitle");

        m_permDashboard = new QCheckBox("Dashboard", formCard);
        m_permBilling = new QCheckBox("Sales & Billing", formCard);
        m_permMenu = new QCheckBox("Menu", formCard);
        m_permInventory = new QCheckBox("Inventory", formCard);
        m_permEmployees = new QCheckBox("Employees", formCard);

        accessRow->addWidget(m_usernameEdit, 1);
        accessRow->addWidget(m_passwordEdit, 1);
        accessRow->addSpacing(4);
        accessRow->addWidget(permLbl);
        accessRow->addWidget(m_permDashboard);
        accessRow->addWidget(m_permBilling);
        accessRow->addWidget(m_permMenu);
        accessRow->addWidget(m_permInventory);
        accessRow->addWidget(m_permEmployees);
        formLayout->addLayout(accessRow);

        // Row 3: Action Buttons (Add, Update, Delete)
        auto* btnRow = new QHBoxLayout();
        btnRow->setSpacing(10);

        auto* addBtn = new QPushButton("Add Employee", formCard);
        addBtn->setObjectName("PrimaryBtn");
        addBtn->setMinimumWidth(130);
        addBtn->setCursor(Qt::PointingHandCursor);

        auto* updBtn = new QPushButton("Update Selected", formCard);
        updBtn->setMinimumWidth(135);
        updBtn->setCursor(Qt::PointingHandCursor);

        auto* delBtn = new QPushButton("Delete Selected", formCard);
        delBtn->setObjectName("DangerBtn");
        delBtn->setMinimumWidth(135);
        delBtn->setCursor(Qt::PointingHandCursor);

        connect(addBtn, &QPushButton::clicked, this, &EmployeeWidget::handleAddEmployee);
        connect(updBtn, &QPushButton::clicked, this, &EmployeeWidget::handleUpdateEmployee);
        connect(delBtn, &QPushButton::clicked, this, &EmployeeWidget::handleDeleteEmployee);
        connect(m_roleCombo, &QComboBox::currentTextChanged, this, &EmployeeWidget::applyRolePreset);

        btnRow->addStretch();
        btnRow->addWidget(addBtn);
        btnRow->addWidget(updBtn);
        btnRow->addWidget(delBtn);
        formLayout->addLayout(btnRow);

        mainLayout->addWidget(formCard);
        applyRolePreset(m_roleCombo->currentText());
    }

    refreshTable();
}

void EmployeeWidget::updateImagePreview(const QString& relativeOrFullPath) {
    if (!m_canEdit || !m_imagePreviewLabel) return;
    if (relativeOrFullPath.trimmed().isEmpty()) {
        m_imagePreviewLabel->setPixmap(createCircularAvatar(QString(), 52));
        return;
    }

    QFileInfo fi(relativeOrFullPath);
    const QString resolvedPath = fi.isAbsolute()
        ? relativeOrFullPath
        : (QCoreApplication::applicationDirPath() + "/" + relativeOrFullPath);

    m_imagePreviewLabel->setPixmap(createCircularAvatar(resolvedPath, 52));
}

QString EmployeeWidget::saveImageToResources(const QString& sourceFilePath) {
    if (sourceFilePath.trimmed().isEmpty()) {
        return QString();
    }

    QFileInfo srcInfo(sourceFilePath);
    if (!srcInfo.isAbsolute()) {
        return sourceFilePath;
    }

    QString err;
    QImage img = ImageLoader::loadAnyImage(sourceFilePath, &err);
    if (img.isNull()) {
        QMessageBox::warning(
            this,
            "Unsupported Image",
            QString("Could not decode the selected image:\n%1").arg(err)
        );
        return QString();
    }

    if (img.width() > 600) {
        img = img.scaledToWidth(600, Qt::SmoothTransformation);
    }

    const QString targetDir = QCoreApplication::applicationDirPath() + "/resources/employee_images";
    QDir dir;
    if (!dir.mkpath(targetDir)) {
        return QString();
    }

    const QString uniqueName = QString("emp_%1.png").arg(QDateTime::currentMSecsSinceEpoch());
    const QString destFullPath = targetDir + "/" + uniqueName;

    if (!img.save(destFullPath, "PNG")) {
        return QString();
    }

    return QString("resources/employee_images/%1").arg(uniqueName);
}

void EmployeeWidget::handleChooseImage() {
    const QString filter = "All Files (*.*);;Image Files (*.png *.jpg *.jpeg *.webp *.bmp *.gif *.tif *.tiff)";
    const QString filePath = QFileDialog::getOpenFileName(
        this,
        "Select Employee Photo",
        QString(),
        filter
    );
    if (filePath.isEmpty()) return;

    QString err;
    QImage probe = ImageLoader::loadAnyImage(filePath, &err);
    if (probe.isNull()) {
        QMessageBox::warning(
            this,
            "Invalid Image",
            QString("Cannot read this image file:\n%1").arg(err)
        );
        return;
    }

    m_pendingImagePath = filePath;
    updateImagePreview(m_pendingImagePath);
}

void EmployeeWidget::applyRolePreset(const QString& roleText) {
    if (!m_canEdit) return;
    if (m_selectedId >= 0) return;

    const QString r = roleText.trimmed();
    if (r.compare("Manager", Qt::CaseInsensitive) == 0) {
        setPermissionCheckboxes("dashboard,billing,menu,inventory");
    }
    else if (r.compare("Cashier", Qt::CaseInsensitive) == 0) {
        setPermissionCheckboxes("billing");
    }
    else if (r.compare("Chef", Qt::CaseInsensitive) == 0) {
        setPermissionCheckboxes("billing,menu,inventory");
    }
    else {
        setPermissionCheckboxes("");
    }
}

QString EmployeeWidget::collectPermissionsString() const {
    QStringList list;
    if (m_permDashboard->isChecked()) list << "dashboard";
    if (m_permBilling->isChecked()) list << "billing";
    if (m_permMenu->isChecked()) list << "menu";
    if (m_permInventory->isChecked()) list << "inventory";
    if (m_permEmployees->isChecked()) list << "employees";
    return list.join(',');
}

void EmployeeWidget::setPermissionCheckboxes(const QString& permCsv) {
    const QStringList parts = permCsv.split(',', Qt::SkipEmptyParts);
    auto has = [&](const QString& key) {
        for (const QString& p : parts) {
            if (p.trimmed().compare(key, Qt::CaseInsensitive) == 0) return true;
        }
        return false;
        };

    m_permDashboard->setChecked(has("dashboard"));
    m_permBilling->setChecked(has("billing"));
    m_permMenu->setChecked(has("menu"));
    m_permInventory->setChecked(has("inventory"));
    m_permEmployees->setChecked(has("employees"));
}

void EmployeeWidget::rebuildCardGrid() {
    while (QLayoutItem* item = m_gridLayout->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }

    for (int r = 0; r < 50; ++r) m_gridLayout->setRowStretch(r, 0);
    for (int c = 0; c < 3; ++c) m_gridLayout->setColumnStretch(c, 0);

    if (m_cachedEmployees.isEmpty()) {
        auto* emptyCard = new QFrame(m_gridContainer);
        emptyCard->setObjectName("CardFrame");
        auto* lay = new QVBoxLayout(emptyCard);
        lay->setAlignment(Qt::AlignCenter);
        lay->setSpacing(8);
        lay->setContentsMargins(32, 48, 32, 48);

        QPixmap pm(64, 64);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#f0fdfa"));
        p.drawEllipse(QRectF(2, 2, 60, 60));

        p.setPen(QPen(QColor("#0d9488"), 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(QPointF(32, 25), 7.5, 7.5);
        QPainterPath shoulders;
        shoulders.moveTo(18, 46);
        shoulders.quadTo(32, 34, 46, 46);
        p.drawPath(shoulders);
        p.end();

        auto* iconLbl = new QLabel(emptyCard);
        iconLbl->setPixmap(pm);
        iconLbl->setAlignment(Qt::AlignCenter);

        auto* titleLbl = new QLabel("No Staff Members Registered", emptyCard);
        titleLbl->setObjectName("SectionTitle");
        titleLbl->setAlignment(Qt::AlignCenter);

        auto* subLbl = new QLabel(
            "Register staff below, upload profile photos, assign login credentials, and configure module access.",
            emptyCard
        );
        subLbl->setObjectName("PageSubtitle");
        subLbl->setAlignment(Qt::AlignCenter);
        subLbl->setWordWrap(true);

        lay->addStretch();
        lay->addWidget(iconLbl);
        lay->addWidget(titleLbl);
        lay->addWidget(subLbl);
        lay->addStretch();

        m_gridLayout->addWidget(emptyCard, 0, 0);
        m_gridLayout->setColumnStretch(0, 1);
        m_gridLayout->setRowStretch(0, 1);
        return;
    }

    const int columns = 3;
    for (int i = 0; i < m_cachedEmployees.size(); ++i) {
        const int row = i / columns;
        const int col = i % columns;
        const bool isSelected = (i == m_selectedIndex);

        auto* card = new StaffCardWidget(
            m_cachedEmployees[i],
            isSelected,
            [this, i]() { selectEmployee(i); },
            m_gridContainer
        );
        m_gridLayout->addWidget(card, row, col);
    }

    for (int c = 0; c < columns; ++c) {
        m_gridLayout->setColumnStretch(c, 1);
    }
    const int lastRow = (m_cachedEmployees.size() - 1) / columns + 1;
    m_gridLayout->setRowStretch(lastRow, 1);
}

void EmployeeWidget::refreshTable() {
    m_selectedId = -1;
    m_selectedIndex = -1;
    m_pendingImagePath.clear();
    updateImagePreview(QString());

    m_cachedEmployees = DatabaseManager::instance().getAllEmployees();
    rebuildCardGrid();
}

void EmployeeWidget::selectEmployee(int index) {
    if (index < 0 || index >= m_cachedEmployees.size()) return;

    m_selectedIndex = index;
    const auto& emp = m_cachedEmployees[index];
    m_selectedId = emp.id;
    m_pendingImagePath = emp.imagePath;

    if (m_canEdit) {
        m_nameEdit->setText(emp.fullName);
        m_roleCombo->setCurrentText(emp.jobTitle);
        m_phoneEdit->setText(emp.contact);
        m_activeCheck->setChecked(emp.isEmployed());
        m_usernameEdit->setText(emp.username);
        m_passwordEdit->clear();
        m_passwordEdit->setPlaceholderText("Leave blank to keep existing password");
        setPermissionCheckboxes(emp.permissions);
        updateImagePreview(emp.imagePath);
    }

    rebuildCardGrid();
}

void EmployeeWidget::handleAddEmployee() {
    const QString name = m_nameEdit->text().trimmed();
    const QString phone = m_phoneEdit->text().trimmed();
    const QString role = m_roleCombo->currentText().trimmed();
    const QString loginUser = m_usernameEdit->text().trimmed();
    const QString loginPass = m_passwordEdit->text();

    if (name.isEmpty() || phone.isEmpty() || role.isEmpty()) {
        QMessageBox::warning(this, "Validation", "Employee full name, role, and phone contact are required.");
        return;
    }

    const QString storedRelPath = saveImageToResources(m_pendingImagePath);

    Employee emp{
        0,
        name,
        phone,
        role,
        m_activeCheck->isChecked() ? QStringLiteral("Active") : QStringLiteral("Inactive"),
        loginUser,
        collectPermissionsString(),
        storedRelPath
    };

    QString errorOut;
    if (DatabaseManager::instance().addEmployee(emp, loginPass, errorOut)) {
        m_nameEdit->clear();
        m_phoneEdit->clear();
        m_usernameEdit->clear();
        m_passwordEdit->clear();
        m_passwordEdit->setPlaceholderText("Password (min 4 chars)");
        m_activeCheck->setChecked(true);
        m_pendingImagePath.clear();
        updateImagePreview(QString());
        refreshTable();
        applyRolePreset(m_roleCombo->currentText());
    }
    else {
        QMessageBox::critical(this, "Employee Error", errorOut);
    }
}

void EmployeeWidget::handleUpdateEmployee() {
    if (m_selectedId < 0) {
        QMessageBox::warning(this, "Selection Required", "Click a staff card first to update.");
        return;
    }

    const QString name = m_nameEdit->text().trimmed();
    const QString phone = m_phoneEdit->text().trimmed();
    const QString role = m_roleCombo->currentText().trimmed();
    const QString loginUser = m_usernameEdit->text().trimmed();
    const QString newPass = m_passwordEdit->text();

    if (name.isEmpty() || phone.isEmpty() || role.isEmpty()) {
        QMessageBox::warning(this, "Validation", "Employee full name, role, and phone contact are required.");
        return;
    }

    const QString storedRelPath = saveImageToResources(m_pendingImagePath);

    Employee emp{
        m_selectedId,
        name,
        phone,
        role,
        m_activeCheck->isChecked() ? QStringLiteral("Active") : QStringLiteral("Inactive"),
        loginUser,
        collectPermissionsString(),
        storedRelPath
    };

    QString errorOut;
    if (DatabaseManager::instance().updateEmployee(emp, newPass, errorOut)) {
        m_passwordEdit->clear();
        m_passwordEdit->setPlaceholderText("Password (min 4 chars)");
        refreshTable();
    }
    else {
        QMessageBox::critical(this, "Employee Error", errorOut);
    }
}

void EmployeeWidget::handleDeleteEmployee() {
    if (m_selectedId < 0 || m_selectedIndex < 0 || m_selectedIndex >= m_cachedEmployees.size()) {
        QMessageBox::warning(this, "Selection Required", "Click a staff card first to delete.");
        return;
    }

    const QString empName = m_cachedEmployees[m_selectedIndex].fullName;
    const auto reply = QMessageBox::question(
        this,
        "Confirm Employee Deletion",
        QString("Are you sure you want to permanently delete '%1' and revoke their software login?").arg(empName),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );
    if (reply != QMessageBox::Yes) return;

    QString errorOut;
    if (DatabaseManager::instance().deleteEmployee(m_selectedId, errorOut)) {
        m_nameEdit->clear();
        m_phoneEdit->clear();
        m_usernameEdit->clear();
        m_passwordEdit->clear();
        refreshTable();
    }
    else {
        QMessageBox::critical(this, "Delete Error", errorOut);
    }
}