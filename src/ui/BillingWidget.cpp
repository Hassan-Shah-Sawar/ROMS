#include "BillingWidget.h"
#include "database/DatabaseManager.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QHeaderView>
#include <QMessageBox>
#include <QDialog>
#include <QSplitter>
#include <QHash>
#include <QCoreApplication>
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QPrinter>
#include <QPrintDialog>
#include <QTextDocument>
#include <QColor>
#include <QBrush>
#include <functional>

namespace {

    QPixmap createPosWideBanner(const QString& relativePath, int width = 280, int height = 125) {
        QPixmap out(width, height);
        out.fill(Qt::transparent);

        QPainter p(&out);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);

        QPainterPath clip;
        const qreal r = 10.0;
        clip.moveTo(0, height);
        clip.lineTo(0, r);
        clip.quadTo(0, 0, r, 0);
        clip.lineTo(width - r, 0);
        clip.quadTo(width, 0, width, r);
        clip.lineTo(width, height);
        clip.closeSubpath();
        p.setClipPath(clip);

        if (!relativePath.trimmed().isEmpty()) {
            const QString fullPath = QCoreApplication::applicationDirPath() + "/" + relativePath;
            QPixmap src(fullPath);
            if (!src.isNull()) {
                QPixmap scaled = src.scaled(width, height, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
                const int x = (scaled.width() - width) / 2;
                const int y = (scaled.height() - height) / 2;
                p.drawPixmap(0, 0, scaled.copy(x, y, width, height));
                return out;
            }
        }

        QLinearGradient grad(0, 0, width, height);
        grad.setColorAt(0.0, QColor("#e2e8f0"));
        grad.setColorAt(1.0, QColor("#cbd5e1"));
        p.fillRect(0, 0, width, height, grad);

        QPen pen(QColor("#64748b"), 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);

        const qreal cx = width * 0.50;
        const qreal cy = height * 0.56;
        QPainterPath dome;
        dome.moveTo(cx - 22, cy);
        dome.arcTo(QRectF(cx - 22, cy - 22, 44, 44), 0, 180);
        p.drawPath(dome);
        p.drawLine(QPointF(cx - 28, cy + 5), QPointF(cx + 28, cy + 5));

        return out;
    }

    QIcon createBillingDishIcon(const QString& relativePath, int logicalSize = 44) {
        const qreal dpr = 2.0;
        const int pxSize = static_cast<int>(logicalSize * dpr);

        QPixmap out(pxSize, pxSize);
        out.fill(Qt::transparent);
        out.setDevicePixelRatio(dpr);

        QPainter p(&out);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);

