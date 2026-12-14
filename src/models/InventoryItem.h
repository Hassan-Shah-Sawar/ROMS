#pragma once

#include <QString>

struct InventoryItem {
    int id = 0;
    QString name;
    QString unit;        // e.g., "kg", "liters", "pcs"
    double quantity = 0.0;
    double minThreshold = 0.0;
    QString imagePath;   // Relative path e.g. "resources/inventory_images/ing_123.png"

    bool isLowStock() const {
        return quantity <= minThreshold;
    }

    bool isValid() const {
        return !name.trimmed().isEmpty() &&
            !unit.trimmed().isEmpty() &&
            quantity >= 0.0 &&
            minThreshold >= 0.0;
    }
};