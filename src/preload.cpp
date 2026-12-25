// SPDX-License-Identifier: LGPL-2.1-or-later
// The library that the coverage-quest command preloads (LD_PRELOAD) into an unchanged Qt app.
//
// When the app creates its QCoreApplication, the library starts its own QML debug connector. Qt gives every QML engine
// to the connector before the engine loads any QML, and the connector sets a line collector on the engine. When the
// engine is deleted, the collector writes the lines that ran to COVERAGE_QUEST_DIR/APP-PID-N-RANDOM.hits, one
// "URL<TAB>LINE<TAB>COUNT" line each.
//
// When COVERAGE_QUEST_STEPS names a steps file, the library also runs the steps on the first Qt Quick window that is
// shown (doc/steps.md); the app then quits with exit code 0, or 1 when a step failed.
// When COVERAGE_QUEST_RECORD names a file, the library writes the clicks and keys of the user there as steps.
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJSEngine>
#include <QMutex>
#include <QQuickWindow>
#include <QQmlDebuggingEnabler>
#include <QRandomGenerator>
#include <QSocketNotifier>
#include <QTextStream>
#include <QtPlugin>
#include <csignal>
#include <cstdlib>
#include <dlfcn.h>
#include <unistd.h>
#include <QtQml/private/qqmldebugconnector_p.h>
#include <QtQml/private/qv4engine_p.h>

#include "linecollector.h"
#include "steprecorder.h"
#include "teststeps.h"

class FileCollector;
// The collectors whose engine still exists. exit(), a return from main() with an engine that was never deleted and
// SIGTERM do not delete the engine; writeAll() then writes their hits.
static QList<FileCollector*> collectors;
// Guards collectors: a WorkerScript engine starts and ends in its own thread.
static QBasicMutex collectorsMutex;

// A line collector that writes its hits when its engine deletes it. That is after the last QML code of the engine,
// also after Component.onDestruction.
class FileCollector : public LineCollector {
    Q_OBJECT
public:
    FileCollector(QV4::ExecutionEngine* engine, const QString& outputFile)
        : LineCollector(engine)
        , m_outputFile(outputFile)
    {
        QMutexLocker locker(&collectorsMutex);
        collectors.append(this);
    }

    ~FileCollector() override
    {
        {
            QMutexLocker locker(&collectorsMutex);
            collectors.removeAll(this);
        }
        write();
    }

    // Writes all hits so far; a later call writes the file again.
    void write()
    {
        QMutexLocker locker(&mutex);
        // An engine that ran no QML, as after a failed load, leaves no empty file.
        if (hits.isEmpty()) {
            return;
        }
        QFile file(m_outputFile);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            qWarning("coverage-quest: cannot write %s", qPrintable(m_outputFile));
            return;
        }
        QTextStream out(&file);
        const bool keepOwn = qEnvironmentVariableIsSet("COVERAGE_QUEST_SELF");
        for (auto it = hits.cbegin(); it != hits.cend(); ++it) {
            // The window of the recorder (--record); COVERAGE_QUEST_SELF keeps it, for the report of coverage-quest
            // itself.
            if (!keepOwn && it.key().startsWith(QLatin1String("qrc:/coverage-quest/"))) {
                continue;
            }
            for (auto line = it.value().cbegin(); line != it.value().cend(); ++line) {
                out << it.key() << "\t" << line.key() << "\t" << line.value() << "\n";
            }
        }
    }

private:
    QString m_outputFile;
};

// The name of the hits file of a new engine. The name is chosen when the engine starts: when the engine is deleted,
// QCoreApplication may be gone.
static QString hitsFile()
{
    static QAtomicInt engineCount;
    QString dir = qEnvironmentVariable("COVERAGE_QUEST_DIR");
    if (dir.isEmpty()) {
        dir = QStringLiteral("coverage-quest-hits");
    }
    QDir().mkpath(dir);
    const QString app = QFileInfo(QCoreApplication::applicationFilePath()).fileName();
    // The random part keeps two runs apart that get the same PID, as in two containers.
    return QStringLiteral("%1/%2-%3-%4-%5.hits")
        .arg(QDir(dir).absolutePath(), app)
        .arg(QCoreApplication::applicationPid())
        .arg(engineCount.fetchAndAddRelaxed(1) + 1)
        .arg(QRandomGenerator::system()->generate(), 8, 16, QLatin1Char('0'));
}

