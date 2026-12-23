#ifndef AIDE_PLUGIN_ID_HPP
#define AIDE_PLUGIN_ID_HPP

#include <compare>
#include <utility>

#include <QMetaType>
#include <QString>

namespace aide
{
    /**
     * @brief Identifies a Plugin: a dot-separated text such as
     * `com.acme.cadtools`, unique and never changed once published.
     *
     * Unlike a HierarchicalId it owns its text, so it can hold an ID read
     * from a file.
     */
    class PluginId
    {
    public:
        PluginId() = default;

        explicit PluginId(QString id)
            : m_value{std::move(id)}
        {}

        [[nodiscard]] const QString& value() const { return m_value; }

        [[nodiscard]] bool isEmpty() const { return m_value.isEmpty(); }

        bool operator==(const PluginId& rhs) const
        {
            return m_value == rhs.m_value;
        }

        std::strong_ordering operator<=>(const PluginId& rhs) const
        {
            return m_value.compare(rhs.m_value) <=> 0;
        }

    private:
        QString m_value;
    };
} // namespace aide

Q_DECLARE_METATYPE(aide::PluginId)

#endif // AIDE_PLUGIN_ID_HPP
