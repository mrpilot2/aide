#include "stylesheet.hpp"

#include <QStringList>

#include "designtokens.hpp"

namespace
{
    constexpr float CHECK_GLYPH_LIGHTNESS = 0.5F;

    QString css(const QColor& color)
    {
        return color.name(QColor::HexRgb);
    }

    // Quoted, comma-separated CSS font-family list for the data font.
    QString dataFamilyList()
    {
        const auto families = aide::design::dataFont(QFont{}).families();
        QStringList quoted;
        for (const auto& family : families) {
            quoted << QString("\"%1\"").arg(family);
        }
        return quoted.join(", ");
    }
} // namespace

QString aide::design::applicationStyleSheet(const QPalette& pal)
{
    // Roles → design-token names.
    const auto surface     = css(pal.color(QPalette::Button));
    const auto base        = css(pal.color(QPalette::Base));
    const auto border      = css(pal.color(QPalette::Dark));
    const auto text        = css(pal.color(QPalette::Text));
    const auto accent      = css(pal.color(QPalette::Link));
    const auto selection   = css(pal.color(QPalette::Highlight));
    const auto onSelection = css(pal.color(QPalette::HighlightedText));
    const auto hover       = css(pal.color(QPalette::Midlight));
    const auto disabledText =
        css(pal.color(QPalette::Disabled, QPalette::Text));
    const auto window  = css(pal.color(QPalette::Window));
    const auto tooltip = css(pal.color(QPalette::ToolTipBase));

    // Dark glyph on a light accent (dark theme), white glyph otherwise.
    const QString checkImage =
        pal.color(QPalette::Link).lightnessF() > CHECK_GLYPH_LIGHTNESS
            ? ":/aide/style/check-on-dark.svg"
            : ":/aide/style/check-on-light.svg";

    const QString focus = QString("%1px solid %2").arg(FOCUS_WIDTH).arg(accent);

    // clang-format off
    return QString(R"(
QToolTip {
    background-color: %tooltip; color: %text;
    border: 1px solid %border; border-radius: %rpopupx;
    padding: %smpx %mdpx;
}
QPushButton, QToolButton {
    background-color: %surface; color: %text;
    border: 1px solid %border; border-radius: %rcpx;
    padding: %smpx %lgpx; min-height: %hpx;
}
QToolButton { padding: %smpx %mdpx; }
QPushButton:hover, QToolButton:hover { background-color: %hover; }
QPushButton:pressed, QToolButton:pressed { background-color: %border; }
QPushButton:default { border-color: %accent; }
QPushButton:focus, QToolButton:focus { border: %focus; }
QPushButton:disabled, QToolButton:disabled {
    color: %disabled; background-color: %window;
}
QLineEdit, QComboBox, QKeySequenceEdit, QPlainTextEdit, QTextEdit {
    background-color: %base; color: %text;
    border: 1px solid %border; border-radius: %rcpx;
    padding: %xspx %smpx; min-height: %hpx;
    selection-background-color: %selection; selection-color: %onsel;
}
QLineEdit:focus, QComboBox:focus, QKeySequenceEdit:focus,
QPlainTextEdit:focus, QTextEdit:focus {
    border: %focus;
}
QAbstractSpinBox, QKeySequenceEdit { font-family: %datafont; }
QComboBox QAbstractItemView {
    background-color: %base; border: 1px solid %border;
    selection-background-color: %selection; selection-color: %onsel;
}
QAbstractItemView {
    background-color: %base; border: 1px solid %border;
    selection-background-color: %selection; selection-color: %onsel;
}
QAbstractItemView:focus { border: 1px solid %accent; }
QHeaderView::section {
    background-color: %surface; color: %text;
    border: none; border-right: 1px solid %border;
    border-bottom: 1px solid %border; padding: %smpx %mdpx;
}
QMenuBar { background-color: %window; }
QMenuBar::item { padding: %smpx %mdpx; background: transparent; border-radius: %rcpx; }
QMenuBar::item:selected { background-color: %hover; }
QMenu {
    background-color: %window; border: 1px solid %border;
    padding: %smpx;
}
QMenu::item { padding: %smpx %xlpx %smpx %lgpx; border-radius: %rcpx; }
QMenu::item:selected { background-color: %selection; color: %onsel; }
QMenu::item:disabled { color: %disabled; }
QMenu::separator { height: 1px; background: %border; margin: %smpx %mdpx; }
QCheckBox::indicator, QRadioButton::indicator {
    width: 14px; height: 14px; background-color: %base;
    border: 1px solid %ctrlborder; border-radius: %rcpx;
}
QRadioButton::indicator { border-radius: 8px; }
QCheckBox::indicator:checked {
    background-color: %accent; border-color: %accent;
    image: url(%checkimg);
}
QRadioButton::indicator:checked {
    background-color: qradialgradient(cx:0.5, cy:0.5, radius:0.5, fx:0.5, fy:0.5,
        stop:0 %accent, stop:0.45 %accent, stop:0.55 %base, stop:1 %base);
    border-color: %accent;
}
QCheckBox::indicator:disabled, QRadioButton::indicator:disabled { border-color: %border; }
QCheckBox::indicator:focus, QRadioButton::indicator:focus { border: %focus; }
QSplitter::handle { background-color: %border; }
QSplitter::handle:horizontal { width: 1px; }
QSplitter::handle:vertical { height: 1px; }
QScrollBar:vertical { background: transparent; width: %lgpx; margin: 0; }
QScrollBar:horizontal { background: transparent; height: %lgpx; margin: 0; }
QScrollBar::handle { background: %border; border-radius: %rcpx; min-height: %xlpx; min-width: %xlpx; }
QScrollBar::handle:hover { background: %disabled; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
)")
        .replace("%tooltip", tooltip)
        .replace("%surface", surface)
        .replace("%base", base)
        .replace("%border", border)
        .replace("%text", text)
        .replace("%accent", accent)
        .replace("%selection", selection)
        .replace("%onsel", onSelection)
        .replace("%hover", hover)
        .replace("%disabled", disabledText)
        .replace("%window", window)
        .replace("%focus", focus)
        .replace("%ctrlborder", css(pal.color(QPalette::Mid)))
        .replace("%checkimg", checkImage)
        .replace("%datafont", dataFamilyList())
        .replace("%rpopupx", QString::number(RADIUS_POPUP) + "px")
        .replace("%rcpx", QString::number(RADIUS_CONTROL) + "px")
        .replace("%hpx", QString::number(CONTROL_HEIGHT - (2 * SPACE_SM)) + "px")
        .replace("%xspx", QString::number(SPACE_XS) + "px")
        .replace("%smpx", QString::number(SPACE_SM) + "px")
        .replace("%mdpx", QString::number(SPACE_MD) + "px")
        .replace("%lgpx", QString::number(SPACE_LG) + "px")
        .replace("%xlpx", QString::number(SPACE_XL) + "px");
    // clang-format on
}
