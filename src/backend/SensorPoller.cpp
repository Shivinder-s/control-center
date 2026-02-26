// SensorPoller.cpp — Stage 1
// PDH for CPU load + RAM (always active, no elevation required)
// LibreHardwareMonitor REST JSON (localhost:8085) for temps, GPU, fans

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <pdh.h>
#include <pdhmsg.h>

// PDH handle aliases — cast void* back to PDH types here where pdh.h is visible
#define PDH_QUERY_HANDLE   reinterpret_cast<PDH_HQUERY>(m_pdhQuery)
#define PDH_COUNTER_HANDLE reinterpret_cast<PDH_HCOUNTER>(m_cpuCounter)

#include "SensorPoller.h"

#include <QTimer>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QEventLoop>
#include <QDebug>
#include <QUrl>

// ============================================================================
// LHM JSON tree walker
// ============================================================================
namespace {

struct LhmSensor { QString text; QString value; QString type; };

// Recursively collect all leaf sensors from the LHM JSON tree
void walkLhmTree(const QJsonObject &node, QList<LhmSensor> &out)
{
    const QString type  = node["SensorType"].toString();
    const QString text  = node["Text"].toString();
    const QString value = node["Value"].toString();

    if (!type.isEmpty())
        out.append({ text, value, type });

    const QJsonArray children = node["Children"].toArray();
    for (const QJsonValue &child : children)
        walkLhmTree(child.toObject(), out);
}

// Parse "65.3 °C" or "45,1 %" → numeric float
float parseValue(const QString &raw)
{
    const int space = raw.indexOf(' ');
    QString num = (space >= 0) ? raw.left(space) : raw;
    num.replace(',', '.');  // handle European locales
    return num.toFloat();
}

// Find the first sensor matching (type, any of the name candidates) with value > 0
float findSensor(const QList<LhmSensor> &sensors, const QString &type,
                 const QStringList &candidates)
{
    for (const QString &candidate : candidates)
        for (const auto &s : sensors)
            if (s.type == type && s.text.contains(candidate, Qt::CaseInsensitive)) {
                const float v = parseValue(s.value);
                if (v > 0.f) return v;
            }
    return 0.f;
}

} // namespace

// ============================================================================
SensorPoller::SensorPoller(QObject *parent)
    : QThread(parent)
{}

SensorPoller::~SensorPoller()
{
    stop();
    wait();
}

void SensorPoller::stop()
{
    m_running = false;
    quit();
}

// ---------------------------------------------------------------------------
void SensorPoller::run()
{
    m_running = true;

    // Move object affinity to this worker thread so QTimer's auto-connection
    // dispatches poll() here (not on the main thread via the main event loop).
    moveToThread(QThread::currentThread());

    if (!initPdh())
        qWarning("SensorPoller: PDH init failed — CPU load will read 0");

    m_nam   = new QNetworkAccessManager();
    m_timer = new QTimer();
    m_timer->setInterval(m_pollIntervalMs);
    m_timer->setTimerType(Qt::CoarseTimer);

    connect(m_timer, &QTimer::timeout, this, &SensorPoller::poll);

    // Synchronous LHM probe before first tick
    probeLhm();
    m_timer->start();

    exec();

    m_timer->stop();
    delete m_timer;  m_timer = nullptr;
    delete m_nam;    m_nam   = nullptr;

    if (m_pdhQuery) {
        PdhCloseQuery(PDH_QUERY_HANDLE);
        m_pdhQuery   = nullptr;
        m_cpuCounter = nullptr;
    }
}

// ---------------------------------------------------------------------------
void SensorPoller::poll()
{
    m_snapshot.cpuLoad = readCpuLoadPdh();
    readRam(m_snapshot.ramUsedGb, m_snapshot.ramTotalGb);

    if (m_lhmAvailable) {
        // Async — emit happens inside fetchLhmData's reply handler
        fetchLhmData();
    } else {
        emit sensorDataUpdated(m_snapshot);
    }
}

