// NOLINTBEGIN
// PROTOTYPE, throw me away (wayfinder ticket #300, "What does the Plugins
// settings page look like, and how does it behave?").
//
// Three structurally different variants of the Plugins settings page, shown
// inside the demo's real Settings dialog under "Plugins (prototype)". A dark
// bar at the bottom of the page switches variant (also Alt+Left/Alt+Right)
// and the commit mode (immediately on click vs. on Apply/OK). Start variant:
// AIDE_PROTO_VARIANT=A|B|C. All data is fake and lives in memory only.

#include "prototype_pluginspage.hpp"

#include <functional>
#include <map>
#include <set>
#include <vector>

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QShortcut>
#include <QSplitter>
#include <QStackedWidget>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <aide/gui/widgets/banner.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/notificationtype.hpp>

namespace
{
    // ---------------------------------------------------------------- data
    enum class Base
    {
        Ok,
        Invalid,
        Incompatible,
        FailsToStart,
        Missing
    };
    enum class State
    {
        Invalid,
        Incompatible,
        NotRunning,
        Running,
        Failed
    };

    struct Dep
    {
        QString id;
        QString minVersion;
        bool optional{false};
    };

    struct FakePlugin
    {
        QString id, name, version, vendor, group, description;
        std::vector<Dep> deps;
        bool requiresRestart{false};
        QString cantStopReason;
        Base base{Base::Ok};
        QString baseReason;
        bool clientRequired{false};
        bool defaultEnabled{true};
        QString file;
        QString license{"MIT"};
    };

    std::vector<FakePlugin> fakePlugins()
    {
        std::vector<FakePlugin> p;
        auto add = [&p](FakePlugin f) {
            if (f.file.isEmpty()) {
                f.file =
                    "plugins/" + f.id + "/lib" + f.id.section('.', -1) + ".so";
            }
            p.push_back(std::move(f));
        };
        add({.id             = "com.acme.cadcore",
             .name           = "CAD Core",
             .version        = "1.4.0",
             .vendor         = "Acme Corp.",
             .group          = "Modelling",
             .description    = "Model storage and the CAD model Service.",
             .deps           = {{"com.acme.geometry", "2.0.0"}},
             .clientRequired = true});
        add({.id          = "com.acme.geometry",
             .name        = "Geometry Kernel",
             .version     = "2.1.0",
             .vendor      = "Acme Corp.",
             .group       = "Modelling",
             .description = "Curves, surfaces and solids."});
        add({.id          = "com.acme.cadimport",
             .name        = "CAD Import",
             .version     = "1.2.0",
             .vendor      = "Acme Corp.",
             .group       = "Modelling",
             .description = "Imports STEP and IGES files.",
             .deps        = {{"com.acme.cadcore", "1.2.0"}}});
        add({.id      = "com.acme.cadexport",
             .name    = "CAD Export",
             .version = "1.2.0",
             .vendor  = "Acme Corp.",
             .group   = "Modelling",
             .description =
                 "Exports models to STEP, STL and glTF. Needs a restart.",
             .deps            = {{"com.acme.cadcore", "1.2.0"},
                                 {"com.acme.cadimport", "", true}},
             .requiresRestart = true});
        add({.id             = "com.acme.licensing",
             .name           = "License Manager",
             .vendor         = "Acme Corp.",
             .group          = "Modelling",
             .base           = Base::Missing,
             .baseReason     = "Not found in any Install Location.",
             .clientRequired = true,
             .file           = "-"});
        add({.id             = "com.acme.charts",
             .name           = "Charts",
             .version        = "2.0.3",
             .vendor         = "Acme Corp.",
             .group          = "Reporting",
             .description    = "Bar, line and pie charts as a Service.",
             .defaultEnabled = false});
        add({.id          = "com.acme.report",
             .name        = "Report Builder",
             .version     = "1.0.0",
             .vendor      = "Acme Corp.",
             .group       = "Reporting",
             .description = "Builds PDF reports from the current model.",
             .deps        = {{"com.acme.charts", "2.0.0"}}});
        add({.id             = "org.example.cmake",
             .name           = "CMake Support",
             .version        = "3.1.0",
             .vendor         = "Example Org",
             .group          = "Build Tools",
             .description    = "Configure and build CMake projects.",
             .cantStopReason = "A CMake configure run is in progress."});
        add({.id          = "org.example.ninja",
             .name        = "Ninja Support",
             .version     = "1.0.0",
             .vendor      = "Example Org",
             .group       = "Build Tools",
             .description = "Runs builds with Ninja.",
             .base        = Base::FailsToStart,
             .baseReason  = "Could not find the ninja executable on PATH."});
        add({.id          = "org.example.meson",
             .name        = "Meson Support",
             .version     = "0.9.0",
             .vendor      = "Example Org",
             .group       = "Build Tools",
             .description = "Configure and build Meson projects.",
             .base        = Base::Incompatible,
             .baseReason =
                 "Built for Qt 6.7.2; this application uses Qt 6.8.1."});
        add({.id         = "?",
             .name       = "",
             .group      = "",
             .base       = Base::Invalid,
             .baseReason = "Version \"1.0-beta\" is not major.minor.patch.",
             .file       = "plugins/bazel/libbazelsupport.so"});
        add({.id          = "com.vendor.git",
             .name        = "Git",
             .version     = "4.0.0",
             .vendor      = "Vendor GmbH",
             .group       = "Version Control",
             .description = "Git integration."});
        add({.id          = "com.vendor.gitlfs",
             .name        = "Git LFS",
             .version     = "1.1.0",
             .vendor      = "Vendor GmbH",
             .group       = "Version Control",
             .description = "Large File Storage for Git.",
             .deps        = {{"com.vendor.git", "5.0.0"}}});
        add({.id          = "com.vendor.svn",
             .name        = "Subversion",
             .version     = "1.0.0",
             .vendor      = "Vendor GmbH",
             .group       = "Version Control",
             .description = "Subversion integration.",
             .deps        = {{"com.vendor.vcsbase", "1.0.0"}}});
        add({.id          = "org.example.ping",
             .name        = "Ping",
             .version     = "0.1.0",
             .vendor      = "Example Org",
             .group       = "",
             .description = "Half of a dependency cycle.",
             .deps        = {{"org.example.pong", ""}}});
        add({.id          = "org.example.pong",
             .name        = "Pong",
             .version     = "0.1.0",
             .vendor      = "Example Org",
             .group       = "",
             .description = "The other half of a dependency cycle.",
             .deps        = {{"org.example.ping", ""}}});
        add({.id          = "org.lang.python",
             .name        = "Python",
             .version     = "2.3.0",
             .vendor      = "Lang Tools",
             .group       = "Languages",
             .description = "Python editing and running."});
        return p;
    }

