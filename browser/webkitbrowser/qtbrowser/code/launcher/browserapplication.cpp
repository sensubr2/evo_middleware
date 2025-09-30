/*****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QT Browser
*  Task/Module Name    :  QT Browser Launcher
*  File Name           :  Browserapplication.cpp
*  Author              :
*
*  Description         : QT Browser Application Launcher
*
******************************************************************************/
#include <QPluginLoader>

#include <semaphore.h>
#include <errno.h>

#include "browserapplication.h"
#include "wkdebug.h"
#include "wkglue.h"
#include "wkcommon.h"
#include "wkcfg.h"
#ifdef FEATURE_NGBH_SUPPORT
#include "ngbhglue.h"
#endif
#include "EvoWebPlugin.h"
#include "EvoCluster.h"
#include "EvoUtils.h"
#include "EvoKeyEventHandler.h"
#ifdef FEATURE_HID_SUPPORT
#include "EvoDeviceEventHandler.h"
#endif
#include "EvoMainThread.h"
#include "EvoFile.h"

#ifdef WEBDRIVER_ACTIVATE
#include "EvoWebDriver.h"
#endif /* WEBDRIVER_ACTIVATE */
#include "browserconfig.h"

#define WK_DBG(x) WK_BROWSERAPP_DBG(x)

static sem_t launcherSyncSem;

static void memoryThresholdCallback(unsigned int totalBytes)
{
    WK_ENTRY_DBG();

    WK_DBG(("Memory threshold crossed ! Trying to recover. (totalBytes = %d, current thread = %p)", totalBytes, QThread::currentThread()));
    BrowserApplication::getInstance()->restart();

    WK_EXIT_DBG();
}

void initLauncherSyncSem()
{
    sem_init(&launcherSyncSem, 0/*shared across threads*/, 0);
}

int blockLauncherTask(int timeout)
{
    int status = 0;
    struct timespec timeToWait;

    if(timeout != -1)
    {
        clock_gettime(CLOCK_REALTIME, &timeToWait);
        timeToWait.tv_sec += timeout;
        while (sem_timedwait(&launcherSyncSem,&timeToWait) == -1) // Entry section
        {
            if(errno != EINTR)
            {
                WK_DBG(("Thread failed to lock semaphore\n"));
                status = -1;
                break;
            }
        }
    }
    else
    {
        // Infinite wait
        while (sem_wait(&launcherSyncSem) == -1) // Entry section
        {
            if(errno != EINTR)
            {
                WK_DBG(("Thread failed to lock semaphore\n"));
                status = -1;
                break;
            }
        }
    }

    return status;
}

void unblockLauncherTask()
{
    if (sem_post(&launcherSyncSem) == -1) // Exit section
        WK_DBG(("Thread failed to unlock semaphore\n"));
}

#ifndef ENABLE_QT5
// WebPopup: It is single-ton object similar to BrowserApplication.
static QObject* createWebPlugin()
{
    static EvoWebPlugin plugin;
    WK_DBG(("Getting EvoWebPlugin instance: %p", &plugin));
    return &plugin;
}
#endif /* !ENABLE_QT5 */

#ifdef ENABLE_QT5
static const char* webPluginMetaData()
{
    return "webPluginMetaData";
}
#endif /* ENABLE_QT5 */

