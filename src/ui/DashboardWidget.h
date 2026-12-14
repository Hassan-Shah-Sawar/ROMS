#pragma once

#include <QWidget>
#include <QLabel>
#include <QTableWidget>

class DashboardWidget : public QWidget {
    Q_OBJECT
public:
    explicit DashboardWidget(QWidget* parent = nullptr);
    void refreshData();

private:
    QLabel* m_todayRevenueLabel;
    QLabel* m_totalOrdersLabel;
    QLabel* m_activeStaffLabel;
    QLabel* m_lowStockCountLabel;

    QTableWidget* m_recentSalesTable;
    QTableWidget* m_lowStockTable;
};