    QString stateName(State s)
    {
        switch (s) {
        case State::Invalid:
            return "Invalid";
        case State::Incompatible:
            return "Incompatible";
        case State::NotRunning:
            return "Not running";
        case State::Running:
            return "Running";
        case State::Failed:
            return "Failed";
        }
        return {};
    }

    int majorOf(const QString& v)
    {
        return v.section('.', 0, 0).toInt();
    }
    bool versionOk(const QString& have, const QString& min)
    {
        if (min.isEmpty()) { return true; }
        if (majorOf(have) != majorOf(min)) { return false; }
        const auto h = have.split('.'), m = min.split('.');
        for (int i = 0; i < 3; ++i) {
            if (h.value(i).toInt() != m.value(i).toInt()) {
                return h.value(i).toInt() > m.value(i).toInt();
            }
        }
        return true;
    }

    // --------------------------------------------------------------- model
    class Model : public QObject
    {
        Q_OBJECT
    public:
        Model() { resetData(); }

        std::vector<FakePlugin> plugins;
        std::map<QString, bool> saved;   // Enabled Choice, saved
        std::map<QString, bool> session; // what is in effect this session
        std::map<QString, bool> pending; // On-Apply mode: not yet applied
        std::vector<std::set<QString>>
            restartSets; // each: a set waiting together
        std::map<QString, QString> restartReason;
        bool immediate{true};
        QString log;

        void resetData()
        {
            plugins = fakePlugins();
            saved.clear();
            session.clear();
            pending.clear();
            restartSets.clear();
            restartReason.clear();
            log.clear();
            for (const auto& p : plugins) {
                saved[p.id] = session[p.id] = p.defaultEnabled;
            }
            emit changed();
        }

        const FakePlugin* find(const QString& id) const
        {
            for (const auto& p : plugins) {
                if (p.id == id) { return &p; }
            }
            return nullptr;
        }
        QString nameOf(const QString& id) const
        {
            const auto* p = find(id);
            if (p == nullptr) {
                if (id == "com.vendor.vcsbase") { return "VCS Base"; }
                return id;
            }
            return p->name.isEmpty() ? p->file.section('/', -1) : p->name;
        }

        // Required by the client, or (transitively) a required dependency
        // of a plugin that is. Returns who locks it.
        QString lockedBy(const QString& id, std::set<QString> seen = {}) const
        {
            if (!seen.insert(id).second) { return {}; }
            const auto* p = find(id);
            if (p != nullptr && p->clientRequired) { return "the application"; }
            for (const auto& q : plugins) {
                for (const auto& d : q.deps) {
                    if (d.id == id && !d.optional &&
                        !lockedBy(q.id, seen).isEmpty()) {
                        return q.name;
                    }
                }
            }
            return {};
        }
        bool locked(const QString& id) const { return !lockedBy(id).isEmpty(); }

        QStringList cycleOf(const QString& id) const
        {
            QStringList path;
            std::function<bool(const QString&)> dfs = [&](const QString& cur) {
                const auto* p = find(cur);
                if (p == nullptr) { return false; }
                for (const auto& d : p->deps) {
                    if (d.id == id) {
                        path << nameOf(cur);
                        return true;
                    }
                    if (path.contains(nameOf(d.id))) { continue; }
                    path << nameOf(cur);
                    if (dfs(d.id)) { return true; }
                    path.removeLast();
                }
                return false;
            };
            if (dfs(id)) {
                path << nameOf(id);
                return path;
            }
            return {};
        }

        // Checkbox value: what the user has chosen (incl. unapplied).
        bool choice(const QString& id) const
        {
            if (auto it = pending.find(id); it != pending.end()) {
                return it->second;
            }
            return saved.at(id);
        }
        bool isPending(const QString& id) const
        {
            return pending.count(id) != 0;
        }

        State state(const QString& id, QString* reason = nullptr) const
        {
            auto set = [&](State s, const QString& r) {
                if (reason != nullptr) { *reason = r; }
                return s;
            };
            const auto* p = find(id);
            if (p == nullptr) {
                return set(State::NotRunning, "Not installed");
            }
            switch (p->base) {
            case Base::Invalid:
                return set(State::Invalid, p->baseReason);
            case Base::Incompatible:
                return set(State::Incompatible, p->baseReason);
            case Base::Missing:
                return set(State::NotRunning, p->baseReason);
            default:
                break;
            }
            if (auto c = cycleOf(id); !c.isEmpty()) {
                return set(State::Failed, "Dependency cycle: " + c.join(" → "));
            }
            if (!locked(id) && !session.at(id)) {
                return set(State::NotRunning, "Disabled");
            }
            for (const auto& d : p->deps) {
                if (d.optional) { continue; }
                const auto* dp = find(d.id);
                const auto dn  = nameOf(d.id);
                const auto min = d.minVersion.isEmpty()
                                     ? QString()
                                     : " ≥ " + d.minVersion.section('.', 0, 1);
                if (dp == nullptr || dp->base == Base::Missing) {
                    return set(
                        State::NotRunning,
                        "Needs " + dn + min + ", which is not installed");
                }
                if (dp->base == Base::Ok &&
                    !versionOk(dp->version, d.minVersion)) {
                    return set(State::NotRunning,
                               "Needs " + dn + min + ", found " +
                                   dp->version.section('.', 0, 1));
                }
                QString dr;
                const auto ds = state(d.id, &dr);
                if (ds != State::Running) {
                    QString why = ds == State::NotRunning && dr == "Disabled"
                                      ? QString("disabled")
                                  : ds == State::NotRunning
                                      ? QString("not running")
                                      : stateName(ds).toLower();
                    return set(State::NotRunning,
                               "Needs " + dn + ", which is " + why);
                }
            }
            if (p->base == Base::FailsToStart) {
                return set(State::Failed, p->baseReason);
            }
            return set(State::Running, {});
        }

        bool restartRequired(const QString& id) const
        {
            for (const auto& s : restartSets) {
                if (s.count(id) != 0) { return true; }
            }
            return false;
        }
        QStringList restartNames() const
        {
            QStringList out;
            for (const auto& p : plugins) {
                if (restartRequired(p.id)) { out << nameOf(p.id); }
            }
            return out;
        }

        bool usable(const QString& id) const
        {
            const auto* p = find(id);
            return p != nullptr &&
                   (p->base == Base::Ok || p->base == Base::FailsToStart);
        }

