#pragma once

#include <QString>
#include <QIcon>
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>

namespace AppTheme {

    inline QPixmap createLogoPixmap(int size = 64) {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);

        QPainter p(&pixmap);
        p.setRenderHint(QPainter::Antialiasing, true);

        const qreal s = static_cast<qreal>(size);
        const qreal pad = s * 0.06;
        const qreal radius = s * 0.24;

        QLinearGradient grad(0, 0, s, s);
        grad.setColorAt(0.0, QColor("#0f172a"));
        grad.setColorAt(0.55, QColor("#1e293b"));
        grad.setColorAt(1.0, QColor("#0d9488"));

        p.setPen(Qt::NoPen);
        p.setBrush(grad);
        p.drawRoundedRect(QRectF(pad, pad, s - 2 * pad, s - 2 * pad), radius, radius);

        p.setPen(QPen(QColor(255, 255, 255, 45), s * 0.025));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(QRectF(pad + s * 0.02, pad + s * 0.02,
            s - 2 * pad - s * 0.04, s - 2 * pad - s * 0.04),
            radius * 0.9, radius * 0.9);

        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#f8fafc"));

        const qreal cx = s * 0.50;
        p.drawEllipse(QPointF(cx, s * 0.27), s * 0.045, s * 0.045);

        QPainterPath dome;
        const QRectF domeRect(s * 0.24, s * 0.30, s * 0.52, s * 0.44);
        dome.moveTo(s * 0.24, s * 0.52);
        dome.arcTo(domeRect, 0, 180);
        dome.closeSubpath();
        p.drawPath(dome);

        p.setBrush(QColor("#2dd4bf"));
        p.drawRoundedRect(QRectF(s * 0.20, s * 0.56, s * 0.60, s * 0.065), s * 0.03, s * 0.03);

        QPen chartPen(QColor("#94a3b8"), s * 0.038, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p.setPen(chartPen);
        QPainterPath pulse;
        pulse.moveTo(s * 0.26, s * 0.73);
        pulse.lineTo(s * 0.39, s * 0.73);
        pulse.lineTo(s * 0.46, s * 0.67);
        pulse.lineTo(s * 0.54, s * 0.77);
        pulse.lineTo(s * 0.61, s * 0.71);
        pulse.lineTo(s * 0.74, s * 0.71);
        p.drawPath(pulse);

        return pixmap;
    }

    inline QIcon createAppIcon() {
        QIcon icon;
        icon.addPixmap(createLogoPixmap(16));
        icon.addPixmap(createLogoPixmap(32));
        icon.addPixmap(createLogoPixmap(48));
        icon.addPixmap(createLogoPixmap(64));
        icon.addPixmap(createLogoPixmap(128));
        return icon;
    }