        if (!relativePath.trimmed().isEmpty()) {
            const QString fullPath = QCoreApplication::applicationDirPath() + "/" + relativePath;
            QPixmap src(fullPath);
            if (!src.isNull()) {
                QPixmap scaled = src.scaled(pxSize, pxSize, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
                const int x = (scaled.width() - pxSize) / 2;
                const int y = (scaled.height() - pxSize) / 2;
                QPixmap cropped = scaled.copy(x, y, pxSize, pxSize);
                cropped.setDevicePixelRatio(dpr);

                QPainterPath clip;
                clip.addRoundedRect(QRectF(0, 0, logicalSize, logicalSize), 9, 9);
                p.setClipPath(clip);
                p.drawPixmap(QRect(0, 0, logicalSize, logicalSize), cropped);
                return QIcon(out);
            }
        }

        const qreal s = static_cast<qreal>(logicalSize);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#f1f5f9"));
        p.drawRoundedRect(QRectF(0, 0, s, s), 9, 9);

        QPen pen(QColor("#94a3b8"), 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p.setPen(pen);
        QPainterPath dome;
        dome.moveTo(s * 0.24, s * 0.62);
        dome.arcTo(QRectF(s * 0.24, s * 0.34, s * 0.52, s * 0.52), 0, 180);
        p.drawPath(dome);
        p.drawLine(QPointF(s * 0.20, s * 0.68), QPointF(s * 0.80, s * 0.68));
        return QIcon(out);
    }

    QWidget* buildEmptyCartOverlay(QWidget* parent) {
        auto* box = new QWidget(parent);
        box->setObjectName("CartEmptyOverlay");
        auto* lay = new QVBoxLayout(box);
        lay->setAlignment(Qt::AlignCenter);
        lay->setSpacing(4);

        auto* title = new QLabel("Current Order is Empty", box);
        title->setObjectName("SectionTitle");
        title->setAlignment(Qt::AlignCenter);

        auto* sub = new QLabel("Tap any dish card on the left to build a new customer order.", box);
        sub->setObjectName("PageSubtitle");
        sub->setAlignment(Qt::AlignCenter);
        sub->setWordWrap(true);

        lay->addStretch();
        lay->addWidget(title);
        lay->addWidget(sub);
        lay->addStretch();
        return box;
    }

    class PosDishCard : public QFrame {
    public:
        PosDishCard(const MenuItem& item, std::function<void()> onAddClick, QWidget* parent = nullptr)
            : QFrame(parent), m_onAddClick(std::move(onAddClick)) {
            setCursor(Qt::PointingHandCursor);
            setFixedHeight(204);
            setMinimumWidth(205);

            setStyleSheet(
                "QFrame { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 12px; }"
                "QFrame:hover { border: 2px solid #0d9488; background-color: #f0fdfa; }"
            );

            auto* lay = new QVBoxLayout(this);
            lay->setContentsMargins(0, 0, 0, 10);
            lay->setSpacing(6);

            auto* banner = new QLabel(this);
            banner->setFixedHeight(125);
            banner->setStyleSheet("border: none; background: transparent;");
            banner->setPixmap(createPosWideBanner(item.imagePath, 280, 125));
            banner->setScaledContents(true);
            lay->addWidget(banner);

            auto* titleRow = new QHBoxLayout();
            titleRow->setContentsMargins(12, 2, 12, 0);

            auto* nameLbl = new QLabel(item.name, this);
            nameLbl->setStyleSheet("font-size: 13px; font-weight: 700; color: #0f172a; border: none; background: transparent;");

            auto* priceLbl = new QLabel(QString("Rs. %1").arg(QString::number(item.price, 'f', 0)), this);
            priceLbl->setStyleSheet("font-size: 13px; font-weight: 700; color: #0d9488; border: none; background: transparent;");

            titleRow->addWidget(nameLbl, 1);
            titleRow->addWidget(priceLbl);
            lay->addLayout(titleRow);

            auto* subRow = new QHBoxLayout();
            subRow->setContentsMargins(12, 0, 12, 0);

            auto* catLbl = new QLabel(item.category, this);
            catLbl->setStyleSheet("font-size: 11px; color: #64748b; border: none; background: transparent;");

            auto* addTag = new QLabel("+ Add", this);
            addTag->setStyleSheet(
                "background-color: #ccfbf1; color: #0f766e; font-size: 11px; font-weight: 700; "
                "padding: 2px 8px; border-radius: 8px; border: none;"
            );

            subRow->addWidget(catLbl);
            subRow->addStretch();
            subRow->addWidget(addTag);
            lay->addLayout(subRow);
        }

    protected:
        void mousePressEvent(QMouseEvent* event) override {
            if (event->button() == Qt::LeftButton && m_onAddClick) {
                m_onAddClick();
            }
            QFrame::mousePressEvent(event);
        }

    private:
        std::function<void()> m_onAddClick;
    };

} // namespace

BillingWidget::BillingWidget(const QString& cashierName, bool isAdmin, QWidget* parent)
    : QWidget(parent), m_cashierName(cashierName), m_isAdmin(isAdmin) {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(24, 20, 24, 20);
    mainLayout->setSpacing(14);

    // Header Row
    auto* headerRow = new QHBoxLayout();
    auto* titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);

    auto* titleLbl = new QLabel("Sales, Kitchen Queue & Billing POS", this);
    titleLbl->setObjectName("PageTitle");
    auto* subLbl = new QLabel(
        "Place table/takeaway orders, track status (Placed -> Cooking -> Served -> Cash Received), and print bills",
        this
    );
    subLbl->setObjectName("PageSubtitle");

    titleCol->addWidget(titleLbl);
    titleCol->addWidget(subLbl);

    auto* histBtn = new QPushButton("View Sales History", this);
    histBtn->setCursor(Qt::PointingHandCursor);
    connect(histBtn, &QPushButton::clicked, this, &BillingWidget::handleViewHistory);

    headerRow->addLayout(titleCol);
    headerRow->addStretch();
    headerRow->addWidget(histBtn);
    mainLayout->addLayout(headerRow);

    // Split Workspace: Left = Foodpanda Dish Cards | Right = New Order Cart + Active Orders Queue
    auto* bodyRow = new QHBoxLayout();
    bodyRow->setSpacing(16);

    // LEFT COLUMN: Visual Dish Cards + Quick Qty Multiplier
    auto* leftCol = new QVBoxLayout();
    leftCol->setSpacing(10);

    auto* qtyBar = new QFrame(this);
    qtyBar->setObjectName("CardFrame");
    auto* qtyBarLayout = new QHBoxLayout(qtyBar);
    qtyBarLayout->setContentsMargins(14, 10, 14, 10);

    auto* gridTitle = new QLabel("Available Menu Dishes", qtyBar);
    gridTitle->setObjectName("SectionTitle");

    auto* qtyLbl = new QLabel("Tap Quantity:", qtyBar);
    qtyLbl->setObjectName("PageSubtitle");

    m_qtySpin = new QSpinBox(qtyBar);
    m_qtySpin->setRange(1, 50);
    m_qtySpin->setValue(1);
    m_qtySpin->setMinimumWidth(70);

    qtyBarLayout->addWidget(gridTitle);
    qtyBarLayout->addStretch();
    qtyBarLayout->addWidget(qtyLbl);
    qtyBarLayout->addWidget(m_qtySpin);
    leftCol->addWidget(qtyBar);