        // Running plugins that need id (transitively, required deps), plus
        // running ones that use it optionally (they get restarted).
        std::set<QString> runningDependents(const QString& id,
                                            bool* anyOptional = nullptr) const
        {
            std::set<QString> out;
            std::function<void(const QString&)> walk = [&](const QString& cur) {
                for (const auto& q : plugins) {
                    for (const auto& d : q.deps) {
                        if (d.id != cur || out.count(q.id) ||
                            state(q.id) != State::Running) {
                            continue;
                        }
                        out.insert(q.id);
                        if (d.optional) {
                            if (anyOptional) { *anyOptional = true; }
                        } else {
                            walk(q.id);
                        }
                    }
                }
            };
            walk(id);
            return out;
        }

        // Dependencies that the user has disabled and that could run.
        void disabledDeps(const QString& id, std::set<QString>& fixable,
                          QStringList& unfixable) const
        {
            const auto* p = find(id);
            if (p == nullptr) { return; }
            for (const auto& d : p->deps) {
                if (d.optional) { continue; }
                const auto* dp = find(d.id);
                QString r;
                if (dp == nullptr || !usable(d.id) ||
                    !versionOk(dp->version, d.minVersion) ||
                    !cycleOf(d.id).isEmpty()) {
                    state(id, &r);
                    unfixable << nameOf(d.id) + ": " +
                                     (dp == nullptr ? QString("not installed")
                                                    : r.isEmpty()
                                          ? state(d.id, &r),
                                      r : r);
                    continue;
                }
                if (!choice(d.id) && !locked(d.id)) { fixable.insert(d.id); }
                disabledDeps(d.id, fixable, unfixable);
            }
        }

        QString namesOf(const std::set<QString>& ids) const
        {
            QStringList n;
            for (const auto& i : ids) {
                n << nameOf(i);
            }
            return n.join(", ");
        }

        // A user click on a plugin's checkbox. Asks about cascades; returns
        // false if the user cancelled.
        bool toggle(const QString& id, bool on, QWidget* parent)
        {
            if (locked(id)) { return false; }
            std::map<QString, bool> change{{id, on}};
            if (!on) {
                bool opt  = false;
                auto deps = runningDependents(id, &opt);
                if (!deps.empty()) {
                    QMessageBox box(QMessageBox::Question,
                                    "Disable " + nameOf(id),
                                    "Disabling " + nameOf(id) +
                                        " also stops the plugins that need it:",
                                    QMessageBox::NoButton, parent);
                    box.setInformativeText(
                        "• " + namesOf(deps).replace(", ", "\n• ") +
                        "\n\nThey stay enabled and start again as soon as " +
                        nameOf(id) + " runs again." +
                        (opt ? "\nPlugins that only use it optionally are "
                               "restarted."
                             : ""));
                    auto* ok = box.addButton(
                        "Disable " + QString::number(deps.size() + 1) +
                            " Plugins",
                        QMessageBox::AcceptRole);
                    box.addButton(QMessageBox::Cancel);
                    box.exec();
                    if (box.clickedButton() != ok) { return false; }
                }
            } else {
                std::set<QString> fix;
                QStringList unfix;
                disabledDeps(id, fix, unfix);
                if (!fix.empty() || !unfix.isEmpty()) {
                    QMessageBox box(QMessageBox::Question,
                                    "Enable " + nameOf(id), "",
                                    QMessageBox::NoButton, parent);
                    QString text;
                    if (!fix.empty()) {
                        text = nameOf(id) +
                               " needs plugins that are disabled. Also enable "
                               "them?\n\n• " +
                               namesOf(fix).replace(", ", "\n• ");
                    }
                    if (!unfix.isEmpty()) {
                        box.setInformativeText(
                            QString(fix.empty() ? "" : "\n") +
                            "These can't run, so " + nameOf(id) +
                            " won't run either:\n• " + unfix.join("\n• "));
                        if (fix.empty()) {
                            text =
                                nameOf(id) + " needs plugins that can't run.";
                        }
                    }
                    box.setText(text);
                    QAbstractButton* ok = nullptr;
                    if (!fix.empty()) {
                        ok = box.addButton("Enable " +
                                               QString::number(fix.size() + 1) +
                                               " Plugins",
                                           QMessageBox::AcceptRole);
                    } else {
                        ok = box.addButton("Enable Anyway",
                                           QMessageBox::AcceptRole);
                    }
                    box.addButton(QMessageBox::Cancel);
                    box.exec();
                    if (box.clickedButton() != ok) { return false; }
                    for (const auto& f : fix) {
                        change[f] = true;
                    }
                }
            }
            if (immediate) {
                commit(change, parent);
            } else {
                for (auto& [k, v] : change) {
                    if (v == saved.at(k)) {
                        pending.erase(k);
                    } else {
                        pending[k] = v;
                    }
                }
                note("pending: " + describe(change));
                emit changed();
            }
            return true;
        }

        void applyPending(QWidget* parent)
        {
            if (pending.empty()) { return; }
            auto change = pending;
            pending.clear();
            commit(change, parent);
        }
        void discardPending()
        {
            if (pending.empty()) { return; }
            pending.clear();
            note("pending discarded (Cancel/Reset)");
            emit changed();
        }

        void restartNow()
        {
            for (auto& [k, v] : saved) {
                session[k] = v;
            }
            restartSets.clear();
            restartReason.clear();
            note("--- simulated application restart ---");
            emit changed();
        }

        QString dump() const
        {
            QString s = QString("commit mode: %1\n\n")
                            .arg(immediate ? "immediately" : "on Apply");
            s += QString("%1 %2 %3 %4 %5\n")
                     .arg("plugin", -18)
                     .arg("saved", -6)
                     .arg("pend", -5)
                     .arg("sess", -5)
                     .arg("state / reason");
            for (const auto& p : plugins) {
                QString r;
                const auto st = state(p.id, &r);
                s +=
                    QString("%1 %2 %3 %4 %5%6%7\n")
                        .arg(nameOf(p.id).left(18), -18)
                        .arg(saved.at(p.id) ? "on" : "off", -6)
                        .arg(isPending(p.id) ? (pending.at(p.id) ? "on" : "off")
                                             : "",
                             -5)
                        .arg(session.at(p.id) ? "on" : "off", -5)
                        .arg(stateName(st))
                        .arg(r.isEmpty() ? "" : " — " + r)
                        .arg(QString(restartRequired(p.id) ? "  [restart]"
                                                           : "") +
                             (locked(p.id)
                                  ? "  [locked by " + lockedBy(p.id) + "]"
                                  : ""));
            }
            return s + "\nlog:\n" + log;
        }

    signals:
        void changed();
        void message(const QString& title, const QString& text);

