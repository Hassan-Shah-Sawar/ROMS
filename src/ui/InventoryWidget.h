#pragma once

#include <QWidget>
#include <QScrollArea>
#include <QGridLayout>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QList>
#include "models/InventoryItem.h"

class InventoryWidget : public QWidget {
    Q_OBJECT
public:
    explicit InventoryWidget(bool canEdit, QWidget* parent = nullptr);
    void refreshTable();

private slots:
    void handleChooseImage();
    void handleAddIngredient();
    void handleUpdateIngredient();
    void handleDeleteIngredient();
    void handleAdjustQuantity();

private:
    void selectInventoryItem(int index);
    void rebuildCardGrid();
    void updateImagePreview(const QString& relativeOrFullPath);
    QString saveImageToResources(const QString& sourceFilePath);

    bool m_canEdit;
    int m_selectedId = -1;
    int m_selectedIndex = -1;
    QString m_pendingImagePath;
    QList<InventoryItem> m_cachedItems;

    QScrollArea* m_scrollArea;
    QWidget* m_gridContainer;
    QGridLayout* m_gridLayout;

    QLineEdit* m_nameEdit;
    QLineEdit* m_unitEdit;
    QDoubleSpinBox* m_initialQtySpin;
    QDoubleSpinBox* m_thresholdSpin;
    QDoubleSpinBox* m_deltaSpin;
    QLabel* m_imagePreviewLabel;
};