    m_menuScroll = new QScrollArea(this);
    m_menuScroll->setWidgetResizable(true);
    m_menuScroll->setFrameShape(QFrame::NoFrame);
    m_menuScroll->setStyleSheet("QScrollArea { background: transparent; border: none; }");

    m_menuGridContainer = new QWidget(m_menuScroll);
    m_menuGridContainer->setStyleSheet("background: transparent;");
    m_menuGridLayout = new QGridLayout(m_menuGridContainer);
    m_menuGridLayout->setContentsMargins(2, 2, 8, 8);
    m_menuGridLayout->setSpacing(12);

    m_menuScroll->setWidget(m_menuGridContainer);
    leftCol->addWidget(m_menuScroll, 1);

    // RIGHT COLUMN: Top = New Order Builder | Bottom = Active Orders Lifecycle Queue
    auto* rightSplitter = new QSplitter(Qt::Vertical, this);
    rightSplitter->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);

    // 1. New Order Builder Card
    auto* cartCard = new QFrame(rightSplitter);
    cartCard->setObjectName("CardFrame");
    auto* cartLayout = new QVBoxLayout(cartCard);
    cartLayout->setContentsMargins(14, 12, 14, 12);
    cartLayout->setSpacing(8);

    auto* cartHeaderRow = new QHBoxLayout();
    auto* cartHeader = new QLabel("New Customer Order", cartCard);
    cartHeader->setObjectName("SectionTitle");

    auto* remBtn = new QPushButton("Remove", cartCard);
    remBtn->setObjectName("DangerBtn");
    remBtn->setCursor(Qt::PointingHandCursor);

    auto* clearBtn = new QPushButton("Clear", cartCard);
    clearBtn->setCursor(Qt::PointingHandCursor);

    connect(remBtn, &QPushButton::clicked, this, &BillingWidget::handleRemoveFromCart);
    connect(clearBtn, &QPushButton::clicked, this, [this]() {
        if (!m_currentCart.isEmpty()) {
            m_currentCart.clear();
            rebuildCartTable();
        }
        });

    cartHeaderRow->addWidget(cartHeader);
    cartHeaderRow->addStretch();
    cartHeaderRow->addWidget(remBtn);
    cartHeaderRow->addWidget(clearBtn);
    cartLayout->addLayout(cartHeaderRow);

    // Buyer Name & Table Number Row
    auto* customerRow = new QHBoxLayout();
    customerRow->setSpacing(8);

    m_buyerEdit = new QLineEdit(cartCard);
    m_buyerEdit->setPlaceholderText("Buyer Name (e.g., Hamza)");

    m_tableCombo = new QComboBox(cartCard);
    m_tableCombo->setEditable(true);
    m_tableCombo->setMinimumWidth(120);
    m_tableCombo->addItems({
        "Table 1", "Table 2", "Table 3", "Table 4", "Table 5", "Table 6",
        "Table 7", "Table 8", "Table 9", "Table 10", "Takeaway", "Delivery"
        });

    customerRow->addWidget(m_buyerEdit, 2);
    customerRow->addWidget(m_tableCombo, 1);
    cartLayout->addLayout(customerRow);

    m_cartTable = new QTableWidget(0, 4, cartCard);
    m_cartTable->setHorizontalHeaderLabels({ "Item", "Qty", "Price", "Total" });
    m_cartTable->verticalHeader()->setVisible(false);
    m_cartTable->verticalHeader()->setDefaultSectionSize(54);
    m_cartTable->setIconSize(QSize(44, 44));
    m_cartTable->setAlternatingRowColors(true);
    m_cartTable->setShowGrid(false);
    m_cartTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_cartTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_cartTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_cartTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_cartTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_cartTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_cartTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto* emptyCartOverlay = buildEmptyCartOverlay(cartCard);

    cartLayout->addWidget(m_cartTable, 1);
    cartLayout->addWidget(emptyCartOverlay, 1);

    auto* placeRow = new QHBoxLayout();
    m_totalLabel = new QLabel("Total: Rs. 0.00", cartCard);
    m_totalLabel->setStyleSheet("font-size: 17px; font-weight: 700; color: #0f172a;");

    auto* placeOrderBtn = new QPushButton("Place Order", cartCard);
    placeOrderBtn->setObjectName("PrimaryBtn");
    placeOrderBtn->setMinimumHeight(36);
    placeOrderBtn->setMinimumWidth(130);
    placeOrderBtn->setCursor(Qt::PointingHandCursor);
    connect(placeOrderBtn, &QPushButton::clicked, this, &BillingWidget::handlePlaceOrder);

    placeRow->addWidget(m_totalLabel);
    placeRow->addStretch();
    placeRow->addWidget(placeOrderBtn);
    cartLayout->addLayout(placeRow);

    // 2. Live Active Orders Queue Card (Placed -> Cooking -> Served -> Cash Received)
    auto* activeCard = new QFrame(rightSplitter);
    activeCard->setObjectName("CardFrame");
    auto* activeLayout = new QVBoxLayout(activeCard);
    activeLayout->setContentsMargins(14, 12, 14, 12);
    activeLayout->setSpacing(8);

    auto* activeHeaderRow = new QHBoxLayout();
    auto* activeTitle = new QLabel("Live Orders Queue", activeCard);
    activeTitle->setObjectName("SectionTitle");

    m_printOrderBtn = new QPushButton("Print Bill", activeCard);
    m_printOrderBtn->setCursor(Qt::PointingHandCursor);

    m_advanceStatusBtn = new QPushButton("Advance Status", activeCard);
    m_advanceStatusBtn->setObjectName("PrimaryBtn");
    m_advanceStatusBtn->setCursor(Qt::PointingHandCursor);

    connect(m_printOrderBtn, &QPushButton::clicked, this, &BillingWidget::handlePrintSelectedActiveOrder);
    connect(m_advanceStatusBtn, &QPushButton::clicked, this, &BillingWidget::handleAdvanceOrderStatus);

    activeHeaderRow->addWidget(activeTitle);
    activeHeaderRow->addStretch();
    activeHeaderRow->addWidget(m_printOrderBtn);
    activeHeaderRow->addWidget(m_advanceStatusBtn);
    activeLayout->addLayout(activeHeaderRow);

    m_activeOrdersTable = new QTableWidget(0, 6, activeCard);
    m_activeOrdersTable->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
    m_activeOrdersTable->setTextElideMode(Qt::ElideRight);
    m_activeOrdersTable->setHorizontalHeaderLabels({
        "Order", "Table", "Buyer", "Items & Time", "Total", "Status"
        });
    m_activeOrdersTable->verticalHeader()->setVisible(false);
    m_activeOrdersTable->setAlternatingRowColors(true);
    m_activeOrdersTable->setShowGrid(false);
    m_activeOrdersTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_activeOrdersTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_activeOrdersTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_activeOrdersTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_activeOrdersTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_activeOrdersTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    m_activeOrdersTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_activeOrdersTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_activeOrdersTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    connect(m_activeOrdersTable, &QTableWidget::itemSelectionChanged, this, [this]() {
        const int row = m_activeOrdersTable->currentRow();
        if (row < 0 || row >= m_activeOrders.size()) {
            m_advanceStatusBtn->setText("Advance Status");
            return;
        }
        const QString st = m_activeOrders[row].status;
        if (st == "Placed") m_advanceStatusBtn->setText("Mark Cooking");
        else if (st == "Cooking") m_advanceStatusBtn->setText("Mark Served");
        else m_advanceStatusBtn->setText("Cash Received");
        });

    activeLayout->addWidget(m_activeOrdersTable, 1);

    rightSplitter->addWidget(cartCard);
    rightSplitter->addWidget(activeCard);
    rightSplitter->setStretchFactor(0, 1);
    rightSplitter->setStretchFactor(1, 1);

    bodyRow->addLayout(leftCol, 1);
    bodyRow->addWidget(rightSplitter, 1);
    mainLayout->addLayout(bodyRow, 1);

    refreshMenuCache();
    rebuildCartTable();
    refreshActiveOrdersTable();
}