    inline QString appStyleSheet() {
        return QStringLiteral(R"(
        QWidget {
            font-family: "Segoe UI", "Inter", "Roboto", sans-serif;
            font-size: 13px;
            color: #1e293b;
        }
        QMainWindow, QDialog { background-color: #f1f5f9; }
        QLabel { background: transparent; }

        QFrame#SidebarFrame {
            background-color: #0f172a;
            border-right: 1px solid #1e293b;
        }
        QLabel#BrandTitle {
            color: #f8fafc;
            font-size: 17px;
            font-weight: 700;
            letter-spacing: 0.5px;
        }
        QLabel#BrandSubtitle { color: #94a3b8; font-size: 11px; }

        QFrame#UserCard {
            background-color: #1e293b;
            border: 1px solid #334155;
            border-radius: 10px;
        }
        QLabel#UserNameLabel { color: #f8fafc; font-size: 13px; font-weight: 600; }
        QLabel#UserRoleBadge {
            background-color: #0d9488;
            color: #ffffff;
            font-size: 11px;
            font-weight: 600;
            padding: 2px 8px;
            border-radius: 9px;
        }

        QListWidget#NavList {
            background-color: transparent;
            border: none;
            outline: none;
            padding: 4px 0px;
        }
        QListWidget#NavList::item {
            color: #cbd5e1;
            padding: 11px 14px;
            margin: 3px 0px;
            border-radius: 8px;
            font-weight: 500;
        }
        QListWidget#NavList::item:hover { background-color: #1e293b; color: #ffffff; }
        QListWidget#NavList::item:selected {
            background-color: #0d9488;
            color: #ffffff;
            font-weight: 600;
        }
        QListWidget#NavList::item:disabled { color: #475569; background-color: transparent; }

        QFrame#CardFrame, QGroupBox {
            background-color: #ffffff;
            border: 1px solid #e2e8f0;
            border-radius: 12px;
        }
        QGroupBox {
            margin-top: 12px;
            padding: 16px 14px 14px 14px;
            font-weight: 600;
            color: #334155;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            left: 14px;
            padding: 0 6px;
            background-color: #ffffff;
            color: #475569;
            font-size: 12px;
            font-weight: 600;
        }

        QLabel#PageTitle { font-size: 21px; font-weight: 700; color: #0f172a; }
        QLabel#PageSubtitle { font-size: 12px; color: #64748b; }
        QLabel#SectionTitle { font-size: 14px; font-weight: 700; color: #1e293b; }
        QLabel#KpiTitle { font-size: 12px; font-weight: 600; color: #64748b; }
        QLabel#KpiValue { font-size: 24px; font-weight: 700; color: #0f172a; }

        QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox {
            background-color: #ffffff;
            border: 1px solid #cbd5e1;
            border-radius: 8px;
            padding: 7px 10px;
            min-height: 20px;
            color: #0f172a;
            selection-background-color: #0d9488;
            selection-color: #ffffff;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus {
            border: 1.5px solid #0d9488;
        }
        QLineEdit:disabled, QComboBox:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled {
            background-color: #f8fafc;
            color: #94a3b8;
        }
        QComboBox::drop-down { border: none; width: 24px; }
        QComboBox QAbstractItemView {
            background-color: #ffffff;
            border: 1px solid #cbd5e1;
            border-radius: 6px;
            selection-background-color: #0d9488;
            selection-color: #ffffff;
            outline: none;
        }

        QCheckBox { spacing: 8px; color: #334155; font-weight: 500; }
        QCheckBox::indicator {
            width: 17px;
            height: 17px;
            border-radius: 5px;
            border: 1.5px solid #94a3b8;
            background-color: #ffffff;
        }
        QCheckBox::indicator:checked { background-color: #0d9488; border-color: #0d9488; }

        QPushButton {
            background-color: #ffffff;
            color: #1e293b;
            border: 1px solid #cbd5e1;
            border-radius: 8px;
            padding: 7px 14px;
            font-weight: 600;
            min-height: 20px;
        }
        QPushButton:hover { background-color: #f8fafc; border-color: #94a3b8; }
        QPushButton:pressed { background-color: #e2e8f0; }
        QPushButton:disabled { background-color: #f1f5f9; color: #94a3b8; border-color: #e2e8f0; }

        QPushButton#PrimaryBtn {
            background-color: #0d9488;
            color: #ffffff;
            border: 1px solid #0d9488;
        }
        QPushButton#PrimaryBtn:hover { background-color: #0f766e; border-color: #0f766e; }
        QPushButton#PrimaryBtn:pressed { background-color: #115e59; }

        QPushButton#DangerBtn {
            background-color: #fef2f2;
            color: #b91c1c;
            border: 1px solid #fecaca;
        }
        QPushButton#DangerBtn:hover { background-color: #fee2e2; border-color: #fca5a5; }

        QPushButton#SidebarLogoutBtn {
            background-color: #1e293b;
            color: #f87171;
            border: 1px solid #334155;
            border-radius: 8px;
            padding: 9px 14px;
            font-weight: 600;
        }
        QPushButton#SidebarLogoutBtn:hover {
            background-color: #7f1d1d;
            color: #ffffff;
            border-color: #991b1b;
        }

        QTableWidget {
            background-color: #ffffff;
            alternate-background-color: #f8fafc;
            border: 1px solid #e2e8f0;
            border-radius: 10px;
            gridline-color: #f1f5f9;
            selection-background-color: #ccfbf1;
            selection-color: #0f172a;
            outline: none;
        }
        QTableWidget::item { padding: 6px 10px; border-bottom: 1px solid #f1f5f9; }
        QTableWidget::item:selected { background-color: #ccfbf1; color: #0f172a; }

        QHeaderView::section {
            background-color: #f8fafc;
            color: #475569;
            font-weight: 700;
            font-size: 12px;
            padding: 9px 10px;
            border: none;
            border-bottom: 2px solid #e2e8f0;
        }

        QScrollBar:vertical { background: transparent; width: 8px; margin: 2px; }
        QScrollBar::handle:vertical { background: #cbd5e1; border-radius: 4px; min-height: 24px; }
        QScrollBar::handle:vertical:hover { background: #94a3b8; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }
    )");
    }

} // namespace AppTheme