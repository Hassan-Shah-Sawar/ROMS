#include "InventoryWidget.h"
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

    QPixmap createWideIngredientBanner(const QString& fullPath, int width = 440, int height = 160) {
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
        const qreal cy = height * 0.54;
        p.drawRect(QRectF(cx - 24, cy - 14, 48, 36));
        p.drawLine(QPointF(cx - 24, cy - 14), QPointF(cx - 14, cy - 26));
        p.drawLine(QPointF(cx + 24, cy - 14), QPointF(cx + 14, cy - 26));
        p.drawLine(QPointF(cx - 14, cy - 26), QPointF(cx + 14, cy - 26));
        p.drawLine(QPointF(cx - 8, cy + 2), QPointF(cx + 8, cy + 2));

        return out;
    }

    QPixmap createIngPreviewPixmap(const QString& fullPath, int w = 88, int h = 54) {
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

    class IngredientCardWidget : public QFrame {
    public:
        IngredientCardWidget(const InventoryItem& item, bool isSelected, std::function<void()> onClick, QWidget* parent = nullptr)
            : QFrame(parent), m_onClick(std::move(onClick)) {
            setCursor(Qt::PointingHandCursor);
            setFixedHeight(236);
            setMinimumWidth(260);

            const bool low = item.isLowStock();

            setStyleSheet(
                isSelected
                ? "QFrame { background-color: #ffffff; border: 2.5px solid #0d9488; border-radius: 12px; }"
                : (low
                    ? "QFrame { background-color: #ffffff; border: 1.5px solid #fca5a5; border-radius: 12px; }"
                    "QFrame:hover { border: 2px solid #ef4444; }"
                    : "QFrame { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 12px; }"
                    "QFrame:hover { border: 1.5px solid #94a3b8; }")
            );

            auto* lay = new QVBoxLayout(this);
            lay->setContentsMargins(0, 0, 0, 12);
            lay->setSpacing(8);

            auto* bannerLbl = new QLabel(this);
            bannerLbl->setFixedHeight(145);
            bannerLbl->setAlignment(Qt::AlignCenter);
            bannerLbl->setStyleSheet("border: none; background: transparent;");

            const QString fullPath = item.imagePath.trimmed().isEmpty()
                ? QString()
                : (QCoreApplication::applicationDirPath() + "/" + item.imagePath);
            bannerLbl->setPixmap(createWideIngredientBanner(fullPath, 440, 160));
            bannerLbl->setScaledContents(true);
            lay->addWidget(bannerLbl);

            auto* infoRow = new QHBoxLayout();
            infoRow->setContentsMargins(14, 2, 14, 0);

            auto* nameLbl = new QLabel(item.name, this);
            nameLbl->setStyleSheet("font-size: 14px; font-weight: 700; color: #0f172a; border: none;");

            auto* qtyLbl = new QLabel(
                QString("%1 %2").arg(QString::number(item.quantity, 'f', 2), item.unit),
                this
            );
            qtyLbl->setStyleSheet(
                low
                ? "font-size: 14px; font-weight: 700; color: #b91c1c; border: none;"
                : "font-size: 14px; font-weight: 700; color: #0d9488; border: none;"
            );

            infoRow->addWidget(nameLbl, 1);
            infoRow->addWidget(qtyLbl);
            lay->addLayout(infoRow);

            auto* metaRow = new QHBoxLayout();
            metaRow->setContentsMargins(14, 0, 14, 0);

            auto* threshLbl = new QLabel(
                QString("Min Alert: %1 %2").arg(QString::number(item.minThreshold, 'f', 2), item.unit),
                this
            );
            threshLbl->setStyleSheet("font-size: 12px; color: #64748b; border: none;");

            auto* statusPill = new QLabel(low ? "LOW STOCK" : "IN STOCK", this);
            statusPill->setStyleSheet(
                low
                ? "background-color: #fee2e2; color: #b91c1c; font-size: 11px; font-weight: 700; padding: 2px 9px; border-radius: 9px; border: none;"
                : "background-color: #dcfce7; color: #15803d; font-size: 11px; font-weight: 700; padding: 2px 9px; border-radius: 9px; border: none;"
            );

            metaRow->addWidget(threshLbl);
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

InventoryWidget::InventoryWidget(bool canEdit, QWidget* parent)
    : QWidget(parent), m_canEdit(canEdit) {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(24, 22, 24, 22);
    mainLayout->setSpacing(16);

    auto* titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    auto* titleLbl = new QLabel("Inventory Visual Showcase & Stock Control", this);
    titleLbl->setObjectName("PageTitle");
    auto* subLbl = new QLabel(
        "Click any ingredient card to edit details, upload photos, delete, or adjust stock quantity",
        this
    );
    subLbl->setObjectName("PageSubtitle");
    titleCol->addWidget(titleLbl);
    titleCol->addWidget(subLbl);
    mainLayout->addLayout(titleCol);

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

    if (m_canEdit) {
        auto* controlsCard = new QFrame(this);
        controlsCard->setObjectName("CardFrame");
        auto* controlsLayout = new QVBoxLayout(controlsCard);
        controlsLayout->setContentsMargins(18, 14, 18, 14);
        controlsLayout->setSpacing(12);

        auto* addTitle = new QLabel("Add, Edit or Adjust Inventory Item", controlsCard);
        addTitle->setObjectName("SectionTitle");
        controlsLayout->addWidget(addTitle);

        // Row 1: Photo + Ingredient Name + Unit + Quantity + Threshold
        auto* row1 = new QHBoxLayout();
        row1->setSpacing(10);

        m_imagePreviewLabel = new QLabel(controlsCard);
        m_imagePreviewLabel->setFixedSize(88, 54);
        m_imagePreviewLabel->setPixmap(createIngPreviewPixmap(QString()));

        auto* imgBtn = new QPushButton("Choose Photo...", controlsCard);
        imgBtn->setMinimumWidth(125);
        imgBtn->setCursor(Qt::PointingHandCursor);
        connect(imgBtn, &QPushButton::clicked, this, &InventoryWidget::handleChooseImage);

        m_nameEdit = new QLineEdit(controlsCard);
        m_nameEdit->setPlaceholderText("Ingredient Name (e.g., Cooking Oil)");

        m_unitEdit = new QLineEdit(controlsCard);
        m_unitEdit->setPlaceholderText("Unit (kg, L, pcs)");
        m_unitEdit->setMaximumWidth(130);

        m_initialQtySpin = new QDoubleSpinBox(controlsCard);
        m_initialQtySpin->setRange(0.0, 99999.0);
        m_initialQtySpin->setDecimals(2);
        m_initialQtySpin->setPrefix("Qty: ");
        m_initialQtySpin->setMinimumWidth(125);

        m_thresholdSpin = new QDoubleSpinBox(controlsCard);
        m_thresholdSpin->setRange(0.0, 99999.0);
        m_thresholdSpin->setDecimals(2);
        m_thresholdSpin->setPrefix("Min: ");
        m_thresholdSpin->setMinimumWidth(125);

        row1->addWidget(m_imagePreviewLabel);
        row1->addWidget(imgBtn);
        row1->addWidget(m_nameEdit, 2);
        row1->addWidget(m_unitEdit, 1);
        row1->addWidget(m_initialQtySpin);
        row1->addWidget(m_thresholdSpin);
        controlsLayout->addLayout(row1);

        // Row 2: Quick Stock Delta + Add / Update / Delete Buttons
        auto* row2 = new QHBoxLayout();
        row2->setSpacing(10);

        auto* adjLbl = new QLabel("Quick Stock Delta:", controlsCard);
        adjLbl->setObjectName("PageSubtitle");

        m_deltaSpin = new QDoubleSpinBox(controlsCard);
        m_deltaSpin->setRange(-99999.0, 99999.0);
        m_deltaSpin->setDecimals(2);
        m_deltaSpin->setPrefix("+/- ");
        m_deltaSpin->setMinimumWidth(125);

        auto* adjBtn = new QPushButton("Apply Stock Delta", controlsCard);
        adjBtn->setCursor(Qt::PointingHandCursor);

        auto* addBtn = new QPushButton("Add Ingredient", controlsCard);
        addBtn->setObjectName("PrimaryBtn");
        addBtn->setMinimumWidth(130);
        addBtn->setCursor(Qt::PointingHandCursor);

        auto* updBtn = new QPushButton("Update Selected", controlsCard);
        updBtn->setMinimumWidth(135);
        updBtn->setCursor(Qt::PointingHandCursor);

        auto* delBtn = new QPushButton("Delete Selected", controlsCard);
        delBtn->setObjectName("DangerBtn");
        delBtn->setMinimumWidth(130);
        delBtn->setCursor(Qt::PointingHandCursor);

        connect(adjBtn, &QPushButton::clicked, this, &InventoryWidget::handleAdjustQuantity);
        connect(addBtn, &QPushButton::clicked, this, &InventoryWidget::handleAddIngredient);
        connect(updBtn, &QPushButton::clicked, this, &InventoryWidget::handleUpdateIngredient);
        connect(delBtn, &QPushButton::clicked, this, &InventoryWidget::handleDeleteIngredient);

        row2->addWidget(adjLbl);
        row2->addWidget(m_deltaSpin);
        row2->addWidget(adjBtn);
        row2->addStretch();
        row2->addWidget(addBtn);
        row2->addWidget(updBtn);
        row2->addWidget(delBtn);
        controlsLayout->addLayout(row2);

        mainLayout->addWidget(controlsCard);
    }

    refreshTable();
}

void InventoryWidget::updateImagePreview(const QString& relativeOrFullPath) {
    if (!m_canEdit || !m_imagePreviewLabel) return;
    if (relativeOrFullPath.trimmed().isEmpty()) {
        m_imagePreviewLabel->setPixmap(createIngPreviewPixmap(QString()));
        return;
    }

    QFileInfo fi(relativeOrFullPath);
    const QString resolvedPath = fi.isAbsolute()
        ? relativeOrFullPath
        : (QCoreApplication::applicationDirPath() + "/" + relativeOrFullPath);

    m_imagePreviewLabel->setPixmap(createIngPreviewPixmap(resolvedPath));
}

QString InventoryWidget::saveImageToResources(const QString& sourceFilePath) {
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

    const QString targetDir = QCoreApplication::applicationDirPath() + "/resources/inventory_images";
    QDir dir;
    if (!dir.mkpath(targetDir)) {
        return QString();
    }

    const QString uniqueName = QString("ing_%1.png").arg(QDateTime::currentMSecsSinceEpoch());
    const QString destFullPath = targetDir + "/" + uniqueName;

    if (!img.save(destFullPath, "PNG")) {
        return QString();
    }

    return QString("resources/inventory_images/%1").arg(uniqueName);
}

void InventoryWidget::handleChooseImage() {
    const QString filter = "All Files (*.*);;Image Files (*.png *.jpg *.jpeg *.webp *.bmp *.gif *.tif *.tiff)";
    const QString filePath = QFileDialog::getOpenFileName(
        this,
        "Select Ingredient Photo",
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

void InventoryWidget::rebuildCardGrid() {
    while (QLayoutItem* item = m_gridLayout->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }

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
        p.drawRect(QRectF(18, 25, 28, 22));
        p.drawLine(QPointF(18, 25), QPointF(24, 17));
        p.drawLine(QPointF(46, 25), QPointF(40, 17));
        p.drawLine(QPointF(24, 17), QPointF(40, 17));
        p.drawLine(QPointF(28, 33), QPointF(36, 33));
        p.end();

        auto* iconLbl = new QLabel(emptyCard);
        iconLbl->setPixmap(pm);
        iconLbl->setAlignment(Qt::AlignCenter);

        auto* titleLbl = new QLabel("Inventory Shelf is Empty", emptyCard);
        titleLbl->setObjectName("SectionTitle");
        titleLbl->setAlignment(Qt::AlignCenter);

        auto* subLbl = new QLabel(
            "Use the editor below to add ingredients, upload photos, and set low-stock alerts.",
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

        auto* card = new IngredientCardWidget(
            m_cachedItems[i],
            isSelected,
            [this, i]() { selectInventoryItem(i); },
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

void InventoryWidget::refreshTable() {
    m_selectedId = -1;
    m_selectedIndex = -1;
    m_pendingImagePath.clear();
    updateImagePreview(QString());

    m_cachedItems = DatabaseManager::instance().getAllInventory();
    rebuildCardGrid();
}

void InventoryWidget::selectInventoryItem(int index) {
    if (index < 0 || index >= m_cachedItems.size()) return;

    m_selectedIndex = index;
    const auto& selected = m_cachedItems[index];
    m_selectedId = selected.id;
    m_pendingImagePath = selected.imagePath;

    if (m_canEdit) {
        m_nameEdit->setText(selected.name);
        m_unitEdit->setText(selected.unit);
        m_initialQtySpin->setValue(selected.quantity);
        m_thresholdSpin->setValue(selected.minThreshold);
        updateImagePreview(selected.imagePath);
    }

    rebuildCardGrid();
}

void InventoryWidget::handleAddIngredient() {
    if (m_nameEdit->text().trimmed().isEmpty() || m_unitEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Validation", "Ingredient name and unit are required.");
        return;
    }

    const QString storedRelPath = saveImageToResources(m_pendingImagePath);

    InventoryItem item{
        0,
        m_nameEdit->text().trimmed(),
        m_unitEdit->text().trimmed(),
        m_initialQtySpin->value(),
        m_thresholdSpin->value(),
        storedRelPath
    };

    if (DatabaseManager::instance().addInventoryItem(item)) {
        m_nameEdit->clear();
        m_unitEdit->clear();
        m_initialQtySpin->setValue(0.0);
        m_thresholdSpin->setValue(0.0);
        m_pendingImagePath.clear();
        updateImagePreview(QString());
        refreshTable();
    }
    else {
        QMessageBox::critical(this, "Database Error", "Failed to add inventory item.");
    }
}

void InventoryWidget::handleUpdateIngredient() {
    if (m_selectedId < 0) {
        QMessageBox::warning(this, "Selection Required", "Click an ingredient card first to update it.");
        return;
    }

    if (m_nameEdit->text().trimmed().isEmpty() || m_unitEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Validation", "Ingredient name and unit are required.");
        return;
    }

    const QString storedRelPath = saveImageToResources(m_pendingImagePath);

    InventoryItem item{
        m_selectedId,
        m_nameEdit->text().trimmed(),
        m_unitEdit->text().trimmed(),
        m_initialQtySpin->value(),
        m_thresholdSpin->value(),
        storedRelPath
    };

    if (DatabaseManager::instance().updateInventoryItem(item)) {
        refreshTable();
    }
    else {
        QMessageBox::critical(this, "Database Error", "Failed to update inventory item.");
    }
}

void InventoryWidget::handleDeleteIngredient() {
    if (m_selectedId < 0 || m_selectedIndex < 0 || m_selectedIndex >= m_cachedItems.size()) {
        QMessageBox::warning(this, "Selection Required", "Click an ingredient card first to delete it.");
        return;
    }

    const QString ingName = m_cachedItems[m_selectedIndex].name;
    const auto reply = QMessageBox::question(
        this,
        "Confirm Ingredient Deletion",
        QString("Are you sure you want to permanently delete '%1' from inventory?").arg(ingName),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );
    if (reply != QMessageBox::Yes) return;

    QString errorOut;
    if (DatabaseManager::instance().deleteInventoryItem(m_selectedId, errorOut)) {
        m_nameEdit->clear();
        m_unitEdit->clear();
        m_initialQtySpin->setValue(0.0);
        m_thresholdSpin->setValue(0.0);
        refreshTable();
    }
    else {
        QMessageBox::critical(this, "Delete Error", errorOut);
    }
}

void InventoryWidget::handleAdjustQuantity() {
    if (m_selectedId < 0 || m_selectedIndex < 0 || m_selectedIndex >= m_cachedItems.size()) {
        QMessageBox::warning(this, "Selection Required", "Click an ingredient card first.");
        return;
    }

    const double delta = m_deltaSpin->value();
    if (qFuzzyIsNull(delta)) {
        QMessageBox::warning(this, "Validation", "Enter a non-zero quantity change.");
        return;
    }

    const double currentQty = m_cachedItems[m_selectedIndex].quantity;
    if (currentQty + delta < 0.0) {
        QMessageBox::warning(this, "Invalid Stock", "Adjustment cannot reduce stock below 0.");
        return;
    }

    QString errorOut;
    if (DatabaseManager::instance().adjustStock(m_selectedId, delta, errorOut)) {
        m_deltaSpin->setValue(0.0);
        refreshTable();
    }
    else {
        QMessageBox::critical(
            this,
            "Database Error",
            errorOut.isEmpty() ? "Failed to adjust stock quantity." : errorOut
        );
    }
}