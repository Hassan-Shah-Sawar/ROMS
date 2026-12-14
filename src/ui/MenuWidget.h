#pragma once

#include <QWidget>
#include <QScrollArea>
#include <QGridLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QLabel>
#include <QList>
#include "models/MenuItem.h"

class MenuWidget : public QWidget {
    Q_OBJECT
public:
    explicit MenuWidget(bool canEdit, QWidget* parent = nullptr);
    void refreshTable();

private slots:
    void handleChooseImage();
    void handleAddItem();
    void handleUpdateItem();
    void handleToggleActive();
    void handleDeleteItem();

private:
    void selectMenuItem(int index);
    void rebuildCardGrid();
    void updateImagePreview(const QString& relativeOrFullPath);
    QString saveImageToResources(const QString& sourceFilePath);

    bool m_canEdit;
    int m_selectedId = -1;
    int m_selectedIndex = -1;
    QString m_pendingImagePath;
    QList<MenuItem> m_cachedItems;

    QScrollArea* m_scrollArea;
    QWidget* m_gridContainer;
    QGridLayout* m_gridLayout;

    QLineEdit* m_nameEdit;
    QComboBox* m_categoryCombo;
    QDoubleSpinBox* m_priceSpin;
    QCheckBox* m_availableCheck;
    QLabel* m_imagePreviewLabel;
};