void BillingWidget::refreshMenuCache() {
    m_availableMenu = DatabaseManager::instance().getAllMenuItems(true);

    QHash<int, MenuItem> liveLookup;
    for (const auto& item : m_availableMenu) {
        liveLookup.insert(item.id, item);
    }

    if (!m_currentCart.isEmpty()) {
        QList<SaleLineItem> syncedCart;
        bool cartChanged = false;

        for (auto line : m_currentCart) {
            if (!liveLookup.contains(line.menuItemId)) {
                cartChanged = true;
                continue;
            }
            const MenuItem& liveItem = liveLookup[line.menuItemId];
            if (line.itemName != liveItem.name || !qFuzzyCompare(line.unitPrice + 1.0, liveItem.price + 1.0)) {
                line.itemName = liveItem.name;
                line.unitPrice = liveItem.price;
                line.recalculate();
                cartChanged = true;
            }
            syncedCart.append(line);
        }

        if (cartChanged) {
            m_currentCart = syncedCart;
            rebuildCartTable();
        }
    }

    rebuildMenuGrid();
    refreshActiveOrdersTable();
}

void BillingWidget::rebuildMenuGrid() {
    while (QLayoutItem* item = m_menuGridLayout->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }

    for (int r = 0; r < 50; ++r) m_menuGridLayout->setRowStretch(r, 0);
    for (int c = 0; c < 2; ++c) m_menuGridLayout->setColumnStretch(c, 0);

    if (m_availableMenu.isEmpty()) {
        auto* emptyCard = new QFrame(m_menuGridContainer);
        emptyCard->setObjectName("CardFrame");
        auto* lay = new QVBoxLayout(emptyCard);
        lay->setAlignment(Qt::AlignCenter);
        lay->setSpacing(6);
        lay->setContentsMargins(20, 36, 20, 36);

        auto* title = new QLabel("No Active Dishes Available", emptyCard);
        title->setObjectName("SectionTitle");
        title->setAlignment(Qt::AlignCenter);

        auto* sub = new QLabel("Add or activate dishes in Menu Management to display them here.", emptyCard);
        sub->setObjectName("PageSubtitle");
        sub->setAlignment(Qt::AlignCenter);
        sub->setWordWrap(true);

        lay->addStretch();
        lay->addWidget(title);
        lay->addWidget(sub);
        lay->addStretch();

        m_menuGridLayout->addWidget(emptyCard, 0, 0);
        m_menuGridLayout->setColumnStretch(0, 1);
        m_menuGridLayout->setRowStretch(0, 1);
        return;
    }

    const int columns = 2;
    for (int i = 0; i < m_availableMenu.size(); ++i) {
        const int row = i / columns;
        const int col = i % columns;
        const MenuItem dish = m_availableMenu[i];

        auto* card = new PosDishCard(
            dish,
            [this, dish]() {
                addMenuItemToCart(dish, m_qtySpin->value());
                m_qtySpin->setValue(1);
            },
            m_menuGridContainer
        );
        m_menuGridLayout->addWidget(card, row, col);
    }

    for (int c = 0; c < columns; ++c) {
        m_menuGridLayout->setColumnStretch(c, 1);
    }
    const int lastRow = (m_availableMenu.size() - 1) / columns + 1;
    m_menuGridLayout->setRowStretch(lastRow, 1);
}

