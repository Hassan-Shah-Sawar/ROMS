#include "DashboardWidget.h"
#include "database/DatabaseManager.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QHeaderView>
#include <QPushButton>
#include <QColor>
#include <QBrush>
#include <QPainter>
#include <QPainterPath>
#include <algorithm>

namespace {

    enum class EmptyIllustration {
        Receipt,
        ShieldCheck
    };

    QPixmap createEmptyIllustration(EmptyIllustration type, int size = 56) {
        QPixmap pm(size, size);
        pm.fill(Qt::transparent);

        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing, true);

        const qreal s = static_cast<qreal>(size);

        p.setPen(Qt::NoPen);
        p.setBrush(type == EmptyIllustration::Receipt ? QColor("#f1f5f9") : QColor("#ecfdf5"));
        p.drawEllipse(QRectF(2, 2, s - 4, s - 4));

        QPen pen(type == EmptyIllustration::Receipt ? QColor("#64748b") : QColor("#0d9488"),
            2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);

        if (type == EmptyIllustration::Receipt) {
            p.drawRoundedRect(QRectF(s * 0.30, s * 0.22, s * 0.40, s * 0.56), 3, 3);
            p.drawLine(QPointF(s * 0.38, s * 0.38), QPointF(s * 0.62, s * 0.38));
            p.drawLine(QPointF(s * 0.38, s * 0.50), QPointF(s * 0.62, s * 0.50));
            p.drawLine(QPointF(s * 0.38, s * 0.62), QPointF(s * 0.52, s * 0.62));
        }
        else {
            QPainterPath shield;
            shield.moveTo(s * 0.50, s * 0.20);
            shield.lineTo(s * 0.74, s * 0.30);
            shield.lineTo(s * 0.74, s * 0.52);
            shield.quadTo(s * 0.74, s * 0.72, s * 0.50, s * 0.80);
            shield.quadTo(s * 0.26, s * 0.72, s * 0.26, s * 0.52);
            shield.lineTo(s * 0.26, s * 0.30);
            shield.closeSubpath();
            p.drawPath(shield);

            p.drawLine(QPointF(s * 0.39, s * 0.51), QPointF(s * 0.47, s * 0.59));
            p.drawLine(QPointF(s * 0.47, s * 0.59), QPointF(s * 0.62, s * 0.43));
        }

        return pm;
    }

    QWidget* buildEmptyStateBox(EmptyIllustration type, const QString& title, const QString& subtitle, QWidget* parent) {
        auto* box = new QWidget(parent);
        auto* lay = new QVBoxLayout(box);
        lay->setAlignment(Qt::AlignCenter);
        lay->setSpacing(6);

        auto* img = new QLabel(box);
        img->setPixmap(createEmptyIllustration(type, 56));
        img->setAlignment(Qt::AlignCenter);

        auto* t = new QLabel(title, box);
        t->setObjectName("SectionTitle");
        t->setAlignment(Qt::AlignCenter);

        auto* sub = new QLabel(subtitle, box);
        sub->setObjectName("PageSubtitle");
        sub->setAlignment(Qt::AlignCenter);
        sub->setWordWrap(true);

        lay->addStretch();
        lay->addWidget(img);
        lay->addWidget(t);
        lay->addWidget(sub);
        lay->addStretch();
        return box;
    }

} // namespace