    private:
        QString describe(const std::map<QString, bool>& c) const
        {
            QStringList l;
            for (auto& [k, v] : c) {
                l << nameOf(k) + (v ? " on" : " off");
            }
            return l.join(", ");
        }
        void note(const QString& s) { log += s + "\n"; }

        void commit(const std::map<QString, bool>& change, QWidget* parent)
        {
            // affected = changed plugins plus running dependents that
            // stop/restart
            std::set<QString> affected;
            for (auto& [k, v] : change) {
                affected.insert(k);
                if (!v) {
                    for (const auto& d : runningDependents(k)) {
                        affected.insert(d);
                    }
                } else {
                    for (const auto& q : plugins) {
                        for (const auto& d : q.deps) {
                            if (d.id == k && d.optional &&
                                state(q.id) == State::Running) {
                                affected.insert(q.id);
                            }
                        }
                    }
                }
            }
            QStringList objections;
            for (const auto& a : affected) {
                const auto* p = find(a);
                if (p == nullptr) { continue; }
                if (p->requiresRestart) {
                    objections
                        << p->name + " needs a restart to start or stop.";
                }
                bool stopping = state(a) == State::Running;
                if (stopping && !p->cantStopReason.isEmpty()) {
                    objections
                        << p->name + " can't stop now: " + p->cantStopReason;
                }
            }
            // switching a choice back clears its restart set
            for (auto it = restartSets.begin(); it != restartSets.end();) {
                bool clear = false;
                for (auto& [k, v] : change) {
                    if (it->count(k) && v == session.at(k)) { clear = true; }
                }
                it = clear ? restartSets.erase(it) : std::next(it);
            }
            for (auto& [k, v] : change) {
                saved[k] = v;
            }
            bool back = true;
            for (auto& [k, v] : change) {
                if (v != session.at(k)) { back = false; }
            }
            if (back) {
                note("back to the running choice: " + describe(change));
                emit changed();
                return;
            }
            if (!objections.isEmpty()) {
                restartSets.push_back(affected);
                note("saved, RESTART REQUIRED for {" + namesOf(affected) +
                     "}: " + objections.join(" | "));
                emit changed();
                QMessageBox::information(parent, "Restart Required",
                                         "The change is saved and takes effect "
                                         "after a restart, for all of: " +
                                             namesOf(affected) + ".\n\n" +
                                             objections.join("\n"));
                return;
            }
            QStringList newlyFailed;
            for (auto& [k, v] : change) {
                session[k] = v;
                if (v && state(k) == State::Failed) {
                    QString r;
                    state(k, &r);
                    newlyFailed << nameOf(k) + ": " + r;
                }
            }
            note("applied now: " + describe(change));
            emit changed();
            if (!newlyFailed.isEmpty()) {
                QMessageBox::warning(parent, "Plugin Failed to Start",
                                     newlyFailed.join("\n"));
            }
        }
    };

    Model& model()
    {
        static Model m;
        return m;
    }

    // ------------------------------------------------------------ helpers
    QString colorFor(State s)
    {
        switch (s) {
        case State::Running:
            return "#3c8d40";
        case State::Failed:
            return "#c62828";
        case State::Invalid:
        case State::Incompatible:
            return "#b26a00";
        default:
            return "#808080";
        }
    }
    QString groupOf(const FakePlugin& p)
    {
        return p.group.isEmpty() ? "Other" : p.group;
    }
    QStringList groupOrder()
    {
        QStringList g;
        for (const auto& p : model().plugins) {
            if (!g.contains(groupOf(p))) { g << groupOf(p); }
        }
        g.sort();
        g.removeAll("Other");
        g << "Other";
        return g;
    }
    bool matchesFilter(const FakePlugin& p, const QString& f)
    {
        if (f.isEmpty()) { return true; }
        for (const auto& s :
             {p.name, p.id, p.vendor, groupOf(p), p.description, p.file}) {
            if (s.contains(f, Qt::CaseInsensitive)) { return true; }
        }
        return false;
    }
    // "Running", "Not running — Needs X", plus markers
    QString statusLine(const FakePlugin& p, bool html)
    {
        auto& m = model();
        QString r;
        const auto st = m.state(p.id, &r);
        QString s     = stateName(st);
        if (p.base == Base::Missing) { s = "Missing"; }
        if (!r.isEmpty() && r != "Disabled") { s += " — " + r; }
        if (st == State::NotRunning && r == "Disabled") { s = "Disabled"; }
        QStringList extra;
        if (m.isPending(p.id)) { extra << "changed, not applied"; }
        if (m.restartRequired(p.id)) { extra << "restart required"; }
        auto by = m.lockedBy(p.id);
        if (!by.isEmpty()) { extra << "required by " + by; }
        if (!html) {
            return s + (extra.isEmpty() ? "" : "  [" + extra.join("] [") + "]");
        }
        QString out = "<span style='color:" + colorFor(st) + "'>" +
                      s.toHtmlEscaped() + "</span>";
        for (const auto& e : extra) {
            out += QString(
                       " <span "
                       "style='background:%1;color:white;border-radius:3px'>&"
                       "nbsp;%2&nbsp;</span>")
                       .arg(e.startsWith("restart")   ? "#b26a00"
                            : e.startsWith("changed") ? "#1565c0"
                                                      : "#616161",
                            e);
        }
        return out;
    }
    QString detailsHtml(const FakePlugin& p)
    {
        auto& m = model();
        QString h =
            "<h3 style='margin:0'>" + m.nameOf(p.id).toHtmlEscaped() + "</h3>";
        h += "<p style='margin-top:2px'>" + statusLine(p, true) + "</p>";
        if (!p.description.isEmpty()) {
            h += "<p>" + p.description.toHtmlEscaped() + "</p>";
        }
        h += "<table cellspacing=3>";
        auto row = [&h](const QString& k, const QString& v) {
            if (!v.isEmpty()) {
                h += "<tr><td style='color:gray'>" + k + "</td><td>" + v +
                     "</td></tr>";
            }
        };
        row("Version", p.version);
        row("Vendor", p.vendor);
        row("Group", groupOf(p));
        row("Plugin ID", p.id == "?" ? QString() : "<code>" + p.id + "</code>");
        if (!p.deps.empty()) {
            QStringList d;
            for (const auto& dep : p.deps) {
                QString r;
                const auto st = m.state(dep.id, &r);
                d << m.nameOf(dep.id) +
                         (dep.minVersion.isEmpty() ? ""
                                                   : " ≥ " + dep.minVersion) +
                         (dep.optional ? " (optional)" : "") +
                         " — <span style='color:" + colorFor(st) + "'>" +
                         (m.find(dep.id) == nullptr ? "not installed"
                                                    : stateName(st)) +
                         "</span>";
            }
            row("Depends on", d.join("<br>"));
        }
        QStringList users;
        for (const auto& q : m.plugins) {
            for (const auto& dep : q.deps) {
                if (dep.id == p.id) { users << q.name; }
            }
        }
        row("Used by", users.join(", "));
        if (p.base == Base::Ok || p.base == Base::FailsToStart) {
            row("Links",
                "<a href='https://example.org'>Project</a> · <a "
                "href='https://example.org/docs'>Documentation</a>");
            row("Copyright", "© 2026 " + p.vendor);
            row("License", p.license);
        }
        row("Library",
            p.file == "-" ? QString() : "<code>" + p.file + "</code>");
        if (p.requiresRestart) {
            row("Note", "Enabling or disabling takes effect after a restart");
        }
        return h + "</table>";
    }