void BillingWidget::addMenuItemToCart(const MenuItem& selected, int qty) {
    if (qty <= 0) return;

    for (auto& existing : m_currentCart) {
        if (existing.menuItemId == selected.id) {
            existing.quantity += qty;
            existing.unitPrice = selected.price;
            existing.recalculate();
            rebuildCartTable();
            return;
        }
    }

    SaleLineItem line;
    line.menuItemId = selected.id;
    line.itemName = selected.name;
    line.quantity = qty;
    line.unitPrice = selected.price;
    line.recalculate();

    m_currentCart.append(line);
    rebuildCartTable();
}

void BillingWidget::handleRemoveFromCart() {
    const int row = m_cartTable->currentRow();
    if (row >= 0 && row < m_currentCart.size()) {
        m_currentCart.removeAt(row);
        rebuildCartTable();
    }
}

void BillingWidget::rebuildCartTable() {
    QHash<int, QString> imageLookup;
    for (const auto& m : m_availableMenu) {
        imageLookup.insert(m.id, m.imagePath);
    }

    m_cartTable->setRowCount(m_currentCart.size());
    double grandTotal = 0.0;
    for (int i = 0; i < m_currentCart.size(); ++i) {
        auto* nameItem = new QTableWidgetItem(
            createBillingDishIcon(imageLookup.value(m_currentCart[i].menuItemId), 44),
            m_currentCart[i].itemName
        );

        auto* qtyItem = new QTableWidgetItem(QString::number(m_currentCart[i].quantity));
        qtyItem->setTextAlignment(Qt::AlignCenter);

        auto* unitItem = new QTableWidgetItem(QString::number(m_currentCart[i].unitPrice, 'f', 2));
        unitItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        auto* lineItem = new QTableWidgetItem(QString::number(m_currentCart[i].lineTotal, 'f', 2));
        lineItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        m_cartTable->setItem(i, 0, nameItem);
        m_cartTable->setItem(i, 1, qtyItem);
        m_cartTable->setItem(i, 2, unitItem);
        m_cartTable->setItem(i, 3, lineItem);
        grandTotal += m_currentCart[i].lineTotal;
    }

    if (auto* emptyOverlay = findChild<QWidget*>("CartEmptyOverlay")) {
        const bool hasItems = !m_currentCart.isEmpty();
        m_cartTable->setVisible(hasItems);
        emptyOverlay->setVisible(!hasItems);
    }

    m_totalLabel->setText(QString("Total: Rs. %1").arg(QString::number(grandTotal, 'f', 2)));
}

void BillingWidget::handlePlaceOrder() {
    if (m_currentCart.isEmpty()) {
        QMessageBox::warning(this, "Empty Order", "Tap at least one dish card before placing an order.");
        return;
    }

    SaleRecord record;
    record.cashierName = m_cashierName;
    record.customerName = m_buyerEdit->text().trimmed().isEmpty()
        ? QStringLiteral("Walk-in Guest")
        : m_buyerEdit->text().trimmed();
    record.tableNumber = m_tableCombo->currentText().trimmed().isEmpty()
        ? QStringLiteral("Takeaway")
        : m_tableCombo->currentText().trimmed();
    record.status = QStringLiteral("Placed");
    record.items = m_currentCart;
    record.recalculateTotal();

    QString errorOut;
    if (DatabaseManager::instance().recordSale(record, errorOut)) {
        m_currentCart.clear();
        m_buyerEdit->clear();
        rebuildCartTable();
        refreshActiveOrdersTable();
    }
    else {
        QMessageBox::critical(
            this,
            "Order Error",
            errorOut.isEmpty() ? "Failed to place order." : errorOut
        );
        refreshMenuCache();
    }
}