DashboardWidget::DashboardWidget(QWidget* parent) : QWidget(parent) {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(24, 22, 24, 22);
    mainLayout->setSpacing(18);

    // Header Row
    auto* headerRow = new QHBoxLayout();
    auto* titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);

    auto* titleLbl = new QLabel("Operations Dashboard", this);
    titleLbl->setObjectName("PageTitle");
    auto* subLbl = new QLabel("Real-time overview of sales, staffing, and inventory alerts", this);
    subLbl->setObjectName("PageSubtitle");

    titleCol->addWidget(titleLbl);
    titleCol->addWidget(subLbl);

    auto* refreshBtn = new QPushButton("Refresh Metrics", this);
    refreshBtn->setObjectName("PrimaryBtn");
    refreshBtn->setCursor(Qt::PointingHandCursor);
    connect(refreshBtn, &QPushButton::clicked, this, &DashboardWidget::refreshData);

    headerRow->addLayout(titleCol);
    headerRow->addStretch();
    headerRow->addWidget(refreshBtn);
    mainLayout->addLayout(headerRow);

    // KPI Cards Row
    auto* kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(14);

    auto createCard = [&](const QString& title, QLabel*& valueLabel) {
        auto* card = new QFrame(this);
        card->setObjectName("CardFrame");
        auto* cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(18, 14, 18, 14);
        cardLayout->setSpacing(6);

        auto* titleWidget = new QLabel(title, card);
        titleWidget->setObjectName("KpiTitle");

        valueLabel = new QLabel("0", card);
        valueLabel->setObjectName("KpiValue");

        cardLayout->addWidget(titleWidget);
        cardLayout->addWidget(valueLabel);
        kpiRow->addWidget(card, 1);
        };

    createCard("Total Revenue", m_todayRevenueLabel);
    createCard("Total Orders", m_totalOrdersLabel);
    createCard("Active Employees", m_activeStaffLabel);
    createCard("Low Stock Alerts", m_lowStockCountLabel);
    mainLayout->addLayout(kpiRow);

    // Tables Split Row
    auto* tablesRow = new QHBoxLayout();
    tablesRow->setSpacing(16);

    // Recent Sales Card
    auto* salesCard = new QFrame(this);
    salesCard->setObjectName("CardFrame");
    auto* salesLayout = new QVBoxLayout(salesCard);
    salesLayout->setContentsMargins(16, 16, 16, 16);
    salesLayout->setSpacing(10);

    auto* salesHeader = new QLabel("Recent Sales", salesCard);
    salesHeader->setObjectName("SectionTitle");
    salesLayout->addWidget(salesHeader);

    m_recentSalesTable = new QTableWidget(0, 5, salesCard);
    m_recentSalesTable->setHorizontalHeaderLabels({ "ID", "Buyer", "Table", "Received By", "Total" });
    m_recentSalesTable->verticalHeader()->setVisible(false);
    m_recentSalesTable->setAlternatingRowColors(true);
    m_recentSalesTable->setShowGrid(false);
    m_recentSalesTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_recentSalesTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_recentSalesTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_recentSalesTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_recentSalesTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_recentSalesTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_recentSalesTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_recentSalesTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto* salesEmpty = buildEmptyStateBox(
        EmptyIllustration::Receipt,
        "No Sales Recorded Yet",
        "Completed orders from Sales & Billing will appear here.",
        salesCard
    );
    salesEmpty->setObjectName("SalesEmptyOverlay");

    salesLayout->addWidget(m_recentSalesTable);
    salesLayout->addWidget(salesEmpty);

    // Low Stock Alerts Card
    auto* stockCard = new QFrame(this);
    stockCard->setObjectName("CardFrame");
    auto* stockLayout = new QVBoxLayout(stockCard);
    stockLayout->setContentsMargins(16, 16, 16, 16);
    stockLayout->setSpacing(10);

    auto* stockHeader = new QLabel("Low Stock Ingredients", stockCard);
    stockHeader->setObjectName("SectionTitle");
    stockLayout->addWidget(stockHeader);

    m_lowStockTable = new QTableWidget(0, 3, stockCard);
    m_lowStockTable->setHorizontalHeaderLabels({ "Ingredient", "Remaining", "Threshold" });
    m_lowStockTable->verticalHeader()->setVisible(false);
    m_lowStockTable->setAlternatingRowColors(true);
    m_lowStockTable->setShowGrid(false);
    m_lowStockTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_lowStockTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_lowStockTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_lowStockTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_lowStockTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_lowStockTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto* stockEmpty = buildEmptyStateBox(
        EmptyIllustration::ShieldCheck,
        "Inventory Healthy",
        "No ingredients are currently below their reorder threshold.",
        stockCard
    );
    stockEmpty->setObjectName("StockEmptyOverlay");

    stockLayout->addWidget(m_lowStockTable);
    stockLayout->addWidget(stockEmpty);

    tablesRow->addWidget(salesCard, 3);
    tablesRow->addWidget(stockCard, 2);
    mainLayout->addLayout(tablesRow, 1);

    refreshData();
}

