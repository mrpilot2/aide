#ifndef SAMPLE_NOTES_SERVICE_HPP
#define SAMPLE_NOTES_SERVICE_HPP

#include <QString>

#include <aide/serviceid.hpp>

namespace sample
{
    /**
     * @brief The Service the Sample plugin publishes: its note, shown in its
     * "Sample Notes" Tool Window.
     *
     * Other plugins find it once they declare a dependency on
     * org.aide.demo.sample. GUI thread only.
     */
    class NotesService
    {
    public:
        static constexpr aide::ServiceId serviceId{"org.aide.demo.sample.notes",
                                                   1};

        virtual ~NotesService() = default;

        /// The note as it is now, saved or not.
        [[nodiscard]] virtual QString note() const = 0;

        /// Adds @p line as a line of its own at the end of the note.
        virtual void appendLine(const QString& line) = 0;
    };
} // namespace sample

#endif // SAMPLE_NOTES_SERVICE_HPP