void BillingWidget::refreshActiveOrdersTable() {
    int prevOrderId = -1;
    const int prevRow = m_activeOrdersTable->currentRow();
    if (prevRow >= 0 && prevRow < m_activeOrders.size()) {
        prevOrderId = m_activeOrders[prevRow].id;
    }

    m_activeOrders = DatabaseManager::instance().getActiveOrders();
    m_activeOrdersTable->setRowCount(m_activeOrders.size());

    int rowToSelect = 0;

    for (int i = 0; i < m_activeOrders.size(); ++i) {
        const auto& ord = m_activeOrders[i];
        if (ord.id == prevOrderId) {
            rowToSelect = i;
        }

        QStringList itemSummaries;
        for (const auto& line : ord.items) {
            itemSummaries << QString("%1x %2").arg(line.quantity).arg(line.itemName);
        }
        const QString timeOnly = ord.timestamp.section(' ', 1, 1);
        const QString desc = QString("%1  (%2)").arg(itemSummaries.join(", "), timeOnly);

        auto* idItem = new QTableWidgetItem(QString("#%1").arg(ord.id));
        auto* tblItem = new QTableWidgetItem(ord.tableNumber);
        auto* buyerItem = new QTableWidgetItem(ord.customerName);
        auto* descItem = new QTableWidgetItem(desc);
        descItem->setToolTip(desc);

        auto* totItem = new QTableWidgetItem(QString::number(ord.totalAmount, 'f', 2));
        totItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        auto* stItem = new QTableWidgetItem(ord.status);
        stItem->setTextAlignment(Qt::AlignCenter);
        if (ord.status == "Placed") {
            stItem->setForeground(QBrush(QColor("#d97706")));
        }
        else if (ord.status == "Cooking") {
            stItem->setForeground(QBrush(QColor("#2563eb")));
        }
        else {
            stItem->setForeground(QBrush(QColor("#0f766e")));
        }

        m_activeOrdersTable->setItem(i, 0, idItem);
        m_activeOrdersTable->setItem(i, 1, tblItem);
        m_activeOrdersTable->setItem(i, 2, buyerItem);
        m_activeOrdersTable->setItem(i, 3, descItem);
        m_activeOrdersTable->setItem(i, 4, totItem);
        m_activeOrdersTable->setItem(i, 5, stItem);
    }

    if (!m_activeOrders.isEmpty()) {
        m_activeOrdersTable->selectRow(rowToSelect);
        const QString st = m_activeOrders[rowToSelect].status;
        if (st == "Placed") m_advanceStatusBtn->setText("Mark Cooking");
        else if (st == "Cooking") m_advanceStatusBtn->setText("Mark Served");
        else m_advanceStatusBtn->setText("Cash Received");
    }
    else {
        m_advanceStatusBtn->setText("Advance Status");
    }
}

void BillingWidget::handleAdvanceOrderStatus() {
    if (m_activeOrders.isEmpty()) {
        QMessageBox::information(this, "No Active Orders", "There are no active orders in the queue.");
        return;
    }

    int row = m_activeOrdersTable->currentRow();
    if (row < 0 || row >= m_activeOrders.size()) {
        row = 0;
        m_activeOrdersTable->selectRow(0);
    }

    const SaleRecord ord = m_activeOrders[row];
    QString nextStatus;
    if (ord.status == "Placed") nextStatus = "Cooking";
    else if (ord.status == "Cooking") nextStatus = "Served";
    else nextStatus = "Cash Received";

    QString errorOut;
    if (DatabaseManager::instance().updateOrderStatus(ord.id, nextStatus, m_cashierName, errorOut)) {
        if (nextStatus == "Cash Received") {
            QMessageBox::information(
                this,
                "Cash Received & Archived",
                QString("Order #%1 (%2 - %3) marked Cash Received by %4 and moved to Sales History.")
                .arg(ord.id)
                .arg(ord.customerName, ord.tableNumber, m_cashierName)
            );
        }
        refreshActiveOrdersTable();
    }
    else {
        QMessageBox::critical(this, "Status Update Error", errorOut);
    }
}

