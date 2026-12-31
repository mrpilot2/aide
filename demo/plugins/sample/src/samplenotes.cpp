#include "samplenotes.hpp"

#include <aide/hierarchicalid.hpp>

using sample::SampleNotes;

namespace
{
    const aide::HierarchicalId& noteKey()
    {
        static const aide::HierarchicalId key{"note"};
        return key;
    }
} // namespace

SampleNotes::SampleNotes(aide::SettingsInterface& settings)
    : m_settings{settings}
    , m_note{settings.value(noteKey()).toString()}
    , m_savedNote{m_note}
{}

QString SampleNotes::note() const
{
    return m_note;
}

void SampleNotes::appendLine(const QString& line)
{
    if (m_note.isEmpty() || m_note.endsWith(u'\n')) {
        setNote(m_note + line);
    } else {
        setNote(m_note + u'\n' + line);
    }
}

void SampleNotes::setNote(const QString& note)
{
    if (note == m_note) { return; }
    m_note = note;
    emit noteChanged(m_note);
}

bool SampleNotes::isModified() const
{
    return m_note != m_savedNote;
}

void SampleNotes::save()
{
    m_settings.setValue(noteKey(), m_note);
    m_settings.save();
    m_savedNote = m_note;
}