    // A checkbox reflecting model choice; clicking routes through the model.
    QCheckBox* makeToggle(const FakePlugin& p, QWidget* parent,
                          const QString& text = {})
    {
        auto& m  = model();
        auto* cb = new QCheckBox(text, parent);
        cb->setChecked(m.locked(p.id) || m.choice(p.id));
        cb->setEnabled(!m.locked(p.id) && p.base != Base::Missing);
        if (m.locked(p.id)) {
            cb->setToolTip("Required by " + m.lockedBy(p.id) +
                           "; can't be disabled");
        }
        const QString id = p.id;
        QObject::connect(cb, &QCheckBox::clicked, cb, [cb, id](bool on) {
            auto* top = cb->window();
            if (!model().toggle(id, on, top)) {
                QSignalBlocker b(cb);
                cb->setChecked(!on);
            }
        });
        return cb;
    }

    // ------------------------------------------------------ variant base
    class Variant : public QWidget
    {
    public:
        using QWidget::QWidget;
        virtual void refresh() = 0;
    };

    // ===== A: list + details (JetBrains-like master/detail)
    class VariantA : public Variant
    {
    public:
        explicit VariantA(QWidget* parent = nullptr)
            : Variant(parent)
        {
            auto* lay = new QVBoxLayout(this);
            lay->setContentsMargins(0, 0, 0, 0);
            auto* top = new QHBoxLayout;
            m_filter  = new QLineEdit;
            m_filter->setPlaceholderText(
                "Search plugins (name, vendor, ID, description)");
            m_filter->setClearButtonEnabled(true);
            m_show = new QComboBox;
            m_show->addItems(
                {"All", "Enabled", "Disabled", "Problems", "Restart required"});
            top->addWidget(m_filter, 1);
            top->addWidget(new QLabel("Show:"));
            top->addWidget(m_show);
            lay->addLayout(top);
            auto* split = new QSplitter;
            m_list      = new QTreeWidget;
            m_list->setHeaderHidden(true);
            m_list->setColumnCount(2);
            m_list->header()->setStretchLastSection(false);
            m_list->header()->setSectionResizeMode(0, QHeaderView::Stretch);
            m_list->header()->setSectionResizeMode(
                1, QHeaderView::ResizeToContents);
            m_list->setRootIsDecorated(false);
            m_list->setIndentation(8);
            m_detail       = new QWidget;
            auto* dl       = new QVBoxLayout(m_detail);
            m_detailToggle = nullptr;
            m_detailLabel  = new QLabel;
            m_detailLabel->setWordWrap(true);
            m_detailLabel->setTextFormat(Qt::RichText);
            m_detailLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
            m_detailToggleHost = new QHBoxLayout;
            dl->addLayout(m_detailToggleHost);
            dl->addWidget(m_detailLabel, 1);
            split->addWidget(m_list);
            split->addWidget(m_detail);
            split->setStretchFactor(0, 1);
            split->setStretchFactor(1, 1);
            lay->addWidget(split, 1);
            connect(m_filter, &QLineEdit::textChanged, this,
                    [this] { refresh(); });
            connect(m_show, &QComboBox::currentIndexChanged, this,
                    [this] { refresh(); });
            connect(m_list, &QTreeWidget::currentItemChanged, this,
                    [this](QTreeWidgetItem* cur) {
                        if (cur != nullptr &&
                            !cur->data(0, Qt::UserRole).toString().isEmpty()) {
                            m_selected = cur->data(0, Qt::UserRole).toString();
                            showDetail();
                        }
                    });
            connect(m_list, &QTreeWidget::itemChanged, this,
                    [this](QTreeWidgetItem* it, int col) {
                        if (m_building || col != 0) { return; }
                        const auto id = it->data(0, Qt::UserRole).toString();
                        if (id.isEmpty()) { return; }
                        const bool on = it->checkState(0) == Qt::Checked;
                        // refresh is queued so the model's dialogs don't fight
                        // the view
                        QMetaObject::invokeMethod(
                            this,
                            [this, id, on] {
                                model().toggle(id, on, window());
                                refresh();
                            },
                            Qt::QueuedConnection);
                    });
        }
        void refresh() override
        {
            m_building = true;
            auto& m    = model();
            m_list->clear();
            QTreeWidgetItem* sel = nullptr;
            for (const auto& g : groupOrder()) {
                QTreeWidgetItem* gi = nullptr;
                for (const auto& p : m.plugins) {
                    if (groupOf(p) != g ||
                        !matchesFilter(p, m_filter->text())) {
                        continue;
                    }
                    QString r;
                    const auto st  = m.state(p.id, &r);
                    const int show = m_show->currentIndex();
                    const bool problem =
                        st == State::Failed || st == State::Invalid ||
                        st == State::Incompatible || p.base == Base::Missing ||
                        (st == State::NotRunning && r != "Disabled");
                    if ((show == 1 && !m.choice(p.id)) ||
                        (show == 2 && m.choice(p.id)) ||
                        (show == 3 && !problem) ||
                        (show == 4 && !m.restartRequired(p.id))) {
                        continue;
                    }
                    if (gi == nullptr) {
                        gi     = new QTreeWidgetItem(m_list, {g});
                        auto f = gi->font(0);
                        f.setBold(true);
                        gi->setFont(0, f);
                        gi->setFlags(Qt::ItemIsEnabled);
                        gi->setForeground(0, QColor("#808080"));
                    }
                    auto* it = new QTreeWidgetItem(m_list, {m.nameOf(p.id)});
                    it->setData(0, Qt::UserRole, p.id);
                    Qt::ItemFlags fl = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
                    if (!m.locked(p.id) && p.base != Base::Missing) {
                        fl |= Qt::ItemIsUserCheckable;
                    }
                    it->setFlags(fl);
                    it->setCheckState(0, (m.locked(p.id) || m.choice(p.id))
                                             ? Qt::Checked
                                             : Qt::Unchecked);
                    QString tag;
                    if (m.restartRequired(p.id)) {
                        tag = "restart";
                    } else if (m.isPending(p.id)) {
                        tag = "changed";
                    } else if (m.locked(p.id)) {
                        tag = "required";
                    } else if (problem || st == State::Failed) {
                        tag = st == State::NotRunning ? "not running"
                                                      : stateName(st).toLower();
                    }
                    it->setText(1, tag);
                    it->setForeground(
                        1, QColor(tag == "restart"   ? "#b26a00"
                                  : tag == "changed" ? "#1565c0"
                                  : problem ? colorFor(st == State::NotRunning
                                                           ? State::Incompatible
                                                           : st)
                                            : "#808080"));
                    if (p.id == m_selected) { sel = it; }
                }
            }
            m_building = false;
            if (sel != nullptr) { m_list->setCurrentItem(sel); }
            showDetail();
        }