void BillingWidget::printReceiptDocument(const SaleRecord& sale) {
    SaleRecord fullSale = sale;
    if (fullSale.items.isEmpty() && fullSale.id > 0) {
        fullSale.items = DatabaseManager::instance().getSaleItems(fullSale.id);
    }

    QPrinter printer(QPrinter::HighResolution);
    QPrintDialog printDlg(&printer, this);
    printDlg.setWindowTitle(QString("Print Receipt - Order #%1").arg(fullSale.id));
    if (printDlg.exec() != QDialog::Accepted) {
        return;
    }

    QString rowsHtml;
    for (const auto& line : fullSale.items) {
        rowsHtml += QString(
            "<tr>"
            "<td style='padding:6px 4px; border-bottom:1px solid #e2e8f0;'>%1</td>"
            "<td style='padding:6px 4px; text-align:center; border-bottom:1px solid #e2e8f0;'>%2</td>"
            "<td style='padding:6px 4px; text-align:right; border-bottom:1px solid #e2e8f0;'>%3</td>"
            "<td style='padding:6px 4px; text-align:right; border-bottom:1px solid #e2e8f0;'>%4</td>"
            "</tr>"
        ).arg(
            line.itemName.toHtmlEscaped(),
            QString::number(line.quantity),
            QString::number(line.unitPrice, 'f', 2),
            QString::number(line.lineTotal, 'f', 2)
        );
    }

    const QString html = QString(
        "<div style='font-family: \"Segoe UI\", Arial, sans-serif; color:#0f172a; max-width:520px; margin:auto;'>"
        "  <h2 style='text-align:center; margin-bottom:2px;'>ROMS RESTAURANT</h2>"
        "  <p style='text-align:center; color:#64748b; margin-top:0;'>Official Customer Order &amp; Cash Receipt</p>"
        "  <hr style='border:1px solid #cbd5e1;'/>"
        "  <table style='width:100%%; font-size:12px; margin-bottom:10px;'>"
        "    <tr><td><b>Receipt / Order #:</b> #%1</td><td style='text-align:right;'><b>Date:</b> %2</td></tr>"
        "    <tr><td><b>Buyer Name:</b> %3</td><td style='text-align:right;'><b>Table:</b> %4</td></tr>"
        "    <tr><td><b>Handled By:</b> %5</td><td style='text-align:right;'><b>Status:</b> %6</td></tr>"
        "  </table>"
        "  <table style='width:100%%; border-collapse:collapse; font-size:12px;'>"
        "    <thead>"
        "      <tr style='background-color:#f1f5f9;'>"
        "        <th style='padding:7px 4px; text-align:left;'>Item</th>"
        "        <th style='padding:7px 4px; text-align:center;'>Qty</th>"
        "        <th style='padding:7px 4px; text-align:right;'>Price</th>"
        "        <th style='padding:7px 4px; text-align:right;'>Total</th>"
        "      </tr>"
        "    </thead>"
        "    <tbody>%7</tbody>"
        "  </table>"
        "  <h3 style='text-align:right; margin-top:14px;'>Grand Total: Rs. %8</h3>"
        "  <hr style='border:1px dashed #cbd5e1;'/>"
        "  <p style='text-align:center; font-size:11px; color:#64748b;'>Thank you for dining with us!</p>"
        "</div>"
    ).arg(
        QString::number(fullSale.id),
        fullSale.timestamp.toHtmlEscaped(),
        fullSale.customerName.toHtmlEscaped(),
        fullSale.tableNumber.toHtmlEscaped(),
        fullSale.cashierName.toHtmlEscaped(),
        fullSale.status.toHtmlEscaped(),
        rowsHtml,
        QString::number(fullSale.totalAmount, 'f', 2)
    );

    QTextDocument doc;
    doc.setHtml(html);
    doc.print(&printer);
}

void BillingWidget::handlePrintSelectedActiveOrder() {
    const int row = m_activeOrdersTable->currentRow();
    if (row < 0 || row >= m_activeOrders.size()) {
        QMessageBox::warning(this, "Selection Required", "Select an active order first to print its bill.");
        return;
    }
    printReceiptDocument(m_activeOrders[row]);
}