BrowserApplication::BrowserApplication(int &argCount, char **argList)
    : QApplication(argCount, argList)
    , m_viewMgr(new EvoViewManager())
    , m_updateRequestTimer(this)
    , m_allowUpdateRequest(true)
{
    WK_ENTRY_DBG();

    // EvoKeyEventHandler instance should be created in Qt Main Thread.
    EvoKeyEventHandler::getInstance();
#ifdef FEATURE_HID_SUPPORT
    // EvoDeviceEventHandler instance should be created in Qt Main Thread.
    EvoDeviceEventHandler::getInstance();
#endif

    m_isTimerBasedRepaint = BrowserConfig::shared().isTimerBasedRepaint();
    if (m_isTimerBasedRepaint) {
        QObject::connect(&m_updateRequestTimer, SIGNAL(timeout()), this, SLOT(updateRequestTimeout()));
    }

    qRegisterMetaType<unsigned int>("unsigned int");

    /* Initialize Qt main thread callback handler */
    EvoMainThread::initialize();

    /* Custom signal slot to receive the Stop event from QT Context */
    connect(this, SIGNAL(sigPostStopEvent(unsigned int)), this,
            SLOT(slotReceiveStopEvent(unsigned int)), Qt::BlockingQueuedConnection);
    /* Custom signal slot to receive the Start event from QT Context */
    connect(this, SIGNAL(sigPostStartEvent(const QUrl&, unsigned int)), this,
            SLOT(slotReceiveStartEvent(const QUrl&, unsigned int)));
    /* Custom signal slot to receive the Show event from QT Context */
    connect(this, SIGNAL(sigPostShowEvent(unsigned int)), this, SLOT(slotReceiveShowEvent(unsigned int)));
    /* Custom signal slot to receive the Hide event from QT Context */
    connect(this, SIGNAL(sigPostHideEvent(unsigned int)), this, SLOT(slotReceiveHideEvent(unsigned int)));
    /* Custom signal slot for sending alive status from QT Context */
    connect(this, SIGNAL(sigUpdateAliveStatus()), this, SLOT(slotUpdateAliveStatus()));

    WK_EXIT_DBG();
}

BrowserApplication::~BrowserApplication()
{
    WK_ENTRY_DBG();
    /* This will never be called as we dont destruct the Browser Application */
    delete m_viewMgr;
    m_viewMgr = 0;
    WK_EXIT_DBG();
}

void BrowserApplication::receiverDestroyed(QObject* destroyedObject)
{
    WK_ENTRY_DBG();

    m_receiversMap.remove(destroyedObject);
    m_receivers.removeAll(destroyedObject);

    WK_DBG(("QObject is going to destroy m_receivers.count[%d] m_receiversMap.count[%d]",m_receivers.count(), m_receiversMap.count()));
    if (m_receivers.isEmpty()) {
        m_updateRequestTimer.stop();
        WK_DBG(("List is empty, stop update request timer"));;
    }

    WK_EXIT_DBG();
}

bool BrowserApplication::notify(QObject* receiver, QEvent* ev)
{
    bool eventAcceptStatus = false;
    // Over-ride the default implementation of update request and route the call via
    // timer inorder to achieve the same priority between TimerEvent & UpdateRequest.
    if (m_isTimerBasedRepaint && ev->type() == QEvent::UpdateRequest) {
        eventAcceptStatus = true;

        if (m_allowUpdateRequest && !m_updateRequestTimer.isActive()) {
            m_updateRequestTimer.start(0);
        }

        m_receivers.append(receiver);
        if (m_receiversMap.isEmpty() || !m_receiversMap[receiver]) {
            m_receiversMap[receiver] = receiver;
            WK_DBG(("New QObject requests updateEvent, add it to Map"));;
            // connect to destroyed signal.
            QObject::connect(receiver, SIGNAL(destroyed(QObject*)), this, SLOT(receiverDestroyed(QObject*)));
        }
    } else {
        eventAcceptStatus = QApplication::notify(receiver, ev);
    }

    return eventAcceptStatus;
}

void BrowserApplication::updateRequestTimeout()
{
    QEvent ev(QEvent::UpdateRequest);
    foreach (QObject* receiver, m_receivers) {
        QApplication::notify(receiver, &ev);
    }

    m_receivers.clear();
    m_updateRequestTimer.stop();
}

/* slot implementation to start the browser */
void BrowserApplication::slotReceiveStartEvent(const QUrl& url, unsigned int appHandle)
{
    WK_ENTRY_DBG();

    WKFILE_Initialize();
    wkMediaInit();

    if (m_viewMgr) {
        WK_DBG(("Starting New Application with appHandle : [%d]", appHandle));
        if (url.isValid()) {
            m_viewMgr->startApp(appHandle, url);
            // TODO: move this to common place during multiwebiview implementation
            applyGlobalSettings();
#ifdef FEATURE_HID_SUPPORT
            EvoDeviceEventHandler::getInstance().loadPlugins();
#endif
        } else {
            WK_ERROR_DBG(("invalid URL !!!"));
        }
    }

    WK_EXIT_DBG();
}

