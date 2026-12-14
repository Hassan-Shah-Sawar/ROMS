#include "MenuWidget.h"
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

    QPixmap createWideDishBanner(const QString& fullPath, int width = 440, int height = 165) {
        const qreal dpr = 2.0;
        const int pxW = static_cast<int>(width * dpr);
        const int pxH = static_cast<int>(height * dpr);

        QPixmap out(pxW, pxH);
        out.fill(Qt::transparent);
        out.setDevicePixelRatio(dpr);

        QPainter p(&out);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);

        QPainterPath clip;
        const qreal r = 11.0;
        clip.moveTo(0, height);
        clip.lineTo(0, r);
        clip.quadTo(0, 0, r, 0);
        clip.lineTo(width - r, 0);
        clip.quadTo(width, 0, width, r);
        clip.lineTo(width, height);
        clip.closeSubpath();
        p.setClipPath(clip);

        if (!fullPath.trimmed().isEmpty()) {
            QPixmap src = QPixmap::fromImage(ImageLoader::loadAnyImage(fullPath));
            if (!src.isNull()) {
                QPixmap scaled = src.scaled(pxW, pxH, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
                const int x = (scaled.width() - pxW) / 2;
                const int y = (scaled.height() - pxH) / 2;
                QPixmap cropped = scaled.copy(x, y, pxW, pxH);
                cropped.setDevicePixelRatio(dpr);
                p.drawPixmap(QRect(0, 0, width, height), cropped);
                return out;
            }
        }

        QLinearGradient grad(0, 0, width, height);
        grad.setColorAt(0.0, QColor("#e2e8f0"));
        grad.setColorAt(1.0, QColor("#cbd5e1"));
        p.fillRect(0, 0, width, height, grad);

        QPen pen(QColor("#64748b"), 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);

        const qreal cx = width * 0.50;
        const qreal cy = height * 0.56;
        QPainterPath dome;
        dome.moveTo(cx - 26, cy);
        dome.arcTo(QRectF(cx - 26, cy - 26, 52, 52), 0, 180);
        p.drawPath(dome);
        p.drawLine(QPointF(cx - 32, cy + 6), QPointF(cx + 32, cy + 6));

        return out;
    }

    QPixmap createPreviewBoxPixmap(const QString& fullPath, int w = 88, int h = 54) {
        QPixmap out(w, h);
        out.fill(Qt::transparent);

        QPainter p(&out);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);

        QPainterPath clip;
        clip.addRoundedRect(QRectF(0, 0, w, h), 8, 8);
        p.setClipPath(clip);

        if (!fullPath.trimmed().isEmpty()) {
            QPixmap src = QPixmap::fromImage(ImageLoader::loadAnyImage(fullPath));
            if (!src.isNull()) {
                p.fillRect(0, 0, w, h, QColor("#f1f5f9"));
                QPixmap scaled = src.scaled(w - 4, h - 4, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                const int x = (w - scaled.width()) / 2;
                const int y = (h - scaled.height()) / 2;
                p.drawPixmap(x, y, scaled);
                return out;
            }
        }

        p.fillRect(0, 0, w, h, QColor("#f1f5f9"));
        p.setPen(QPen(QColor("#94a3b8"), 1.6));
        p.drawText(QRectF(0, 0, w, h), Qt::AlignCenter, "No Photo");
        return out;
    }

    class DishCardWidget : public QFrame {
    public:
        DishCardWidget(const MenuItem& item, bool isSelected, std::function<void()> onClick, QWidget* parent = nullptr)
            : QFrame(parent), m_onClick(std::move(onClick)) {
            setCursor(Qt::PointingHandCursor);
            setFixedHeight(238);
            setMinimumWidth(260);

            setStyleSheet(
                isSelected
                ? "QFrame { background-color: #ffffff; border: 2.5px solid #0d9488; border-radius: 12px; }"
                : "QFrame { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 12px; }"
                "QFrame:hover { border: 1.5px solid #94a3b8; }"
            );

            auto* lay = new QVBoxLayout(this);
            lay->setContentsMargins(0, 0, 0, 12);
            lay->setSpacing(8);

            auto* bannerLbl = new QLabel(this);
            bannerLbl->setFixedHeight(150);
            bannerLbl->setAlignment(Qt::AlignCenter);
            bannerLbl->setStyleSheet("border: none; background: transparent;");

            const QString fullPath = item.imagePath.trimmed().isEmpty()
                ? QString()
                : (QCoreApplication::applicationDirPath() + "/" + item.imagePath);
            bannerLbl->setPixmap(createWideDishBanner(fullPath, 440, 165));
            bannerLbl->setScaledContents(true);
            lay->addWidget(bannerLbl);

            auto* infoRow = new QHBoxLayout();
            infoRow->setContentsMargins(14, 2, 14, 0);

            auto* nameLbl = new QLabel(item.name, this);
            nameLbl->setStyleSheet("font-size: 14px; font-weight: 700; color: #0f172a; border: none;");

            auto* priceLbl = new QLabel(QString("Rs. %1").arg(QString::number(item.price, 'f', 0)), this);
            priceLbl->setStyleSheet("font-size: 14px; font-weight: 700; color: #0d9488; border: none;");

            infoRow->addWidget(nameLbl, 1);
            infoRow->addWidget(priceLbl);
            lay->addLayout(infoRow);

            auto* metaRow = new QHBoxLayout();
            metaRow->setContentsMargins(14, 0, 14, 0);

            auto* catLbl = new QLabel(item.category, this);
            catLbl->setStyleSheet("font-size: 12px; color: #64748b; border: none;");

            auto* statusPill = new QLabel(item.isAvailable ? "Active" : "Inactive", this);
            statusPill->setStyleSheet(
                item.isAvailable
                ? "background-color: #dcfce7; color: #15803d; font-size: 11px; font-weight: 700; padding: 2px 9px; border-radius: 9px; border: none;"
                : "background-color: #fee2e2; color: #b91c1c; font-size: 11px; font-weight: 700; padding: 2px 9px; border-radius: 9px; border: none;"
            );

            metaRow->addWidget(catLbl);
            metaRow->addStretch();
            metaRow->addWidget(statusPill);
            lay->addLayout(metaRow);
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

MenuWidget::MenuWidget(bool canEdit, QWidget* parent)
    : QWidget(parent), m_canEdit(canEdit) {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(24, 22, 24, 22);
    mainLayout->setSpacing(16);

    // Header Row
    auto* titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    auto* titleLbl = new QLabel("Menu Showcase & Management", this);
    titleLbl->setObjectName("PageTitle");
    auto* subLbl = new QLabel(
        m_canEdit
        ? "Click any dish card to edit its photo, price, category, or availability"
        : "Browse restaurant dishes, high-resolution photos, and availability",
        this
    );
    subLbl->setObjectName("PageSubtitle");
    titleCol->addWidget(titleLbl);
    titleCol->addWidget(subLbl);
    mainLayout->addLayout(titleCol);

    // Scrollable Foodpanda-Style Dish Card Grid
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

    // Spacious Two-Row Admin Editor Card
    if (m_canEdit) {
        auto* formCard = new QFrame(this);
        formCard->setObjectName("CardFrame");
        auto* formLayout = new QVBoxLayout(formCard);
        formLayout->setContentsMargins(18, 14, 18, 14);
        formLayout->setSpacing(12);

        auto* formTitle = new QLabel("Add or Edit Menu Dish", formCard);
        formTitle->setObjectName("SectionTitle");
        formLayout->addWidget(formTitle);

        // Row 1: Photo Preview + Upload + Dish Name + Category + Price
        auto* inputsRow = new QHBoxLayout();
        inputsRow->setSpacing(12);

        m_imagePreviewLabel = new QLabel(formCard);
        m_imagePreviewLabel->setFixedSize(88, 54);
        m_imagePreviewLabel->setPixmap(createPreviewBoxPixmap(QString()));

        auto* imgBtn = new QPushButton("Choose Photo...", formCard);
        imgBtn->setMinimumWidth(125);
        imgBtn->setCursor(Qt::PointingHandCursor);
        connect(imgBtn, &QPushButton::clicked, this, &MenuWidget::handleChooseImage);

        m_nameEdit = new QLineEdit(formCard);
        m_nameEdit->setPlaceholderText("Dish Name (e.g., Chicken Biryani)");
        m_nameEdit->setMinimumWidth(200);

        m_categoryCombo = new QComboBox(formCard);
        m_categoryCombo->setEditable(true);
        m_categoryCombo->setMinimumWidth(150);
        m_categoryCombo->addItems({ "Main Course", "Appetizers", "Beverages", "Desserts" });

        m_priceSpin = new QDoubleSpinBox(formCard);
        m_priceSpin->setRange(0.0, 99999.99);
        m_priceSpin->setDecimals(2);
        m_priceSpin->setPrefix("Rs. ");
        m_priceSpin->setMinimumWidth(130);

        inputsRow->addWidget(m_imagePreviewLabel);
        inputsRow->addWidget(imgBtn);
        inputsRow->addWidget(m_nameEdit, 2);
        inputsRow->addWidget(m_categoryCombo, 1);
        inputsRow->addWidget(m_priceSpin);
        formLayout->addLayout(inputsRow);

        // Row 2: Availability Checkbox + Action Buttons
        auto* actionsRow = new QHBoxLayout();
        actionsRow->setSpacing(10);

        m_availableCheck = new QCheckBox("Available for Ordering", formCard);
        m_availableCheck->setChecked(true);

        auto* addBtn = new QPushButton("Add Dish", formCard);
        addBtn->setObjectName("PrimaryBtn");
        addBtn->setMinimumWidth(120);
        addBtn->setCursor(Qt::PointingHandCursor);

        auto* updBtn = new QPushButton("Update Selected", formCard);
        updBtn->setMinimumWidth(135);
        updBtn->setCursor(Qt::PointingHandCursor);

        auto* togBtn = new QPushButton("Toggle Status", formCard);
        togBtn->setMinimumWidth(125);
        togBtn->setCursor(Qt::PointingHandCursor);

        auto* delBtn = new QPushButton("Delete Dish", formCard);
        delBtn->setObjectName("DangerBtn");
        delBtn->setMinimumWidth(120);
        delBtn->setCursor(Qt::PointingHandCursor);

        connect(addBtn, &QPushButton::clicked, this, &MenuWidget::handleAddItem);
        connect(updBtn, &QPushButton::clicked, this, &MenuWidget::handleUpdateItem);
        connect(togBtn, &QPushButton::clicked, this, &MenuWidget::handleToggleActive);
        connect(delBtn, &QPushButton::clicked, this, &MenuWidget::handleDeleteItem);

        actionsRow->addWidget(m_availableCheck);
        actionsRow->addStretch();
        actionsRow->addWidget(addBtn);
        actionsRow->addWidget(updBtn);
        actionsRow->addWidget(togBtn);
        actionsRow->addWidget(delBtn);
        formLayout->addLayout(actionsRow);

        mainLayout->addWidget(formCard);
    }

    refreshTable();
}

void MenuWidget::updateImagePreview(const QString& relativeOrFullPath) {
    if (!m_canEdit || !m_imagePreviewLabel) return;
    if (relativeOrFullPath.trimmed().isEmpty()) {
        m_imagePreviewLabel->setPixmap(createPreviewBoxPixmap(QString()));
        return;
    }

    QFileInfo fi(relativeOrFullPath);
    const QString resolvedPath = fi.isAbsolute()
        ? relativeOrFullPath
        : (QCoreApplication::applicationDirPath() + "/" + relativeOrFullPath);

    m_imagePreviewLabel->setPixmap(createPreviewBoxPixmap(resolvedPath));
}

QString MenuWidget::saveImageToResources(const QString& sourceFilePath) {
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

    if (img.width() > 800) {
        img = img.scaledToWidth(800, Qt::SmoothTransformation);
    }

    const QString targetDir = QCoreApplication::applicationDirPath() + "/resources/menu_images";
    QDir dir;
    if (!dir.mkpath(targetDir)) {
        return QString();
    }

    const QString uniqueName = QString("dish_%1.png").arg(QDateTime::currentMSecsSinceEpoch());
    const QString destFullPath = targetDir + "/" + uniqueName;

    if (!img.save(destFullPath, "PNG")) {
        return QString();
    }

    return QString("resources/menu_images/%1").arg(uniqueName);
}

void MenuWidget::handleChooseImage() {
    const QString filter = "All Files (*.*);;Image Files (*.png *.jpg *.jpeg *.webp *.bmp *.gif *.tif *.tiff)";
    const QString filePath = QFileDialog::getOpenFileName(
        this,
        "Select Dish Photo",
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

void MenuWidget::rebuildCardGrid() {
    while (QLayoutItem* item = m_gridLayout->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }

    // Reset row/column stretches from previous state
    for (int r = 0; r < 50; ++r) m_gridLayout->setRowStretch(r, 0);
    for (int c = 0; c < 3; ++c) m_gridLayout->setColumnStretch(c, 0);

    if (m_cachedItems.isEmpty()) {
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
        QPainterPath dome;
        dome.moveTo(16, 38);
        dome.arcTo(QRectF(16, 22, 32, 32), 0, 180);
        p.drawPath(dome);
        p.drawLine(QPointF(12, 43), QPointF(52, 43));
        p.end();

        auto* iconLbl = new QLabel(emptyCard);
        iconLbl->setPixmap(pm);
        iconLbl->setAlignment(Qt::AlignCenter);

        auto* titleLbl = new QLabel("Menu Catalog is Empty", emptyCard);
        titleLbl->setObjectName("SectionTitle");
        titleLbl->setAlignment(Qt::AlignCenter);

        auto* subLbl = new QLabel(
            "Use the editor below to upload dish photos, set prices, and build your menu.",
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
    for (int i = 0; i < m_cachedItems.size(); ++i) {
        const int row = i / columns;
        const int col = i % columns;
        const bool isSelected = (i == m_selectedIndex);

        auto* card = new DishCardWidget(
            m_cachedItems[i],
            isSelected,
            [this, i]() { selectMenuItem(i); },
            m_gridContainer
        );
        m_gridLayout->addWidget(card, row, col);
    }

    for (int c = 0; c < columns; ++c) {
        m_gridLayout->setColumnStretch(c, 1);
    }
    const int lastRow = (m_cachedItems.size() - 1) / columns + 1;
    m_gridLayout->setRowStretch(lastRow, 1);
}

void MenuWidget::refreshTable() {
    m_selectedId = -1;
    m_selectedIndex = -1;
    m_pendingImagePath.clear();
    updateImagePreview(QString());

    m_cachedItems = DatabaseManager::instance().getAllMenuItems(false);
    rebuildCardGrid();
}

void MenuWidget::selectMenuItem(int index) {
    if (index < 0 || index >= m_cachedItems.size()) return;

    m_selectedIndex = index;
    const auto& selected = m_cachedItems[index];
    m_selectedId = selected.id;
    m_pendingImagePath = selected.imagePath;

    if (m_canEdit) {
        m_nameEdit->setText(selected.name);
        m_categoryCombo->setCurrentText(selected.category);
        m_priceSpin->setValue(selected.price);
        m_availableCheck->setChecked(selected.isAvailable);
        updateImagePreview(selected.imagePath);
    }

    rebuildCardGrid();
}

void MenuWidget::handleAddItem() {
    const QString name = m_nameEdit->text().trimmed();
    const QString category = m_categoryCombo->currentText().trimmed();

    if (name.isEmpty() || category.isEmpty()) {
        QMessageBox::warning(this, "Validation", "Item name and category cannot be empty.");
        return;
    }

    if (qFuzzyIsNull(m_priceSpin->value())) {
        const auto reply = QMessageBox::question(
            this,
            "Confirm Zero Price",
            "The item price is set to 0.00. Do you want to add it anyway?"
        );
        if (reply != QMessageBox::Yes) return;
    }

    const QString storedRelPath = saveImageToResources(m_pendingImagePath);

    MenuItem item{
        0,
        name,
        category,
        m_priceSpin->value(),
        m_availableCheck->isChecked(),
        storedRelPath
    };

    if (DatabaseManager::instance().addMenuItem(item)) {
        m_nameEdit->clear();
        m_priceSpin->setValue(0.0);
        m_availableCheck->setChecked(true);
        m_pendingImagePath.clear();
        updateImagePreview(QString());
        refreshTable();
    }
    else {
        QMessageBox::critical(this, "Database Error", "Failed to add menu item.");
    }
}

void MenuWidget::handleUpdateItem() {
    if (m_selectedId < 0) {
        QMessageBox::warning(this, "Selection Required", "Click a dish card first to update it.");
        return;
    }

    const QString name = m_nameEdit->text().trimmed();
    const QString category = m_categoryCombo->currentText().trimmed();
    if (name.isEmpty() || category.isEmpty()) {
        QMessageBox::warning(this, "Validation", "Item name and category cannot be empty.");
        return;
    }

    const QString storedRelPath = saveImageToResources(m_pendingImagePath);

    MenuItem item{
        m_selectedId,
        name,
        category,
        m_priceSpin->value(),
        m_availableCheck->isChecked(),
        storedRelPath
    };

    if (DatabaseManager::instance().updateMenuItem(item)) {
        refreshTable();
    }
    else {
        QMessageBox::critical(this, "Database Error", "Failed to update menu item.");
    }
}

void MenuWidget::handleToggleActive() {
    if (m_selectedId < 0 || m_selectedIndex < 0 || m_selectedIndex >= m_cachedItems.size()) {
        QMessageBox::warning(this, "Selection Required", "Click a dish card first.");
        return;
    }

    const bool nextState = !m_cachedItems[m_selectedIndex].isAvailable;

    if (DatabaseManager::instance().setMenuItemAvailability(m_selectedId, nextState)) {
        m_availableCheck->setChecked(nextState);
        refreshTable();
    }
    else {
        QMessageBox::critical(this, "Database Error", "Failed to update item availability.");
    }
}

void MenuWidget::handleDeleteItem() {
    if (m_selectedId < 0 || m_selectedIndex < 0 || m_selectedIndex >= m_cachedItems.size()) {
        QMessageBox::warning(this, "Selection Required", "Click a dish card first to delete it.");
        return;
    }

    const QString dishName = m_cachedItems[m_selectedIndex].name;
    const auto reply = QMessageBox::question(
        this,
        "Confirm Dish Deletion",
        QString("Are you sure you want to permanently delete '%1' from the menu?").arg(dishName),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );
    if (reply != QMessageBox::Yes) return;

    QString errorOut;
    if (DatabaseManager::instance().deleteMenuItem(m_selectedId, errorOut)) {
        m_nameEdit->clear();
        m_priceSpin->setValue(0.0);
        m_availableCheck->setChecked(true);
        refreshTable();
    }
    else {
        QMessageBox::warning(this, "Cannot Delete Dish", errorOut);
    }
}