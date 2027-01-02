#ifndef AIDE_PLUGIN_CENTRAL_WIDGET_HPP
#define AIDE_PLUGIN_CENTRAL_WIDGET_HPP

#include <memory>

#include <QPointer>
#include <QWidget>

#include <aide/mainwindowinterface.hpp>

namespace aide::core
{
    class ContributionGate;

    /**
     * @brief Shows the central widget of the Plugin the client named
     * (ApplicationConfig::setCentralWidgetPlugin()), and puts the client's
     * back when it is removed.
     */
    class PluginCentralWidget
    {
    public:
        /// @param gate must outlive this object.
        /// @param mainWindow null if the application has none.
        /// @param allowed whether the Plugin is the one the client named.
        PluginCentralWidget(const ContributionGate& gate,
                            QPointer<MainWindowInterface> mainWindow,
                            bool allowed);

        /// Shows @p widget, see PluginContext::setCentralWidget().
        bool set(QWidget* widget);

        /// Deletes the Plugin's central widget and shows the client's again.
        /// Close the gate before.
        void remove();

    private:
        /// Whether the Plugin's widget is the central widget now.
        [[nodiscard]] bool isShown() const;

        const ContributionGate& m_gate;
        QPointer<MainWindowInterface> m_mainWindow;
        bool m_allowed{false};
        // Null once the client replaced or deleted it.
        QPointer<QWidget> m_widget{nullptr};
        // The client's central widget, hidden while the Plugin's is shown.
        std::unique_ptr<QWidget> m_clientWidget{nullptr};
    };
} // namespace aide::core

#endif // AIDE_PLUGIN_CENTRAL_WIDGET_HPP
