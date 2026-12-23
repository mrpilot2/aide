#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QColor>
#include <QFont>
#include <QFontMetrics>
#include <QGroupBox>
#include <QImage>
#include <QLabel>
#include <QPalette>
#include <QVBoxLayout>
#include <QWidget>

#include <aide/gui/widgets/aidegroupbox.hpp>

using aide::widgets::AideGroupBox;

namespace
{
    constexpr int kBoxWidth{240};
    constexpr int kBoxHeight{90};
    constexpr int kLineProbeInset{4};

    const QColor kBackground{Qt::white};
    const QColor kSeparator{Qt::blue};

    QPalette testPalette()
    {
        QPalette palette;
        palette.setColor(QPalette::Window, kBackground);
        palette.setColor(QPalette::Mid, kSeparator);
        return palette;
    }

    void prepare(AideGroupBox& box)
    {
        box.setPalette(testPalette());
        box.setAutoFillBackground(true);
        box.resize(kBoxWidth, kBoxHeight);
    }

    int separatorRow(const AideGroupBox& box)
    {
        QFont bold(box.font());
        bold.setBold(true);
        return QRect(0, 0, box.width(), QFontMetrics(bold).height())
            .center()
            .y();
    }

    bool rowContains(const QImage& image, int row, const QColor& color)
    {
        for (int column = 0; column < image.width(); ++column) {
            if (image.pixelColor(column, row) == color) { return true; }
        }
        return false;
    }

    bool rowIsUniform(const QImage& image, int row, const QColor& color)
    {
        for (int column = 0; column < image.width(); ++column) {
            if (image.pixelColor(column, row) != color) { return false; }
        }
        return true;
    }

    QImage render(AideGroupBox& box)
    {
        return box.grab().toImage().convertToFormat(QImage::Format_RGB32);
    }
} // namespace

TEST_CASE("AideGroupBox is a QGroupBox", "[AideGroupBox]")
{
    QWidget parent;
    auto* box = new AideGroupBox("Editor", &parent);

    REQUIRE(box->title() == "Editor");
    REQUIRE(parent.findChild<QGroupBox*>() == box);
}

TEST_CASE("AideGroupBox draws a titled separator", "[AideGroupBox]")
{
    AideGroupBox box("Editor");
    prepare(box);
    auto* layout = new QVBoxLayout(&box);
    layout->addWidget(new QLabel("content", &box));

    const QImage image = render(box);

    SECTION("a separator line runs to the right of the title")
    {
        REQUIRE(image.pixelColor(image.width() - kLineProbeInset,
                                 separatorRow(box)) == kSeparator);
    }

    SECTION("no frame is drawn around the content")
    {
        REQUIRE(rowIsUniform(image, image.height() - 1, kBackground));
    }
}

TEST_CASE("AideGroupBox draws only the line without a title", "[AideGroupBox]")
{
    AideGroupBox box;
    prepare(box);

    const QImage image = render(box);

    REQUIRE(image.pixelColor(kLineProbeInset, separatorRow(box)) == kSeparator);
}

TEST_CASE("AideGroupBox mirrors the separator for right-to-left layouts",
          "[AideGroupBox]")
{
    AideGroupBox box("Editor");
    prepare(box);
    box.setLayoutDirection(Qt::RightToLeft);

    const QImage image = render(box);

    REQUIRE(image.pixelColor(kLineProbeInset, separatorRow(box)) == kSeparator);
    REQUIRE(image.pixelColor(image.width() - kLineProbeInset,
                             separatorRow(box)) != kSeparator);
}

TEST_CASE("AideGroupBox keeps a widget style sheet visible", "[AideGroupBox]")
{
    // The settings search highlights a matching group box through its own
    // style sheet; that border must still be painted.
    const QColor highlight{"#8B4513"};
    AideGroupBox box("Editor");
    prepare(box);
    box.setStyleSheet("border: 2px solid #8B4513;");

    const QImage image = render(box);

    REQUIRE(rowContains(image, image.height() - 1, highlight));
}

TEST_CASE("AideGroupBox paints checkable group boxes", "[AideGroupBox]")
{
    AideGroupBox box("Editor");
    prepare(box);
    box.setCheckable(true);

    const QImage image = render(box);

    REQUIRE_FALSE(image.isNull());
}
