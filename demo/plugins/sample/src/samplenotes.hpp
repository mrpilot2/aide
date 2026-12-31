#ifndef SAMPLE_SAMPLE_NOTES_HPP
#define SAMPLE_SAMPLE_NOTES_HPP

#include <QObject>
#include <QString>

#include <aide/settingsinterface.hpp>
#include <sample/notesservice.hpp>

namespace sample
{
    /// The Sample plugin's note, saved in the plugin's settings: what its
    /// Tool Window edits and its NotesService offers.
    class SampleNotes
        : public QObject
        , public NotesService
    {
        Q_OBJECT

    public:
        /// Reads the saved note from @p settings, which must outlive this.
        explicit SampleNotes(aide::SettingsInterface& settings);

        [[nodiscard]] QString note() const override;

        void appendLine(const QString& line) override;

        /// Replaces the note, e.g. with what the user typed.
        void setNote(const QString& note);

        /// Whether the note differs from the saved one.
        [[nodiscard]] bool isModified() const;

        void save();

    signals:
        /// The note changed, to @p note.
        void noteChanged(const QString& note);

    private:
        aide::SettingsInterface& m_settings;
        QString m_note;
        QString m_savedNote;
    };
} // namespace sample

#endif // SAMPLE_SAMPLE_NOTES_HPP