void BillingWidget::handleViewHistory() {
    QDialog dlg(this);
    dlg.setWindowTitle("Completed Sales History (Cash Received)");
    dlg.resize(860, 560);

    auto* layout = new QVBoxLayout(&dlg);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(12);

    auto* topRow = new QHBoxLayout();
    auto* hintLbl = new QLabel("Select a completed sale to inspect its receipt or print a copy:", &dlg);
    hintLbl->setObjectName("SectionTitle");

    auto* printHistBtn = new QPushButton("Print Selected Bill", &dlg);
    printHistBtn->setObjectName("PrimaryBtn");
    printHistBtn->setCursor(Qt::PointingHandCursor);

    topRow->addWidget(hintLbl);
    topRow->addStretch();
    topRow->addWidget(printHistBtn);

    QPushButton* clearHistBtn = nullptr;
    if (m_isAdmin) {
        clearHistBtn = new QPushButton("Clear Sales History", &dlg);
        clearHistBtn->setObjectName("DangerBtn");
        clearHistBtn->setCursor(Qt::PointingHandCursor);
        topRow->addWidget(clearHistBtn);
    }
    layout->addLayout(topRow);

    auto* splitter = new QSplitter(Qt::Vertical, &dlg);

    auto* salesTable = new QTableWidget(0, 6, &dlg);
    salesTable->setHorizontalHeaderLabels({
        "Sale ID", "Completed At", "Buyer", "Table", "Cash Received By", "Total"
        });
    salesTable->verticalHeader()->setVisible(false);
    salesTable->setAlternatingRowColors(true);
    salesTable->setShowGrid(false);
    salesTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    salesTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    salesTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    salesTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    salesTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    salesTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    salesTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    salesTable->setSelectionMode(QAbstractItemView::SingleSelection);
    salesTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto* itemsTable = new QTableWidget(0, 4, &dlg);
    itemsTable->setHorizontalHeaderLabels({ "Item", "Qty", "Unit Price", "Line Total" });
    itemsTable->verticalHeader()->setVisible(false);
    itemsTable->setAlternatingRowColors(true);
    itemsTable->setShowGrid(false);
    itemsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    itemsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    itemsTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    itemsTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    itemsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    itemsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    itemsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    QList<SaleRecord> sales = DatabaseManager::instance().getCompletedSales();
    auto populateHistory = [&]() {
        sales = DatabaseManager::instance().getCompletedSales();
        salesTable->setRowCount(sales.size());
        for (int i = 0; i < sales.size(); ++i) {
            auto* idItem = new QTableWidgetItem(QString("#%1").arg(sales[i].id));
            auto* totalItem = new QTableWidgetItem(QString::number(sales[i].totalAmount, 'f', 2));
            totalItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

            salesTable->setItem(i, 0, idItem);
            salesTable->setItem(i, 1, new QTableWidgetItem(sales[i].timestamp));
            salesTable->setItem(i, 2, new QTableWidgetItem(sales[i].customerName));
            salesTable->setItem(i, 3, new QTableWidgetItem(sales[i].tableNumber));
            salesTable->setItem(i, 4, new QTableWidgetItem(sales[i].cashierName));
            salesTable->setItem(i, 5, totalItem);
        }
        itemsTable->setRowCount(0);
        if (!sales.isEmpty()) {
            salesTable->selectRow(0);
        }
        };

    connect(salesTable, &QTableWidget::itemSelectionChanged, [&]() {
        const int row = salesTable->currentRow();
        if (row < 0 || row >= sales.size()) {
            itemsTable->setRowCount(0);
            return;
        }
        const auto lineItems = DatabaseManager::instance().getSaleItems(sales[row].id);
        itemsTable->setRowCount(lineItems.size());
        for (int j = 0; j < lineItems.size(); ++j) {
            auto* qtyItem = new QTableWidgetItem(QString::number(lineItems[j].quantity));
            qtyItem->setTextAlignment(Qt::AlignCenter);
            auto* upItem = new QTableWidgetItem(QString::number(lineItems[j].unitPrice, 'f', 2));
            upItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            auto* ltItem = new QTableWidgetItem(QString::number(lineItems[j].lineTotal, 'f', 2));
            ltItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

            itemsTable->setItem(j, 0, new QTableWidgetItem(lineItems[j].itemName));
            itemsTable->setItem(j, 1, qtyItem);
            itemsTable->setItem(j, 2, upItem);
            itemsTable->setItem(j, 3, ltItem);
        }
        });

    connect(printHistBtn, &QPushButton::clicked, [&]() {
        const int row = salesTable->currentRow();
        if (row < 0 || row >= sales.size()) {
            QMessageBox::warning(&dlg, "Selection Required", "Select a completed sale row first.");
            return;
        }
        printReceiptDocument(sales[row]);
        });

    if (clearHistBtn) {
        connect(clearHistBtn, &QPushButton::clicked, [&]() {
            QDialog authDlg(&dlg);
            authDlg.setWindowTitle("Authorize Sales History Cleanup");
            authDlg.setFixedWidth(400);

            auto* aLay = new QVBoxLayout(&authDlg);
            aLay->setContentsMargins(20, 20, 20, 20);
            aLay->setSpacing(10);

            auto* aInfo = new QLabel(
                "Enter Admin credentials to permanently clear all completed sales history:",
                &authDlg
            );
            aInfo->setWordWrap(true);

            auto* uEdit = new QLineEdit(&authDlg);
            uEdit->setPlaceholderText("Admin Username");

            auto* pEdit = new QLineEdit(&authDlg);
            pEdit->setEchoMode(QLineEdit::Password);
            pEdit->setPlaceholderText("Admin Password");

            auto* bRow = new QHBoxLayout();
            auto* cBtn = new QPushButton("Cancel", &authDlg);
            cBtn->setAutoDefault(false);
            auto* okBtn = new QPushButton("Clear History", &authDlg);
            okBtn->setObjectName("DangerBtn");
            okBtn->setAutoDefault(false);
            bRow->addStretch();
            bRow->addWidget(cBtn);
            bRow->addWidget(okBtn);

            aLay->addWidget(aInfo);
            aLay->addWidget(uEdit);
            aLay->addWidget(pEdit);
            aLay->addLayout(bRow);

            connect(cBtn, &QPushButton::clicked, &authDlg, &QDialog::reject);
            connect(uEdit, &QLineEdit::returnPressed, &authDlg, [&]() { pEdit->setFocus(); });
            connect(okBtn, &QPushButton::clicked, &authDlg, [&]() {
                QString err;
                if (DatabaseManager::instance().clearSalesHistory(uEdit->text(), pEdit->text(), err)) {
                    authDlg.accept();
                }
                else {
                    QMessageBox::warning(&authDlg, "Authorization Failed", err);
                }
                });

            if (authDlg.exec() == QDialog::Accepted) {
                populateHistory();
                QMessageBox::information(&dlg, "History Cleared", "All completed sales records have been deleted.");
            }
            });
    }

    splitter->addWidget(salesTable);
    splitter->addWidget(itemsTable);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);

    layout->addWidget(splitter);
    populateHistory();

    dlg.exec();
}