# AideDialog

`aide::widgets::AideDialog` is a `QDialog` base class with a slot for a [Banner](../../core/notifications.md#banners) above the dialog's content. Use it for dialogs that report validation errors or warnings inline.

**Header:** `aide/gui/widgets/aidedialog.hpp`

---

## Usage

Subclass it and add your content, including the button box, to `contentLayout()`:

```cpp
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QVBoxLayout>

#include <aide/gui/widgets/aidedialog.hpp>

class RenameDialog : public aide::widgets::AideDialog
{
public:
    explicit RenameDialog(QWidget* parent = nullptr)
        : AideDialog(parent)
        , m_name(new QLineEdit(this))
    {
        auto* buttons = new QDialogButtonBox(
            QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        connect(buttons, &QDialogButtonBox::accepted, this,
                &RenameDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this,
                &RenameDialog::reject);

        contentLayout()->addWidget(m_name);
        contentLayout()->addWidget(buttons);
    }

    void accept() override
    {
        if (m_name->text().isEmpty()) {
            showBanner(aide::NotificationType::Error,
                       QObject::tr("Enter a name."));
            return;
        }
        AideDialog::accept();
    }

private:
    QLineEdit* m_name;
};
```

---

## API

| Member | Description |
|---|---|
| `Banner* showBanner(NotificationType type, const QString& message)` | Shows a Banner above the content, replacing the current one. Use the returned Banner to add actions. The user can close it. |
| `void clearBanner()` | Removes the Banner, if there is one. |
| `QVBoxLayout* contentLayout() const` | Protected. The layout for the dialog's content. |
