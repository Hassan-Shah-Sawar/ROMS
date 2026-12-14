#pragma once

#include <QWidget>
#include <QScrollArea>
#include <QGridLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QLabel>
#include <QList>
#include "models/Employee.h"

class EmployeeWidget : public QWidget {
    Q_OBJECT
public:
    explicit EmployeeWidget(bool canEdit, QWidget* parent = nullptr);
    void refreshTable();

private slots:
    void handleChooseImage();
    void handleAddEmployee();
    void handleUpdateEmployee();
    void handleDeleteEmployee();
    void applyRolePreset(const QString& roleText);

private:
    void selectEmployee(int index);
    void rebuildCardGrid();
    void updateImagePreview(const QString& relativeOrFullPath);
    QString saveImageToResources(const QString& sourceFilePath);
    QString collectPermissionsString() const;
    void setPermissionCheckboxes(const QString& permCsv);

    bool m_canEdit;
    int m_selectedId = -1;
    int m_selectedIndex = -1;
    QString m_pendingImagePath;
    QList<Employee> m_cachedEmployees;

    QScrollArea* m_scrollArea;
    QWidget* m_gridContainer;
    QGridLayout* m_gridLayout;

    QLabel* m_imagePreviewLabel;
    QLineEdit* m_nameEdit;
    QComboBox* m_roleCombo;
    QLineEdit* m_phoneEdit;
    QCheckBox* m_activeCheck;

    // Software Login & Granular Access Checkboxes
    QLineEdit* m_usernameEdit;
    QLineEdit* m_passwordEdit;
    QCheckBox* m_permDashboard;
    QCheckBox* m_permBilling;
    QCheckBox* m_permMenu;
    QCheckBox* m_permInventory;
    QCheckBox* m_permEmployees;
};