    private:
        void showDetail()
        {
            const auto* p = model().find(m_selected);
            delete m_detailToggle;
            m_detailToggle = nullptr;
            if (p == nullptr) {
                m_detailLabel->setText(
                    "<i style='color:gray'>Select a plugin.</i>");
                return;
            }
            m_detailToggle = makeToggle(*p, m_detail, "Enabled");
            m_detailToggleHost->addWidget(m_detailToggle);
            connect(m_detailToggle, &QCheckBox::clicked, this, [this] {
                QMetaObject::invokeMethod(
                    this, [this] { refresh(); }, Qt::QueuedConnection);
            });
            m_detailLabel->setText(detailsHtml(*p));
        }
        QLineEdit* m_filter;
        QComboBox* m_show;
        QTreeWidget* m_list;
        QWidget* m_detail;
        QLabel* m_detailLabel;
        QHBoxLayout* m_detailToggleHost;
        QCheckBox* m_detailToggle;
        QString m_selected{"com.acme.cadcore"};
        bool m_building{false};
    };

    // ===== B: one table, grouped rows, group checkboxes, Details dialog (Qt
    // Creator-like)
    class VariantB : public Variant
    {
    public:
        explicit VariantB(QWidget* parent = nullptr)
            : Variant(parent)
        {
            auto* lay = new QVBoxLayout(this);
            lay->setContentsMargins(0, 0, 0, 0);
            m_filter = new QLineEdit;
            m_filter->setPlaceholderText("Filter");
            m_filter->setClearButtonEnabled(true);
            lay->addWidget(m_filter);
            m_tree = new QTreeWidget;
            m_tree->setHeaderLabels(
                {"Name", "Load", "Version", "Vendor", "State"});
            m_tree->header()->setSectionResizeMode(
                QHeaderView::ResizeToContents);
            m_tree->header()->setStretchLastSection(true);
            m_tree->setAlternatingRowColors(true);
            lay->addWidget(m_tree, 1);
            auto* btns = new QHBoxLayout;
            m_details  = new QPushButton("Details…");
            m_error    = new QPushButton("Error Details…");
            btns->addWidget(m_details);
            btns->addWidget(m_error);
            btns->addStretch();
            lay->addLayout(btns);
            connect(m_filter, &QLineEdit::textChanged, this,
                    [this] { refresh(); });
            connect(m_tree, &QTreeWidget::itemDoubleClicked, this,
                    [this] { openDetails(); });
            connect(m_details, &QPushButton::clicked, this,
                    [this] { openDetails(); });
            connect(m_error, &QPushButton::clicked, this,
                    [this] { openDetails(); });
            connect(m_tree, &QTreeWidget::currentItemChanged, this,
                    [this] { updateButtons(); });
            connect(m_tree, &QTreeWidget::itemChanged, this,
                    [this](QTreeWidgetItem* it, int col) {
                        if (m_building || col != 1) { return; }
                        const bool on = it->checkState(1) != Qt::Unchecked;
                        const auto id = it->data(0, Qt::UserRole).toString();
                        QMetaObject::invokeMethod(
                            this,
                            [this, it, id, on] {
                                if (!id.isEmpty()) {
                                    model().toggle(id, on, window());
                                } else { // group checkbox: every changeable
                                         // plugin of the group
                                    const auto g = it->text(0);
                                    for (const auto& p : model().plugins) {
                                        if (groupOf(p) == g &&
                                            !model().locked(p.id) &&
                                            model().usable(p.id) &&
                                            model().choice(p.id) != on) {
                                            if (!model().toggle(p.id, on,
                                                                window())) {
                                                break;
                                            }
                                        }
                                    }
                                }
                                refresh();
                            },
                            Qt::QueuedConnection);
                    });
        }
        void refresh() override
        {
            m_building = true;
            auto& m    = model();
            const auto cur =
                m_tree->currentItem()
                    ? m_tree->currentItem()->data(0, Qt::UserRole).toString()
                    : QString();
            m_tree->clear();
            QTreeWidgetItem* sel = nullptr;
            for (const auto& g : groupOrder()) {
                auto* gi = new QTreeWidgetItem(m_tree, {g});
                gi->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
                int on = 0, total = 0;
                for (const auto& p : m.plugins) {
                    if (groupOf(p) != g ||
                        !matchesFilter(p, m_filter->text())) {
                        continue;
                    }
                    QString r;
                    const auto st = m.state(p.id, &r);
                    auto* it      = new QTreeWidgetItem(
                        gi, {m.nameOf(p.id), "", p.version, p.vendor,
                                  statusLine(p, false)});
                    it->setData(0, Qt::UserRole, p.id);
                    Qt::ItemFlags fl = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
                    if (!m.locked(p.id) && p.base != Base::Missing) {
                        fl |= Qt::ItemIsUserCheckable;
                    }
                    it->setFlags(fl);
                    const bool c = m.locked(p.id) || m.choice(p.id);
                    it->setCheckState(1, c ? Qt::Checked : Qt::Unchecked);
                    ++total;
                    on += c ? 1 : 0;
                    it->setForeground(4, QColor(colorFor(st)));
                    if (st == State::Failed || st == State::Invalid ||
                        st == State::Incompatible || p.base == Base::Missing) {
                        it->setIcon(0, style()->standardIcon(
                                           st == State::Failed ||
                                                   p.base == Base::Missing
                                               ? QStyle::SP_MessageBoxCritical
                                               : QStyle::SP_MessageBoxWarning));
                    } else if (m.restartRequired(p.id)) {
                        it->setIcon(
                            0, style()->standardIcon(QStyle::SP_BrowserReload));
                    }
                    if (m.locked(p.id)) {
                        it->setToolTip(1, "Required by " + m.lockedBy(p.id));
                    }
                    if (p.id == cur) { sel = it; }
                }
                if (total == 0) {
                    delete gi;
                    continue;
                }
                gi->setCheckState(1, on == 0       ? Qt::Unchecked
                                     : on == total ? Qt::Checked
                                                   : Qt::PartiallyChecked);
            }
            m_tree->expandAll();
            m_building = false;
            if (sel) { m_tree->setCurrentItem(sel); }
            updateButtons();
        }