/* slot implementation to stop the browser */
void BrowserApplication::slotReceiveStopEvent(unsigned int appHandle)
{
    WK_ENTRY_DBG();

    wkMediaTerm();
    if (m_viewMgr) {
#ifdef FEATURE_HID_SUPPORT
        EvoDeviceEventHandler::getInstance().unloadPlugins();
#endif
        WK_DBG(("Stop Application called for appHandle : [%d]", appHandle));
        m_viewMgr->stopApp(appHandle);
    }

    WKFILE_Finalize();
    QWebSettings::clearMemoryCaches();
    // Clear Qt's pixmap cache.
    // TODO: In multi view framework it should be called only while terminating Graphics Client.
    QPixmapCache::clear();
    WK_DBG(("Exiting by holding [%d] Pixmap Memory allocations of size [%lu] bytes",
        WKGLUE_GetPixmapMemoryUsageCounter(), WKGLUE_GetPixmapMemoryUsageSize()));

    WK_EXIT_DBG();
}

void BrowserApplication::slotReceiveShowEvent(unsigned int appHandle)
{
    WK_ENTRY_DBG();

    if (m_viewMgr) {
        WK_DBG(("Show Application called for appHandle : [%d]", appHandle));
        m_viewMgr->showApp(appHandle);
    }

    WK_EXIT_DBG();
}

void BrowserApplication::slotReceiveHideEvent(unsigned int appHandle)
{
    WK_ENTRY_DBG();

    if (m_viewMgr) {
        WK_DBG(("Hide Application called for appHandle : [%d]", appHandle));
        m_viewMgr->hideApp(appHandle);
    }

    WK_EXIT_DBG();
}

/* slot implementation to update alive status to Process Monitor thread */
void BrowserApplication::slotUpdateAliveStatus()
{
    WK_ENTRY_DBG();
    updateWebKitBrowserAliveStatus();
    WK_EXIT_DBG();
}

/* Method to get the Browserapplication class instance */
BrowserApplication* BrowserApplication::getInstance()
{
    WK_ENTRY_DBG();

    static BrowserApplication *browserApplication;
    if (!browserApplication) {
        char *argv[] = {const_cast<char*>("QTBrowser"), const_cast<char*>("-platform"), 0, 0};
        argv[2] = WKGLUE_GetPlatform();
        if (!argv[2]) {
            WK_DBG(("QTGLUE_GetPlatform failed"));
        } else {
            int argc = EVO_UTIL_ARRAY_SIZE(argv);
            browserApplication = new BrowserApplication(argc, argv);
            if (browserApplication) {
                browserApplication->setQuitOnLastWindowClosed(false);
                browserApplication->m_isBrowserAlive = false;
            }
        }
    }

    WK_EXIT_DBG();
    return browserApplication;
}

/* Method to start the QT Application (QT's event loop), this method needs
 * to be called from a thread (dedicated for the browser) as this method
 * will not return
 */
int BrowserApplication::init()
{
    WK_ENTRY_DBG();

    setApplicationName(BrowserConfig::shared().getBrowserName());
    setOrganizationName(BrowserConfig::shared().getOrganizationName());

    // Intialize Injectables & Clusters
    EvoCluster::init();

    WKGLUE_SetMemoryThreshold(WEBKIT_BROWSER_MEMORY_THRESHOLD_MAX_BYTES, WEBKIT_BROWSER_MEMORY_THRESHOLD_TRIGGER_TIME, memoryThresholdCallback);
    // Register WebPopup plugin.
#ifdef ENABLE_QT5
/* TODO: faced crash issue with plugin registration */
#if 0
    QStaticPlugin qPlugin = {0};

    qPlugin.instance = createWebPlugin;
    qPlugin.metaData = webPluginMetaData;
    qRegisterStaticPluginFunction(qPlugin);
#endif /* #if 0 */
#else
    qRegisterStaticPluginInstanceFunction(createWebPlugin);
#endif /* ENABLE_QT5 */

#ifdef FEATURE_NGBH_SUPPORT
    WKIDL_Init();
    WK_DBG(("IDL Init done"));
#endif

    WK_DBG(("init() calling QApplication::exec()"));
    unblockLauncherTask();

#ifdef WEBDRIVER_ACTIVATE
    EvoWebDriver::create();
#endif /* WEBDRIVER_ACTIVATE */

    exec();

    WK_EXIT_DBG();

    return 1;
}

