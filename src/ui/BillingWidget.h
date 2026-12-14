#pragma once

#include <QWidget>
#include <QScrollArea>
#include <QGridLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QTableWidget>
#include <QLabel>
#include <QPushButton>
#include <QList>
#include "models/MenuItem.h"
#include "models/SaleRecord.h"

class BillingWidget : public QWidget {
    Q_OBJECT
public:
    explicit BillingWidget(const QString& cashierName, bool isAdmin, QWidget* parent = nullptr);
    void refreshMenuCache();

private slots:
    void handleRemoveFromCart();
    void handlePlaceOrder();
    void handleAdvanceOrderStatus();
    void handlePrintSelectedActiveOrder();
    void handleViewHistory();

private:
    void addMenuItemToCart(const MenuItem& selected, int qty);
    void rebuildMenuGrid();
    void rebuildCartTable();
    void refreshActiveOrdersTable();
    void printReceiptDocument(const SaleRecord& sale);

    QString m_cashierName;
    bool m_isAdmin;
    QList<MenuItem> m_availableMenu;
    QList<SaleLineItem> m_currentCart;
    QList<SaleRecord> m_activeOrders;

    QSpinBox* m_qtySpin;
    QScrollArea* m_menuScroll;
    QWidget* m_menuGridContainer;
    QGridLayout* m_menuGridLayout;

    QLineEdit* m_buyerEdit;
    QComboBox* m_tableCombo;
    QTableWidget* m_cartTable;
    QLabel* m_totalLabel;

    QTableWidget* m_activeOrdersTable;
    QPushButton* m_advanceStatusBtn;
    QPushButton* m_printOrderBtn;
};