    private:
        void updateButtons()
        {
            const auto id =
                m_tree->currentItem()
                    ? m_tree->currentItem()->data(0, Qt::UserRole).toString()
                    : QString();
            m_details->setEnabled(!id.isEmpty());
            const auto st = id.isEmpty() ? State::Running : model().state(id);
            m_error->setEnabled(!id.isEmpty() && st != State::Running);
        }
        void openDetails()
        {
            const auto id =
                m_tree->currentItem()
                    ? m_tree->currentItem()->data(0, Qt::UserRole).toString()
                    : QString();
            const auto* p = model().find(id);
            if (p == nullptr) { return; }
            QDialog d(window());
            d.setWindowTitle("Plugin Details of " + model().nameOf(id));
            auto* l   = new QVBoxLayout(&d);
            auto* lab = new QLabel(detailsHtml(*p));
            lab->setWordWrap(true);
            lab->setMinimumWidth(420);
            l->addWidget(lab);
            auto* bb = new QDialogButtonBox(QDialogButtonBox::Close);
            connect(bb, &QDialogButtonBox::rejected, &d, &QDialog::reject);
            l->addWidget(bb);
            d.exec();
        }
        QLineEdit* m_filter;
        QTreeWidget* m_tree;
        QPushButton* m_details;
        QPushButton* m_error;
        bool m_building{false};
    };

    // ===== C: status-first rows, problems on top, inline expandable details
    class VariantC : public Variant
    {
    public:
        explicit VariantC(QWidget* parent = nullptr)
            : Variant(parent)
        {
            auto* lay = new QVBoxLayout(this);
            lay->setContentsMargins(0, 0, 0, 0);
            m_filter = new QLineEdit;
            m_filter->setPlaceholderText("Search plugins");
            m_filter->setClearButtonEnabled(true);
            lay->addWidget(m_filter);
            m_scroll = new QScrollArea;
            m_scroll->setWidgetResizable(true);
            m_scroll->setFrameShape(QFrame::NoFrame);
            lay->addWidget(m_scroll, 1);
            connect(m_filter, &QLineEdit::textChanged, this,
                    [this] { refresh(); });
        }
        void refresh() override
        {
            auto& m             = model();
            const int scrollPos = m_scroll->verticalScrollBar()
                                      ? m_scroll->verticalScrollBar()->value()
                                      : 0;
            auto* host          = new QWidget;
            auto* v             = new QVBoxLayout(host);
            v->setSpacing(2);
            auto problem = [&m](const FakePlugin& p) {
                QString r;
                const auto st = m.state(p.id, &r);
                return st == State::Failed || st == State::Invalid ||
                       st == State::Incompatible || p.base == Base::Missing ||
                       (st == State::NotRunning && r != "Disabled");
            };
            auto section =
                [&](const QString& title,
                    const std::function<bool(const FakePlugin&)>& pred) {
                    bool any = false;
                    for (const auto& p : m.plugins) {
                        if (!pred(p) || !matchesFilter(p, m_filter->text())) {
                            continue;
                        }
                        if (!any) {
                            auto* h = new QLabel("<b>" + title + "</b>");
                            h->setContentsMargins(0, 10, 0, 2);
                            v->addWidget(h);
                            any = true;
                        }
                        v->addWidget(row(p));
                    }
                };
            section("⚠ Needs attention", problem);
            for (const auto& g : groupOrder()) {
                section(g, [&](const FakePlugin& p) {
                    return groupOf(p) == g && !problem(p);
                });
            }
            v->addStretch();
            m_scroll->setWidget(host);
            m_scroll->verticalScrollBar()->setValue(scrollPos);
        }

    private:
        QWidget* row(const FakePlugin& p)
        {
            auto& m = model();
            auto* f = new QFrame;
            f->setFrameShape(QFrame::StyledPanel);
            auto* v = new QVBoxLayout(f);
            v->setContentsMargins(8, 4, 8, 4);
            auto* h  = new QHBoxLayout;
            auto* cb = makeToggle(p, f);
            connect(cb, &QCheckBox::clicked, this, [this] {
                QMetaObject::invokeMethod(
                    this, [this] { refresh(); }, Qt::QueuedConnection);
            });
            h->addWidget(cb);
            auto* title = new QLabel(
                "<b>" + m.nameOf(p.id).toHtmlEscaped() +
                "</b> <span style='color:gray'>" + p.version +
                (p.vendor.isEmpty() ? "" : " · " + p.vendor.toHtmlEscaped()) +
                "</span><br>" + statusLine(p, true));
            title->setTextFormat(Qt::RichText);
            h->addWidget(title, 1);
            auto* more = new QToolButton;
            more->setText(m_open.count(p.id) ? "▾ Details" : "▸ Details");
            more->setAutoRaise(true);
            h->addWidget(more);
            v->addLayout(h);
            if (m_open.count(p.id)) {
                auto* d = new QLabel(detailsHtml(p));
                d->setWordWrap(true);
                d->setContentsMargins(26, 0, 0, 4);
                v->addWidget(d);
            }
            const QString id = p.id;
            connect(more, &QToolButton::clicked, this, [this, id] {
                if (m_open.count(id)) {
                    m_open.erase(id);
                } else {
                    m_open.insert(id);
                }
                QMetaObject::invokeMethod(
                    this, [this] { refresh(); }, Qt::QueuedConnection);
            });
            return f;
        }
        QLineEdit* m_filter;
        QScrollArea* m_scroll;
        std::set<QString> m_open;
    };

