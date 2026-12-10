#pragma once

#include <QString>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QFrame>
#include <QColor>
#include <QWidget>

namespace POSTheme {

inline QString adjustHex(const QString& hex, int factor) {
    QColor c(hex);
    if (!c.isValid()) return hex;
    return (factor >= 100 ? c.lighter(factor) : c.darker(200 - factor)).name();
}

inline QString buttonStyle(const QString& bgHex,
                           const QString& textHex = "#FFFFFF",
                           const QString& borderHex = "",
                           int padV = 9,
                           int padH = 16,
                           int radius = 6,
                           int fontPx = 13) {
    QColor bg(bgHex);
    QString hoverHex = bg.isValid()
        ? ((bg.lightness() > 220) ? "#F1F5F9" : bg.darker(114).name())
        : bgHex;
    QString pressHex = bg.isValid()
        ? ((bg.lightness() > 220) ? "#E2E8F0" : bg.darker(128).name())
        : bgHex;
    QString borderRule = borderHex.isEmpty()
        ? "border: none;"
        : QString("border: 1px solid %1;").arg(borderHex);

    return QString(
        "QPushButton {"
        "  background-color: %1;"
        "  color: %2;"
        "  %3"
        "  font-weight: 600;"
        "  font-size: %4px;"
        "  padding: %5px %6px;"
        "  border-radius: %7px;"
        "}"
        "QPushButton:hover {"
        "  background-color: %8;"
        "}"
        "QPushButton:pressed {"
        "  background-color: %9;"
        "}"
        "QPushButton:disabled {"
        "  background-color: #CBD5E1;"
        "  color: #64748B;"
        "  border-color: #CBD5E1;"
        "}"
    ).arg(bgHex, textHex, borderRule)
     .arg(fontPx).arg(padV).arg(padH).arg(radius)
     .arg(hoverHex, pressHex);
}

inline QPushButton* makeActionButton(const QString& text,
                                     const QString& bgHex,
                                     QWidget* parent = nullptr,
                                     const QString& textHex = "#FFFFFF",
                                     const QString& borderHex = "") {
    auto* btn = new QPushButton(text, parent);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setStyleSheet(buttonStyle(bgHex, textHex, borderHex));
    return btn;
}

inline QString cardStyle(const QString& bgHex = "#FFFFFF",
                         const QString& borderHex = "#E2E8F0",
                         int radius = 10) {
    return QString(
        ".QFrame {"
        "  background-color: %1;"
        "  border: 1px solid %2;"
        "  border-radius: %3px;"
        "}"
        "QLabel {"
        "  border: none;"
        "  background: transparent;"
        "  padding: 0px;"
        "}"
    ).arg(bgHex, borderHex).arg(radius);
}

inline QString inputStyle() {
    return
        "QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QDateEdit {"
        "  background-color: #FFFFFF !important;"
        "  color: #0F172A !important;"
        "  border: 1px solid #CBD5E1;"
        "  border-radius: 6px;"
        "  padding: 7px 11px;"
        "  font-size: 13px;"
        "}"
        "QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus, QDateEdit:focus {"
        "  border: 1.5px solid #2563EB;"
        "}";
}

inline void styleTable(QTableWidget* table, int rowHeight = 40) {
    if (!table) return;
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->verticalHeader()->hide();
    table->verticalHeader()->setDefaultSectionSize(rowHeight);
    table->horizontalHeader()->setHighlightSections(false);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table->setStyleSheet(
        "QTableWidget {"
        "  background-color: #FFFFFF !important;"
        "  alternate-background-color: #F8FAFC;"
        "  color: #0F172A !important;"
        "  border: 1px solid #E2E8F0;"
        "  border-radius: 8px;"
        "  font-size: 13px;"
        "  outline: none;"
        "}"
        "QTableWidget::item {"
        "  padding: 6px 10px;"
        "  border-bottom: 1px solid #F1F5F9;"
        "}"
        "QTableWidget::item:selected {"
        "  background-color: #DBEAFE;"
        "  color: #1E3A5F;"
        "}"
        "QHeaderView::section {"
        "  background-color: #F1F5F9 !important;"
        "  color: #334155 !important;"
        "  font-weight: 700;"
        "  font-size: 12px;"
        "  padding: 10px 10px;"
        "  border: none;"
        "  border-bottom: 1px solid #CBD5E1;"
        "}"
    );
}

inline QTableWidget* makeStyledTable(const QStringList& headers, QWidget* parent = nullptr, int rowHeight = 40) {
    auto* t = new QTableWidget(parent);
    t->setColumnCount(headers.size());
    t->setHorizontalHeaderLabels(headers);
    t->horizontalHeader()->setStretchLastSection(true);
    styleTable(t, rowHeight);
    return t;
}

} // namespace POSTheme