/* Stop and terminates the browser */
int BrowserApplication::stop(unsigned int appHandle)
{
    int retVal = 1;

    WK_ENTRY_DBG();

    if (BrowserConfig::shared().isMultiAppEnabled() || m_isBrowserAlive) {
        WK_DBG(("stop(): calling postStopEvent()"));
        sigPostStopEvent(appHandle);
        m_isBrowserAlive = false;
        retVal = 0;

#ifdef FEATURE_NGBH_SUPPORT
        WKIDL_Stop();
        WK_DBG(("IDL Stop done"));
#endif
    } else {
        WK_ERROR_DBG(("stop() is called when the browser is not alive"));
    }

    WK_EXIT_DBG();

    return retVal;
}

/* Starts the new browser session with the specified URL */
int BrowserApplication::start(char *launchUrl, unsigned int appHandle)
{
    int retVal = 1;

    WK_ENTRY_DBG();

    if (BrowserConfig::shared().isMultiAppEnabled() || !m_isBrowserAlive) {
        const QUrl& url = QUrl(QLatin1String(launchUrl));
        WK_DBG(("start(): calling postStartEvent()"));
        sigPostStartEvent(url, appHandle);
        m_isBrowserAlive = true;
        retVal = 0;

#ifdef FEATURE_NGBH_SUPPORT
        WKIDL_Start();
        WK_DBG(("IDL Start done"));
#endif
    } else {
        WK_ERROR_DBG(("start() is called when the browser is already running"));
    }

    WK_EXIT_DBG();

    return retVal;
}

int BrowserApplication::show(unsigned int appHandle)
{
    WK_ENTRY_DBG();

    sigPostShowEvent(appHandle);

    WK_EXIT_DBG();
    return 0;
}

int BrowserApplication::hide(unsigned int appHandle)
{
    WK_ENTRY_DBG();

    sigPostHideEvent(appHandle);

    WK_EXIT_DBG();
    return 0;
}

void BrowserApplication::applyGlobalSettings()
{
    WK_ENTRY_DBG();

    QWebSettings::globalSettings()->setAttribute(QWebSettings::SpatialNavigationEnabled, true);
    QWebSettings::globalSettings()->setAttribute(QWebSettings::AcceleratedCompositingEnabled, BrowserConfig::shared().isAcceleratedCompositionEnabled());

    /* ULive02398313 : [Security Requirement For Webkit] Implementation of an Agent/Daemon to remove 
       Local Storage Data using LRU algorithm [Pending]: Fix Me*/
    if (BrowserConfig::shared().isLocalStorageEnabled()) {
        QWebSettings::globalSettings()->setAttribute(QWebSettings::LocalStorageEnabled, true);
        QWebSettings::globalSettings()->setAttribute(QWebSettings::LocalStorageDatabaseEnabled, true);
        QWebSettings::globalSettings()->setLocalStoragePath(BrowserConfig::shared().getPersistentStoragePath());
    }

    if (BrowserConfig::shared().isOfflineAppCacheEnabled()) {
        QWebSettings::globalSettings()->setAttribute(QWebSettings::OfflineWebApplicationCacheEnabled,
                                                     true);

        QWebSettings::setOfflineWebApplicationCachePath(BrowserConfig::shared().getPersistentStoragePath());

        /* Default appcache quota is maximum of long long int value to override we need to use below api.
         * Every start we should not call this api. if we call then qt will delete all the cached contents.
         * only once we need to call this api */
        /* cached content will store in ApplicationCache.db file */
        if (!QFile::exists( BrowserConfig::shared().getPersistentStoragePath() + QLatin1String("ApplicationCache.db"))) {
            WK_DBG(("applyGlobalSettings(): ApplicationCache file not exist"));
            QWebSettings::setOfflineWebApplicationCacheQuota(BrowserConfig::shared().getOfflineAppCacheSize());
        } else {
            WK_DBG(("applyGlobalSettings(): ApplicationCache file exist"));
        }
    }

    // Set default fonts
    QString defaultFontFamily = BrowserConfig::shared().getDefaultFontFamily();
    if(!defaultFontFamily.isEmpty()) {
        QWebSettings::globalSettings()->setFontFamily(QWebSettings::StandardFont, defaultFontFamily);
        QWebSettings::globalSettings()->setFontFamily(QWebSettings::FixedFont, defaultFontFamily);
        QWebSettings::globalSettings()->setFontFamily(QWebSettings::SerifFont, defaultFontFamily);
        QWebSettings::globalSettings()->setFontFamily(QWebSettings::SansSerifFont, defaultFontFamily);
        QWebSettings::globalSettings()->setFontFamily(QWebSettings::CursiveFont, defaultFontFamily);
        QWebSettings::globalSettings()->setFontFamily(QWebSettings::FantasyFont, defaultFontFamily);
    }

    // Set WebKit cache size
    QWebSettings::globalSettings()->setObjectCacheCapacities(0, WEBKIT_BROWSER_TOTAL_CACHE_CAPACITY, WEBKIT_BROWSER_TOTAL_CACHE_CAPACITY);

    WK_EXIT_DBG();
}

