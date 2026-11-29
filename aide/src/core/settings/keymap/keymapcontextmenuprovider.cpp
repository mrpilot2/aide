
#include "keymapcontextmenuprovider.hpp"

#include <QModelIndex>

#include "keymaptreemodel.hpp"

using aide::core::KeymapContextMenuProvider;
using aide::core::KeyMapPageWidgetRawPtr;

KeymapContextMenuProvider::KeymapContextMenuProvider(
    KeyMapTreeModel* model, KeyMapPageWidgetRawPtr view)
    : treeModel{model}
    , keymapView{view}
{}

void KeymapContextMenuProvider::createAndShowContextMenu(
    const QModelIndex& index) const
{
    if (!index.isValid() || !treeModel->findCorrespondingAction(index)) {
        return;
    }

    ContextMenuEntries entries;
    entries.push_back(
        {.type        = ContextMenuItemType::ADD_KEYBOARD_SHORTCUT,
         .displayText = KeymapContextMenuProvider::tr("Add keyboard shortcut")
                            .toStdString(),
         .sequence = QKeySequence()});

    const auto action = treeModel->findCorrespondingAction(index);

    if (!action.has_value()) { return; }

    const auto* item = static_cast<TreeItem*>(index.internalPointer());
    auto keySequenceInModel{
        QKeySequence::listFromString(item->data(1).toString())};

    const bool keySequencesAreAllEmpty{std::ranges::all_of(
        keySequenceInModel, [](const auto& elem) { return elem.isEmpty(); })};
    if (!keySequencesAreAllEmpty) {
        entries.push_back({.type        = ContextMenuItemType::SEPARATOR,
                           .displayText = "",
                           .sequence    = QKeySequence()});

        for (const auto& seq : keySequenceInModel) {
            if (seq.isEmpty()) { continue; }
            entries.push_back(
                {.type        = ContextMenuItemType::REMOVE_SHORTCUT,
                 .displayText = KeymapContextMenuProvider::tr("Remove %1")
                                    .arg(seq.toString())
                                    .toStdString(),
                 .sequence = seq});
        }
    }

    if (!Action::areKeySequencesTheSame(keySequenceInModel,
                                        action->defaultKeySequences)) {
        entries.push_back({.type        = ContextMenuItemType::SEPARATOR,
                           .displayText = "",
                           .sequence    = QKeySequence()});

        entries.push_back(
            {.type        = ContextMenuItemType::RESET_TO_DEFAULTS,
             .displayText = KeymapContextMenuProvider::tr("Reset to default")
                                .toStdString(),
             .sequence = QKeySequence()});
    }
    keymapView->showContextMenu(entries);
}
