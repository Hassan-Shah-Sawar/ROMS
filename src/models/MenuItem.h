#pragma once

#include <QString>
#include <QtGlobal>

struct MenuItem {
    int id = 0;
    QString name;
    QString category;
    double price = 0.0;
    bool isAvailable = true;
    QString imagePath; // Relative path e.g. "resources/menu_images/dish_123.png"

    bool isValid() const {
        return !name.trimmed().isEmpty() &&
            !category.trimmed().isEmpty() &&
            price >= 0.0;
    }

    bool operator==(const MenuItem& other) const {
        return id == other.id &&
            name == other.name &&
            category == other.category &&
            qFuzzyCompare(price + 1.0, other.price + 1.0) &&
            isAvailable == other.isAvailable &&
            imagePath == other.imagePath;
    }
};