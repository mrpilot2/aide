
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPalette>
#include <QToolButton>

#include <aide/gui/widgets/banner.hpp>

using aide::NotificationAction;
using aide::NotificationType;
using aide::widgets::Banner;

namespace
{
    constexpr int STRIPE_WIDTH{4};
    constexpr int CONTENT_MARGIN{8};
    constexpr int LAYOUT_SPACING{8};
    constexpr int ICON_SIZE{16};

    constexpr int INFORMATION_BACKGROUND_R{227};
    constexpr int INFORMATION_BACKGROUND_G{242};
    constexpr int INFORMATION_BACKGROUND_B{253};
    // #263141
    constexpr int INFORMATION_DARK_BACKGROUND_R{0x26};
    constexpr int INFORMATION_DARK_BACKGROUND_G{0x31};
    constexpr int INFORMATION_DARK_BACKGROUND_B{0x41};

    constexpr int SUCCESS_BACKGROUND_R{232};
    constexpr int SUCCESS_BACKGROUND_G{245};
    constexpr int SUCCESS_BACKGROUND_B{233};
    // #253327
    constexpr int SUCCESS_DARK_BACKGROUND_R{0x25};
    constexpr int SUCCESS_DARK_BACKGROUND_G{0x33};
    constexpr int SUCCESS_DARK_BACKGROUND_B{0x27};

    constexpr int WARNING_BACKGROUND_R{255};
    constexpr int WARNING_BACKGROUND_G{243};
    constexpr int WARNING_BACKGROUND_B{224};
    // #3a3320
    constexpr int WARNING_DARK_BACKGROUND_R{0x3a};
    constexpr int WARNING_DARK_BACKGROUND_G{0x33};
    constexpr int WARNING_DARK_BACKGROUND_B{0x20};

    constexpr int ERROR_BACKGROUND_R{255};
    constexpr int ERROR_BACKGROUND_G{235};
    constexpr int ERROR_BACKGROUND_B{238};
    // #3a2626
    constexpr int ERROR_DARK_BACKGROUND_R{0x3a};
    constexpr int ERROR_DARK_BACKGROUND_G{0x26};
    constexpr int ERROR_DARK_BACKGROUND_B{0x26};

    struct BannerPalette
    {
        QColor backgroundColor;
        QColor darkThemeBackgroundColor;
        QString iconThemeName;
        // Value of the aideSeverity styling hook (see aide.qss).
        QString name;
    };

    // Placeholder background/icon-name table (the stripe takes its severity
    // Design Token from aIDE's style sheet): severity tints and icons draw
    // from the aIDE light/dark icon themes once #157 lands per-type assets;
    // until then these are freedesktop icon-naming-spec names resolved
    // against whatever platform theme is active, with a guarded empty
    // fallback (see iconFromTheme below).
    BannerPalette paletteFor(NotificationType type)
    {
        switch (type) {
        case NotificationType::Success:
            return {.backgroundColor =
                        QColor(SUCCESS_BACKGROUND_R, SUCCESS_BACKGROUND_G,
                               SUCCESS_BACKGROUND_B),
                    .darkThemeBackgroundColor = QColor(
                        SUCCESS_DARK_BACKGROUND_R, SUCCESS_DARK_BACKGROUND_G,
                        SUCCESS_DARK_BACKGROUND_B),
                    .iconThemeName = "emblem-ok",
                    .name          = "success"};
        case NotificationType::Warning:
            return {.backgroundColor =
                        QColor(WARNING_BACKGROUND_R, WARNING_BACKGROUND_G,
                               WARNING_BACKGROUND_B),
                    .darkThemeBackgroundColor = QColor(
                        WARNING_DARK_BACKGROUND_R, WARNING_DARK_BACKGROUND_G,
                        WARNING_DARK_BACKGROUND_B),
                    .iconThemeName = "dialog-warning",
                    .name          = "warning"};
        case NotificationType::Error:
            return {
                .backgroundColor = QColor(
                    ERROR_BACKGROUND_R, ERROR_BACKGROUND_G, ERROR_BACKGROUND_B),
                .darkThemeBackgroundColor =
                    QColor(ERROR_DARK_BACKGROUND_R, ERROR_DARK_BACKGROUND_G,
                           ERROR_DARK_BACKGROUND_B),
                .iconThemeName = "dialog-error",
                .name          = "error"};
        case NotificationType::Information:
        default:
            return {.backgroundColor = QColor(INFORMATION_BACKGROUND_R,
                                              INFORMATION_BACKGROUND_G,
                                              INFORMATION_BACKGROUND_B),
                    .darkThemeBackgroundColor =
                        QColor(INFORMATION_DARK_BACKGROUND_R,
                               INFORMATION_DARK_BACKGROUND_G,
                               INFORMATION_DARK_BACKGROUND_B),
                    .iconThemeName = "dialog-information",
                    .name          = "information"};
        }
    }