EvoViewManager* BrowserApplication::viewManager()
{
    return m_viewMgr;
}

void BrowserApplication::restart()
{
    WK_ENTRY_DBG();
    QMetaObject::invokeMethod(this, "restartImpl", Qt::QueuedConnection);
    WK_EXIT_DBG();
}

void BrowserApplication::updateAliveStatus()
{
    WK_ENTRY_DBG();
    /* Emits the signal to update alive status to Process Monitor thread  */
    sigUpdateAliveStatus();
    WK_EXIT_DBG();
}

void BrowserApplication::allowUpdateRequest()
{
    WK_ENTRY_DBG();

    m_allowUpdateRequest = true;
    if (!m_updateRequestTimer.isActive()) {
        m_updateRequestTimer.start(0);
    }

    WK_EXIT_DBG();
}

void BrowserApplication::disallowUpdateRequest()
{
    WK_ENTRY_DBG();

    m_allowUpdateRequest = false;
    if (m_updateRequestTimer.isActive()) {
        m_updateRequestTimer.stop();
    }

    WK_EXIT_DBG();
}

/* Restarts the new browser session with the default URL */
void BrowserApplication::restartImpl()
{
    QTGLUE_MemoryInstrumentation_t memInfo;
    int totalUsage = 0;

    WK_ENTRY_DBG();

    WKGLUE_GetMemoryUsageInfo(&memInfo);
    totalUsage = memInfo.mallocBytes + memInfo.osallocBytes + memInfo.gfxallocBytes;
    WK_DBG(("Memory status - (mallocBytes = %d, osallocBytes = %d, gfxallocBytes = %d, totalUsage = %d)", memInfo.mallocBytes, memInfo.osallocBytes, memInfo.gfxallocBytes, totalUsage));

    QWebSettings::clearMemoryCaches();
    WKGLUE_GetMemoryUsageInfo(&memInfo);
    totalUsage = memInfo.mallocBytes + memInfo.osallocBytes + memInfo.gfxallocBytes;
    WK_DBG(("Memory status after clearing memory caches - (mallocBytes = %d, osallocBytes = %d, gfxallocBytes = %d, totalUsage = %d)", memInfo.mallocBytes, memInfo.osallocBytes, memInfo.gfxallocBytes, totalUsage));

    /* TODO - Try to restart browser by a different logic
     * Currently just exit the browser if still not enough memory
     */
    if (totalUsage > WEBKIT_BROWSER_MEMORY_THRESHOLD_MAX_BYTES) {
        WK_ERROR_DBG(("Total memory usage is %d and higher than threshold ! Stopping browser.", totalUsage));
        WKENGINIT_Exit(WK_EXIT_STATE_CURRENT);
    } else {
        WK_DBG(("Got enough memory now ! Browser restored."));
    }

    WK_EXIT_DBG();
}

#include "moc_browserapplication.cpp"
