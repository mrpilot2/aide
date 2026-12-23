
#include <utility>

#include <QApplication>
#include <QBrush>
#include <QPainter>
#include <QPalette>
#include <QSortFilterProxyModel>

#include <aide/gui/widgets/aidetableview.hpp>

using aide::widgets::AideTableView;

AideTableView::AideTableView(QWidget* parent)
    : QTableView(parent)
    , placeHolderText{QApplication::translate(
          "AideTableView", "There are no elements in this view")}
{}

void AideTableView::paintEvent(QPaintEvent* event)
{
    QString textToDisplay(placeHolderText);
    if (model() != nullptr && model()->rowCount() > 0 &&
        model()->columnCount() > 0) {
        QTableView::paintEvent(event);
        return;
    }

    const auto* sourceModel = model();
    if (const auto* filterModel = qobject_cast<QSortFilterProxyModel*>(model());
        filterModel != nullptr) {
        sourceModel = filterModel->sourceModel();
    }

    if (sourceModel != nullptr && model() != nullptr &&
        (model()->rowCount() != sourceModel->rowCount())) {
        textToDisplay.append(
            QApplication::translate("AideTableView", " due to active filter"));
    }

    QPainter painter(viewport());

    painter.setPen(palette().placeholderText().color());

    QRect textRect = painter.fontMetrics().boundingRect(textToDisplay);
    textRect.moveCenter(viewport()->rect().center());
    painter.drawText(textRect, Qt::AlignCenter, textToDisplay);
}

void AideTableView::setPlaceHolderText(QString text)
{
    placeHolderText = std::move(text);
}