    QIcon iconFromTheme(const QString& name)
    {
        return QIcon::hasThemeIcon(name) ? QIcon::fromTheme(name) : QIcon();
    }

    // Below this QColor lightness (0-255), a color counts as dark - mirrors
    // NotificationBalloon's / GotItTooltip's own threshold for the same
    // decision.
    constexpr int DARK_THEME_LIGHTNESS_THRESHOLD{128};

    // The severity pastel is tuned for a light app background; under a dark
    // theme it needs its own dark, still-recognizably-tinted variant
    // (darkThemeBackgroundColor) instead, so it neither washes out as a flat
    // gray nor sits at a lightness too close to the app's own dark
    // surfaces.
    QColor backgroundColorFor(const BannerPalette& palette,
                              const QPalette& appPalette)
    {
        const bool isDarkTheme =
            appPalette.color(QPalette::Window).lightness() <
            DARK_THEME_LIGHTNESS_THRESHOLD;
        return isDarkTheme ? palette.darkThemeBackgroundColor
                           : palette.backgroundColor;
    }
} // namespace

Banner::Banner(NotificationType type, const QString& message, QWidget* parent)
    : QFrame(parent)
    , m_iconLabel(new QLabel(this))
    , m_messageLabel(new QLabel(message, this))
    , m_closeButton(new QToolButton(this))
    , m_contentLayout(new QHBoxLayout)
{
    const auto palette = paletteFor(type);

    // Coloured by aIDE's application style sheet from the severity Design
    // Token, chosen there by the aideSeverity property.
    auto* stripe = new QWidget(this);
    stripe->setFixedWidth(STRIPE_WIDTH);
    stripe->setObjectName("aideSeverityStripe");
    stripe->setProperty("aideSeverity", palette.name);
    stripe->setAttribute(Qt::WA_StyledBackground);

    setAutoFillBackground(true);
    QPalette framePalette = this->palette();
    framePalette.setColor(QPalette::Window,
                          backgroundColorFor(palette, framePalette));
    setPalette(framePalette);

    m_iconLabel->setPixmap(
        iconFromTheme(palette.iconThemeName).pixmap(ICON_SIZE, ICON_SIZE));

    m_messageLabel->setWordWrap(true);

    m_closeButton->setAutoRaise(true);
    m_closeButton->setIcon(iconFromTheme("window-close"));
    m_closeButton->setToolTip(tr("Close"));
    connect(m_closeButton, &QToolButton::clicked, this, &Banner::closed);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(stripe);

    m_contentLayout->setContentsMargins(CONTENT_MARGIN, CONTENT_MARGIN,
                                        CONTENT_MARGIN, CONTENT_MARGIN);
    m_contentLayout->setSpacing(LAYOUT_SPACING);
    m_contentLayout->addWidget(m_iconLabel);
    m_contentLayout->addWidget(m_messageLabel, 1);
    m_contentLayout->addWidget(m_closeButton);
    layout->addLayout(m_contentLayout, 1);
}

void Banner::addAction(const NotificationAction& action)
{
    auto* button = new QToolButton(this);
    button->setAutoRaise(true);
    button->setCursor(Qt::PointingHandCursor);
    button->setText(action.title);
    // Link-style (no chrome, underlined accent text): drawn by aIDE's
    // application style sheet for this aideRole, so client QSS can restyle it.
    button->setProperty("aideRole", "link");

    const auto handler = action.handler;
    connect(button, &QToolButton::clicked, this, [handler]() {
        if (handler) { handler(); }
    });

    // Inserted right before the close button, which must stay the last
    // widget in the strip.
    m_contentLayout->insertWidget(m_contentLayout->count() - 1, button);
}

void Banner::setClosable(bool closable)
{
    m_closeButton->setVisible(closable);
}
