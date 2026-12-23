
#include <utility>

#include <QApplication>
#include <QBrush>
#include <QPainter>
#include <QPalette>
#include <QSortFilterProxyModel>

#include <aide/gui/widgets/aidetreeview.hpp>

using aide::widgets::AideTreeView;

AideTreeView::AideTreeView(QWidget* parent)
    : QTreeView(parent)
    , placeHolderText{QApplication::translate(
          "AideTreeView", "There are no elements in this view")}
{}

void AideTreeView::paintEvent(QPaintEvent* event)
{
    QString textToDisplay(placeHolderText);
    if (model() != nullptr && model()->rowCount() > 0) {
        QTreeView::paintEvent(event);
        return;
    }

    const auto* sourceModel = model();
    if (const auto* filterModel = qobject_cast<QSortFilterProxyModel*>(model());
        filterModel != nullptr) {
        sourceModel = filterModel->sourceModel();
    }

    if (sourceModel != nullptr && model() != nullptr &&
        model()->rowCount() != sourceModel->rowCount()) {
        textToDisplay.append(
            QApplication::translate("AideTableView", " due to active filter"));
    }

    QPainter painter(viewport());

    painter.setPen(palette().placeholderText().color());

    QRect textRect = painter.fontMetrics().boundingRect(placeHolderText);
    textRect.moveCenter(viewport()->rect().center());
    painter.drawText(textRect, Qt::AlignCenter, placeHolderText);
}

void AideTreeView::setPlaceHolderText(QString text)
{
    placeHolderText = std::move(text);
}