void DashboardWidget::refreshData() {
    auto& db = DatabaseManager::instance();

    m_todayRevenueLabel->setText(QString::number(db.getTotalRevenue(), 'f', 2));
    m_totalOrdersLabel->setText(QString::number(db.getTotalTransactionCount()));

    int activeCount = 0;
    const auto employees = db.getAllEmployees();
    for (const auto& emp : employees) {
        if (emp.isEmployed()) {
            ++activeCount;
        }
    }
    m_activeStaffLabel->setText(QString::number(activeCount));

    // Populate Recent Sales (up to 10 most recent completed 'Cash Received' orders)
    const auto allSales = db.getCompletedSales();
    const int displayCount = std::min(static_cast<int>(allSales.size()), 10);
    m_recentSalesTable->setRowCount(displayCount);
    for (int i = 0; i < displayCount; ++i) {
        auto* idItem = new QTableWidgetItem(QString("#%1").arg(allSales[i].id));
        auto* totalItem = new QTableWidgetItem(QString::number(allSales[i].totalAmount, 'f', 2));
        totalItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        m_recentSalesTable->setItem(i, 0, idItem);
        m_recentSalesTable->setItem(i, 1, new QTableWidgetItem(allSales[i].customerName));
        m_recentSalesTable->setItem(i, 2, new QTableWidgetItem(allSales[i].tableNumber));
        m_recentSalesTable->setItem(i, 3, new QTableWidgetItem(allSales[i].cashierName));
        m_recentSalesTable->setItem(i, 4, totalItem);
    }

    if (auto* salesEmpty = findChild<QWidget*>("SalesEmptyOverlay")) {
        m_recentSalesTable->setVisible(displayCount > 0);
        salesEmpty->setVisible(displayCount == 0);
    }

    // Populate Low Stock
    const auto lowItems = db.getLowStockItems();
    m_lowStockCountLabel->setText(QString::number(lowItems.size()));
    m_lowStockCountLabel->setStyleSheet(
        lowItems.isEmpty()
        ? "font-size: 24px; font-weight: 700; color: #0d9488;"
        : "font-size: 24px; font-weight: 700; color: #b91c1c;"
    );

    m_lowStockTable->setRowCount(lowItems.size());
    for (int i = 0; i < lowItems.size(); ++i) {
        auto* remainingItem = new QTableWidgetItem(
            QString("%1 %2").arg(QString::number(lowItems[i].quantity, 'f', 2), lowItems[i].unit)
        );
        remainingItem->setForeground(QBrush(QColor("#b91c1c")));
        remainingItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        auto* threshItem = new QTableWidgetItem(
            QString("%1 %2").arg(QString::number(lowItems[i].minThreshold, 'f', 2), lowItems[i].unit)
        );
        threshItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        m_lowStockTable->setItem(i, 0, new QTableWidgetItem(lowItems[i].name));
        m_lowStockTable->setItem(i, 1, remainingItem);
        m_lowStockTable->setItem(i, 2, threshItem);
    }

    if (auto* stockEmpty = findChild<QWidget*>("StockEmptyOverlay")) {
        m_lowStockTable->setVisible(!lowItems.isEmpty());
        stockEmpty->setVisible(lowItems.isEmpty());
    }
}