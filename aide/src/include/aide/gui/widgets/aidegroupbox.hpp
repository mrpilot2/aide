#ifndef AIDE_AIDE_GROUP_BOX_HPP
#define AIDE_AIDE_GROUP_BOX_HPP

#include <QGroupBox>
#include <QString>

#include <aide/gui/widgets/aidewidgets_export.h>

class QPaintEvent;
class QWidget;

namespace aide::widgets
{
    /**
     * @brief QGroupBox drawn as a titled separator: a bold title followed by
     * a thin horizontal line, without the surrounding frame.
     *
     * Use it for every group box in aIDE (and in consumer settings pages) so
     * all sections look the same regardless of the platform style. It is a
     * QGroupBox, so code that looks for group boxes (e.g. the settings
     * search) and Designer promotion keep working.
     *
     * Two cases fall back to the platform's QGroupBox painting: a checkable
     * group box (its check box hit-testing is owned by the style) and a group
     * box with its own style sheet (e.g. the settings search highlight).
     */
    class AIDEWIDGETS_EXPORT AideGroupBox : public QGroupBox
    {
        Q_OBJECT
    public:
        explicit AideGroupBox(QWidget* parent = nullptr);
        explicit AideGroupBox(const QString& title, QWidget* parent = nullptr);

    protected:
        void paintEvent(QPaintEvent* event) override;

    private:
        [[nodiscard]] bool usesStylePainting() const;
    };
} // namespace aide::widgets

#endif // AIDE_AIDE_GROUP_BOX_HPP
