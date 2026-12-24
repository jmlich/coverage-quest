// SPDX-License-Identifier: LGPL-2.1-or-later
// Spike for Q6: LD_PRELOAD this library into an unchanged Qt app. When the app creates its QCoreApplication, the
// library starts its own QML debug connector. Qt gives every QML engine to the connector before the engine loads QML,
// and the connector sets the line collector. When an engine is deleted, its hits are appended to the file in
// COVERAGE_QUEST_OUTPUT, one "URL<TAB>LINE<TAB>COUNT" line each.
#include <QCoreApplication>
#include <QFile>
#include <QJSEngine>
#include <QQmlDebuggingEnabler>
#include <QTextStream>
#include <QtPlugin>
#include <QtQml/private/qqmldebugconnector_p.h>
#include <QtQml/private/qv4engine_p.h>

#include "../linecollector.h"

// A line collector that appends its hits to COVERAGE_QUEST_OUTPUT when its engine deletes it, after the last QML code.
class FileCollector : public LineCollector {
    Q_OBJECT
public:
    using LineCollector::LineCollector;

    ~FileCollector() override
    {
        const QString output = qEnvironmentVariable("COVERAGE_QUEST_OUTPUT");
        if (output.isEmpty()) {
            return;
        }
        // The first engine of the process starts a new file, the next engines append to it.
        static bool firstEngine = true;
        QFile file(output);
        const QIODevice::OpenMode mode = firstEngine ? QIODevice::WriteOnly : QIODevice::Append;
        firstEngine = false;
        if (!file.open(mode | QIODevice::Text)) {
            qWarning("coverage-quest: cannot write %s", qPrintable(output));
            return;
        }
        QTextStream out(&file);
        for (auto it = hits.cbegin(); it != hits.cend(); ++it) {
            for (auto line = it.value().cbegin(); line != it.value().cend(); ++line) {
                out << it.key() << "\t" << line.key() << "\t" << line.value() << "\n";
            }
        }
    }
};

class CoverageQuestConnector : public QQmlDebugConnector {
    Q_OBJECT
public:
    bool blockingMode() const override { return false; }
    QQmlDebugService* service(const QString&) const override { return nullptr; }
    bool addService(const QString&, QQmlDebugService*) override { return false; }
    bool removeService(const QString&) override { return false; }
    bool open(const QVariantHash&) override { return true; }

    bool hasEngine(QJSEngine* engine) const override { return m_engines.contains(engine); }

    void addEngine(QJSEngine* engine) override
    {
        m_engines.append(engine);
        QV4::ExecutionEngine* v4 = engine->handle();
        v4->setDebugger(new FileCollector(v4));
    }

    // The engine still runs Component.onDestruction after this call, so the collector writes its hits later, when
    // the engine deletes it.
    void removeEngine(QJSEngine* engine) override { m_engines.removeAll(engine); }

private:
    QList<QJSEngine*> m_engines;
};

class CoverageQuestConnectorFactory : public QQmlDebugConnectorFactory {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QQmlDebugConnectorFactory_iid FILE "connector.json")
public:
    QQmlDebugConnector* create(const QString& key) override
    {
        return key == QLatin1String("CoverageQuestConnector") ? new CoverageQuestConnector : nullptr;
    }
};

// The factory is registered as a static plugin of this library, so no QT_PLUGIN_PATH is needed.
Q_IMPORT_PLUGIN(CoverageQuestConnectorFactory)

static void startConnector()
{
    QQmlDebuggingEnabler::enableDebugging(false);
    // Load none of the Qt debug services (debugger, profiler, inspector): only the line collector is needed.
    QQmlDebuggingEnabler::setServices(QStringList() << QStringLiteral("CoverageQuestNoServices"));
    if (!QQmlDebuggingEnabler::startDebugConnector(QStringLiteral("CoverageQuestConnector"))) {
        qWarning("coverage-quest: the QML debug connector did not start");
    }
}
Q_COREAPP_STARTUP_FUNCTION(startConnector)

#include "preload.moc"