// ---------------------------------------------------------------------------
// LHM probe — blocking, called once on startup before the timer starts
// ---------------------------------------------------------------------------
void SensorPoller::probeLhm()
{
    QNetworkRequest req(QUrl("http://localhost:8085/data.json"));
    req.setTransferTimeout(2000);
    QNetworkReply *reply = m_nam->get(req);

    QEventLoop loop;
    connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();

    if (reply->error() == QNetworkReply::NoError) {
        m_lhmAvailable = true;
        qInfo("SensorPoller: LibreHardwareMonitor detected on localhost:8085");
    } else {
        m_lhmAvailable = false;
        qWarning("SensorPoller: LHM not available (%s). Temps/GPU will be 0.",
                 qPrintable(reply->errorString()));
        qWarning("SensorPoller: Install LibreHardwareMonitor and enable its web server.");
    }
    reply->deleteLater();
}

// ---------------------------------------------------------------------------
// Async LHM fetch — increments snapshot, emits after reply
// ---------------------------------------------------------------------------
void SensorPoller::fetchLhmData()
{
    QNetworkRequest req(QUrl("http://localhost:8085/data.json"));
    req.setTransferTimeout(800);
    QNetworkReply *reply = m_nam->get(req);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply->error() == QNetworkReply::NoError) {
            parseLhmReply(reply, m_snapshot);
        } else {
            // Lost connection to LHM — fall back to PDH-only
            m_lhmAvailable = false;
            m_snapshot.cpuTemp = 0.f;
            m_snapshot.gpuLoad = 0.f;
            m_snapshot.gpuTemp = 0.f;
            qWarning("SensorPoller: LHM connection lost — reverting to PDH-only");
        }
        reply->deleteLater();
        emit sensorDataUpdated(m_snapshot);
    });
}

// ---------------------------------------------------------------------------
void SensorPoller::parseLhmReply(QNetworkReply *reply, SensorSnapshot &snap)
{
    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    if (doc.isNull() || !doc.isObject()) return;

    QList<LhmSensor> sensors;
    walkLhmTree(doc.object(), sensors);

    // CPU temperature
    snap.cpuTemp = findSensor(sensors, "Temperature",
        { "CPU Package", "CPU Tdie", "CPU CCD1", "CPU Die", "Core Average" });

    // GPU temperature & load
    snap.gpuTemp = findSensor(sensors, "Temperature",
        { "GPU Core", "GPU Temperature", "GPU Hotspot", "GPU Temp" });
    snap.gpuLoad = findSensor(sensors, "Load",
        { "GPU Core", "GPU D3D 3D", "GPU Total", "GPU" });

    // LHM CPU load (overrides PDH — more accurate accounting)
    const float lhmCpu = findSensor(sensors, "Load",
        { "CPU Total", "CPU Package" });
    if (lhmCpu > 0.f) snap.cpuLoad = lhmCpu;
}

// ============================================================================
// PDH — CPU utilisation
// ============================================================================
bool SensorPoller::initPdh()
{
    PDH_HQUERY   query   = nullptr;
    PDH_HCOUNTER counter = nullptr;

    if (PdhOpenQuery(nullptr, 0, &query) != ERROR_SUCCESS) return false;

    if (PdhAddEnglishCounter(query,
                             L"\\Processor(_Total)\\% Processor Time",
                             0, &counter) != ERROR_SUCCESS) {
        PdhCloseQuery(query);
        return false;
    }
    PdhCollectQueryData(query);  // seed — first result is always 0
    m_pdhQuery   = query;
    m_cpuCounter = counter;
    return true;
}

float SensorPoller::readCpuLoadPdh()
{
    if (!m_pdhQuery) return 0.f;
    if (PdhCollectQueryData(PDH_QUERY_HANDLE) != ERROR_SUCCESS) return 0.f;

    PDH_FMT_COUNTERVALUE val{};
    if (PdhGetFormattedCounterValue(PDH_COUNTER_HANDLE, PDH_FMT_DOUBLE,
                                    nullptr, &val) != ERROR_SUCCESS) return 0.f;
    return static_cast<float>(val.doubleValue);
}

void SensorPoller::readRam(float &usedGb, float &totalGb)
{
    MEMORYSTATUSEX ms{};
    ms.dwLength = sizeof(ms);
    if (!GlobalMemoryStatusEx(&ms)) { usedGb = totalGb = 0.f; return; }
    constexpr float kGb = 1024.f * 1024.f * 1024.f;
    totalGb = static_cast<float>(ms.ullTotalPhys) / kGb;
    usedGb  = totalGb - static_cast<float>(ms.ullAvailPhys) / kGb;
}