// The engine of a WorkerScript has no QJSEngine, so the connector never gets it. The worker thread calls
// initQmlGlobalObject() on its new engine before it loads the script; this library replaces that function
// (LD_PRELOAD), calls the one of Qt and sets a collector on the engine.
extern "C" Q_DECL_EXPORT void _ZN3QV415ExecutionEngine19initQmlGlobalObjectEv(QV4::ExecutionEngine* engine)
{
    using Function = void (*)(QV4::ExecutionEngine*);
    static const Function qtFunction = reinterpret_cast<Function>(
        dlvsym(RTLD_NEXT, "_ZN3QV415ExecutionEngine19initQmlGlobalObjectEv", "Qt_6_PRIVATE_API"));
    qtFunction(engine);
    // A QML engine got its collector from the connector.
    if (engine->jsEngine() == nullptr && engine->debugger() == nullptr) {
        engine->setDebugger(new FileCollector(engine, hitsFile()));
    }
}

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
        v4->setDebugger(new FileCollector(v4, hitsFile()));
    }

    // The engine still runs Component.onDestruction after this call; the collector writes its hits later.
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
        if (key == QLatin1String("CoverageQuestConnector")) {
            return new CoverageQuestConnector;
        }
        return nullptr;
    }
};

Q_IMPORT_PLUGIN(CoverageQuestConnectorFactory)

// Starts the steps runner, the recorder or both when the first Qt Quick window is shown.
class StepsStarter : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    bool eventFilter(QObject* watched, QEvent* event) override
    {
        QQuickWindow* window = qobject_cast<QQuickWindow*>(watched);
        if (event->type() == QEvent::Show && window != nullptr) {
            QCoreApplication::instance()->removeEventFilter(this);
            if (!qEnvironmentVariableIsEmpty("COVERAGE_QUEST_RECORD")) {
                new StepRecorder(window, qEnvironmentVariable("COVERAGE_QUEST_RECORD"));
            }
            if (!qEnvironmentVariableIsEmpty("COVERAGE_QUEST_STEPS")) {
                new TestSteps(window, qEnvironmentVariable("COVERAGE_QUEST_STEPS"),
                    qEnvironmentVariable("COVERAGE_QUEST_SHOTS"), qEnvironmentVariable("COVERAGE_QUEST_SHOT_COMMAND"));
            }
            deleteLater();
        }
        return false;
    }
};

static void writeAll()
{
    QMutexLocker locker(&collectorsMutex);
    for (FileCollector* collector : std::as_const(collectors)) {
        collector->write();
    }
}

static int signalPipe[2] = { -1, -1 };

#ifdef COVERAGE_QUEST_COVERAGE
extern "C" void __gcov_dump();
#endif

// SIGTERM and SIGINT (a test timeout, Ctrl+C) end the app without deleting its engines. The handler only wakes the
// main thread, which writes the hits and then ends the process with the same signal.
static void onSignal(int signal)
{
    const char byte = char(signal);
    if (::write(signalPipe[1], &byte, 1) != 1) {
        _exit(128 + signal);
    }
}

static void catchSignals()
{
    if (pipe(signalPipe) != 0) {
        return;
    }
    QSocketNotifier* notifier
        = new QSocketNotifier(signalPipe[0], QSocketNotifier::Read, QCoreApplication::instance());
    QObject::connect(notifier, &QSocketNotifier::activated, [] {
        char byte = 0;
        if (::read(signalPipe[0], &byte, 1) != 1) {
            return;
        }
        writeAll();
#ifdef COVERAGE_QUEST_COVERAGE
        // The gcov data of this library too: a process that a signal ends writes no .gcda files by itself.
        __gcov_dump();
#endif
        std::signal(byte, SIG_DFL);
        std::raise(byte);
    });
    // The app's own handlers stay.
    for (int signal : { SIGTERM, SIGINT }) {
        struct sigaction old = {};
        if (sigaction(signal, nullptr, &old) == 0 && old.sa_handler == SIG_DFL) {
            std::signal(signal, onSignal);
        }
    }
}

static void startConnector()
{
    // exit() and a return from main() with an engine that was never deleted
    std::atexit(writeAll);
    catchSignals();

    if (!qEnvironmentVariableIsEmpty("COVERAGE_QUEST_RECORD")) {
        StepRecorder::installTranslator();
    }
    if (!qEnvironmentVariableIsEmpty("COVERAGE_QUEST_STEPS")
        || !qEnvironmentVariableIsEmpty("COVERAGE_QUEST_RECORD")) {
        QCoreApplication::instance()->installEventFilter(new StepsStarter(QCoreApplication::instance()));
    }

    QQmlDebuggingEnabler::enableDebugging(false);
    // None of the Qt debug services (debugger, profiler, inspector) are loaded: only the line collector is needed.
    QQmlDebuggingEnabler::setServices(QStringList() << QStringLiteral("CoverageQuestNoServices"));
    if (!QQmlDebuggingEnabler::startDebugConnector(QStringLiteral("CoverageQuestConnector"))) {
        qWarning("coverage-quest: the QML debug connector did not start; is -qmljsdebugger given?");
    }
}
Q_COREAPP_STARTUP_FUNCTION(startConnector)

#include "preload.moc"