    // ------------------------------------------------------------- page
    class PrototypePluginsPage
        : public QObject
        , public aide::core::SettingsPage
    {
        Q_OBJECT
    public:
        PrototypePluginsPage()
            : SettingsPage(aide::HierarchicalId("Plugins (prototype)"))
        {}

        QWidget* widget() override
        {
            if (m_widget == nullptr) { build(); }
            return m_widget;
        }
        bool isModified() const override { return !model().pending.empty(); }
        void reset() override { model().discardPending(); }
        void apply() override { model().applyPending(m_widget); }

    private:
        void build()
        {
            m_widget     = new QWidget;
            auto* lay    = new QVBoxLayout(m_widget);
            m_bannerHost = new QVBoxLayout;
            lay->addLayout(m_bannerHost);
            m_stack    = new QStackedWidget;
            m_variants = {new VariantA, new VariantB, new VariantC};
            for (auto* v : m_variants) {
                m_stack->addWidget(v);
            }
            lay->addWidget(m_stack, 1);
            m_state = new QPlainTextEdit;
            m_state->setReadOnly(true);
            m_state->setFont(QFont("monospace"));
            m_state->setVisible(false);
            m_state->setMinimumHeight(220);
            lay->addWidget(m_state);
            // poke: a hidden line edit whose text changes on every model
            // change, so the dialog's change detector re-polls isModified().
            m_poke = new QLineEdit;
            m_poke->setVisible(false);
            lay->addWidget(m_poke);
            lay->addWidget(buildBar());

            const auto env =
                qEnvironmentVariable("AIDE_PROTO_VARIANT").toUpper();
            m_current = env == "B" ? 1 : env == "C" ? 2 : 0;
            m_stack->setCurrentIndex(m_current);
            connect(&model(), &Model::changed, this,
                    &PrototypePluginsPage::refresh);
            auto* prev =
                new QShortcut(QKeySequence(Qt::ALT | Qt::Key_Left), m_widget);
            auto* next =
                new QShortcut(QKeySequence(Qt::ALT | Qt::Key_Right), m_widget);
            connect(prev, &QShortcut::activated, this, [this] { cycle(-1); });
            connect(next, &QShortcut::activated, this, [this] { cycle(+1); });
            refresh();
        }
        QWidget* buildBar()
        {
            auto* bar = new QFrame;
            bar->setObjectName("protoBar");
            bar->setStyleSheet(
                "#protoBar { background: #222; border-radius: 14px; } "
                "#protoBar QLabel, #protoBar QCheckBox { color: #fff; } "
                "#protoBar QToolButton, #protoBar QPushButton { color: #fff; "
                "background: #444; border: none; padding: 3px 8px; "
                "border-radius: 8px; }");
            auto* h = new QHBoxLayout(bar);
            h->setContentsMargins(12, 4, 12, 4);
            auto* left = new QToolButton;
            left->setText("◀");
            m_label = new QLabel;
            m_label->setMinimumWidth(200);
            m_label->setAlignment(Qt::AlignCenter);
            auto* right = new QToolButton;
            right->setText("▶");
            m_mode = new QComboBox;
            m_mode->addItems({"Apply: immediately", "Apply: on Apply/OK"});
            auto* stateBtn = new QPushButton("State");
            stateBtn->setCheckable(true);
            auto* restart  = new QPushButton("Simulate restart");
            auto* resetBtn = new QPushButton("Reset data");
            h->addWidget(new QLabel("PROTOTYPE"));
            h->addStretch();
            h->addWidget(left);
            h->addWidget(m_label);
            h->addWidget(right);
            h->addStretch();
            h->addWidget(m_mode);
            h->addWidget(stateBtn);
            h->addWidget(restart);
            h->addWidget(resetBtn);
            connect(left, &QToolButton::clicked, this, [this] { cycle(-1); });
            connect(right, &QToolButton::clicked, this, [this] { cycle(+1); });
            connect(m_mode, &QComboBox::currentIndexChanged, this,
                    [this](int i) {
                        model().applyPending(m_widget);
                        model().immediate = i == 0;
                        refresh();
                    });
            connect(stateBtn, &QPushButton::toggled, m_state,
                    &QWidget::setVisible);
            connect(restart, &QPushButton::clicked, this,
                    [] { model().restartNow(); });
            connect(resetBtn, &QPushButton::clicked, this,
                    [] { model().resetData(); });
            return bar;
        }
        void cycle(int d)
        {
            m_current = (m_current + d + 3) % 3;
            m_stack->setCurrentIndex(m_current);
            refresh();
        }
        void refresh()
        {
            static const char* names[] = {"A (list + details)",
                                          "B (grouped table)",
                                          "C (status-first rows)"};
            m_label->setText(names[m_current]);
            m_variants[m_current]->refresh();
            m_state->setPlainText(model().dump());
            // restart banner
            while (auto* item = m_bannerHost->takeAt(0)) {
                delete item->widget();
                delete item;
            }
            const auto names2 = model().restartNames();
            if (!names2.isEmpty()) {
                auto* b = new aide::widgets::Banner(
                    aide::NotificationType::Warning,
                    "Restart the application to apply the changes to " +
                        names2.join(", ") + ".");
                b->setClosable(false);
                b->addAction({"Restart Now", [] {
                                  model().restartNow();
                              }});
                m_bannerHost->addWidget(b);
            }
            if (!model().pending.empty()) {
                auto* b = new aide::widgets::Banner(
                    aide::NotificationType::Information,
                    QString::number(model().pending.size()) +
                        " plugin change(s) take effect when you click Apply or "
                        "OK.");
                b->setClosable(false);
                m_bannerHost->addWidget(b);
            }
            m_poke->setText(QString::number(++m_tick));
        }

        QWidget* m_widget{nullptr};
        QVBoxLayout* m_bannerHost{nullptr};
        QStackedWidget* m_stack{nullptr};
        std::vector<Variant*> m_variants;
        QPlainTextEdit* m_state{nullptr};
        QLineEdit* m_poke{nullptr};
        QLabel* m_label{nullptr};
        QComboBox* m_mode{nullptr};
        int m_current{0};
        int m_tick{0};
    };
} // namespace

namespace demo::prototype
{
    std::unique_ptr<aide::core::SettingsPage> makePluginsPagePrototype()
    {
        auto page = std::make_unique<PrototypePluginsPage>();
        // AIDE_PROTO_SNAPSHOT=<dir>: render each variant to PNG and quit.
        if (const auto dir = qEnvironmentVariable("AIDE_PROTO_SNAPSHOT");
            !dir.isEmpty()) {
            auto* raw = page.get();
            QTimer::singleShot(500, [raw, dir] {
                auto* w = raw->widget();
                w->resize(900, 640);
                w->show();
                for (int i = 0; i < 3; ++i) {
                    QApplication::processEvents();
                    w->grab().save(dir + "/variant" + QString(QChar('A' + i)) +
                                   ".png");
                    for (auto* sc : w->findChildren<QShortcut*>()) {
                        if (sc->key() ==
                            QKeySequence(Qt::ALT | Qt::Key_Right)) {
                            emit sc->activated();
                        }
                    }
                }
                QApplication::quit();
            });
        }
        return page;
    }
} // namespace demo::prototype

#include "prototype_pluginspage.moc"
// NOLINTEND
