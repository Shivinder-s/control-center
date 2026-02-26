// Stage 0: SensorPoller stub with PDH for CPU/RAM.
// Stage 1 will add the LibreHardwareMonitor REST integration for temps/fans.

// Windows headers first — before Qt, to avoid macro clashes
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <psapi.h>

#include "SensorPoller.h"

#include <QTimer>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QThread>
#include <QDebug>
#include <QUrl>

// PDH internal handles stored as void* in the header to avoid leaking pdh.h
// Cast them back here where pdh.h is included.
#define PDH_QUERY   reinterpret_cast<PDH_HQUERY>(m_pdhQuery)
#define PDH_COUNTER reinterpret_cast<PDH_HCOUNTER>(m_cpuCounter)

// ---------------------------------------------------------------------------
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
// Thread entry point — owns its own event loop
// ---------------------------------------------------------------------------
void SensorPoller::run()
{
    m_running = true;

    // Init PDH
    if (!initPdh()) {
        qWarning("SensorPoller: PDH init failed — CPU load will report 0");
    }

    // Network manager for LHM REST (must live on this thread)
    m_nam   = new QNetworkAccessManager();
    m_timer = new QTimer();
    m_timer->setInterval(m_pollIntervalMs);
    m_timer->setTimerType(Qt::CoarseTimer);

    connect(m_timer, &QTimer::timeout, this, &SensorPoller::poll);
    m_timer->start();

    // Check LHM availability on first tick
    m_lhmAvailable = false;

    exec();  // Run the thread event loop

    // Cleanup
    m_timer->stop();
    delete m_timer;  m_timer = nullptr;
    delete m_nam;    m_nam   = nullptr;

    if (m_pdhQuery) {
        PdhCloseQuery(PDH_QUERY);
        m_pdhQuery   = nullptr;
        m_cpuCounter = nullptr;
    }
}

// ---------------------------------------------------------------------------
// Timed poll
// ---------------------------------------------------------------------------
void SensorPoller::poll()
{
    // Fast local sensors
    m_snapshot.cpuLoad = readCpuLoadPdh();
    readRam(m_snapshot.ramUsedGb, m_snapshot.ramTotalGb);

    // Async LHM data (temp / fans / GPU) — Stage 1
    fetchLhmData();

    // Emit immediately with whatever we have (LHM result arrives asynchronously
    // and will update the snapshot on the next tick via parseLhmReply)
    emit sensorDataUpdated(m_snapshot);
}

// ---------------------------------------------------------------------------
// PDH — CPU utilisation
// ---------------------------------------------------------------------------
bool SensorPoller::initPdh()
{
    PDH_HQUERY   query   = nullptr;
    PDH_HCOUNTER counter = nullptr;

    if (PdhOpenQuery(nullptr, 0, &query) != ERROR_SUCCESS)
        return false;

    if (PdhAddEnglishCounter(query,
                             L"\\Processor(_Total)\\% Processor Time",
                             0, &counter) != ERROR_SUCCESS) {
        PdhCloseQuery(query);
        return false;
    }

    // First collect call seeds the counter — result is always 0, discard it
    PdhCollectQueryData(query);

    m_pdhQuery   = query;
    m_cpuCounter = counter;
    return true;
}

float SensorPoller::readCpuLoadPdh()
{
    if (!m_pdhQuery) return 0.f;

    if (PdhCollectQueryData(PDH_QUERY) != ERROR_SUCCESS) return 0.f;

    PDH_FMT_COUNTERVALUE value{};
    if (PdhGetFormattedCounterValue(PDH_COUNTER, PDH_FMT_DOUBLE, nullptr, &value) != ERROR_SUCCESS)
        return 0.f;

    return static_cast<float>(value.doubleValue);
}

// ---------------------------------------------------------------------------
// RAM via GlobalMemoryStatusEx
// ---------------------------------------------------------------------------
void SensorPoller::readRam(float &usedGb, float &totalGb)
{
    MEMORYSTATUSEX ms{};
    ms.dwLength = sizeof(ms);
    if (!GlobalMemoryStatusEx(&ms)) {
        usedGb = totalGb = 0.f;
        return;
    }
    constexpr float kgb = 1024.f * 1024.f * 1024.f;
    totalGb = static_cast<float>(ms.ullTotalPhys) / kgb;
    usedGb  = totalGb - static_cast<float>(ms.ullAvailPhys) / kgb;
}

// ---------------------------------------------------------------------------
// LHM REST — Stage 1 placeholder
// ---------------------------------------------------------------------------
void SensorPoller::fetchLhmData()
{
    // TODO Stage 1: GET http://localhost:8085/data.json
    // Parse returned JSON tree to extract CPU/GPU temps and fan speeds.
    // Use QNetworkAccessManager asynchronously; connect reply->finished to parseLhmReply.
    // For now, set placeholder values so the UI has something to show.
    m_snapshot.cpuTemp = 0.f;
    m_snapshot.gpuLoad = 0.f;
    m_snapshot.gpuTemp = 0.f;
}

void SensorPoller::parseLhmReply(QNetworkReply * /*reply*/, SensorSnapshot & /*snap*/)
{
    // TODO Stage 1: implement JSON parsing
    // Example path in LHM JSON:
    //   Children[0] (motherboard) → Children[n] (CPU) → Children[m] (Temperatures) → ...
}
