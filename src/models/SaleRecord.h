#pragma once

#include <QString>
#include <QList>

struct SaleLineItem {
    int menuItemId = 0;
    QString itemName;
    int quantity = 1;
    double unitPrice = 0.0;
    double lineTotal = 0.0;

    void recalculate() {
        lineTotal = quantity * unitPrice;
    }
};

struct SaleRecord {
    int id = 0;
    QString timestamp;
    QString cashierName;
    QString customerName; // Buyer name
    QString tableNumber;  // e.g., "Table 4" or "Takeaway"
    QString status = "Placed"; // "Placed", "Cooking", "Served", "Cash Received"
    double totalAmount = 0.0;
    QList<SaleLineItem> items;

    bool isCompletedSale() const {
        return status.compare("Cash Received", Qt::CaseInsensitive) == 0;
    }

    void recalculateTotal() {
        totalAmount = 0.0;
        for (auto& item : items) {
            item.recalculate();
            totalAmount += item.lineTotal;
        }
    }
};