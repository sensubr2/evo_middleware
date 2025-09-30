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

#ifdef __cplusplus
extern "C" {    /* AR: Workaround as core & Appengine headers dont have C++ guard */
#endif

/*  System common headers  */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apiinit.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apievent.h"
#include "apigfx.h"
#include "apidlddg.h"
#include "apirtc.h"
#include "apimodem.h"
#include "api_dvci.h"
#include "davinciapi_type.h"
#include "davinciapi.h"
#include "apiscrmn.h"
#include "apioig.h"
#include "apierror.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apidld.h"
#include "locator.h"
#include "apicontext.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "appevent.h"
#include "states.h"
#include "memcfg.h"
#include "transportstream.h"
#include "storage.h"
#include "system.h"

/* DV3 headers */
#include "davinciapi.h"
#include "api_dvci.h"

/* AppManager headers */
#include "appmgr.h"

#ifdef __cplusplus
}               /* AR: Workaround as core & Appengine headers dont have C++ guard */
#endif

/* Webkit browser headers */
#include "browserconfig.h"
#include "wkcfg.h"
#include "wkcommon.h"
#include "wkglue.h"
#include "wkengine.h"
#include "wkdebug.h"
#include "EvoUtils.h"
#include "EvoFile.h"

#define WK_DBG(x) WK_CONFIG_DBG(x)


/* Below define is commented, since it is moved into wkcfg.h */
/* #define WEBKIT_BROWSER_COOKIE_FILE_NAME  "cookie.dat" */

BrowserConfig& BrowserConfig::shared()
{
    static BrowserConfig *obj = new BrowserConfig();
    return *obj;
}

BrowserConfig::BrowserConfig()
{
    WK_ENTRY_DBG(("Constructor"));
    if (m_whitelistUrls.isEmpty()) {
        const char* urlList[] = WEBKIT_BROWSER_ALLOWED_URL_LIST;

        for(int loopCounter = 0; loopCounter < EVO_UTIL_ARRAY_SIZE(urlList); loopCounter++) {
            if (urlList[loopCounter]) {
                WK_DBG(("Whitelist URLs <%d> <%s>\n", loopCounter+1, qPrintable(QLatin1String(urlList[loopCounter]))));
                m_whitelistUrls.append(QUrl(QLatin1String(urlList[loopCounter])));
            }
        }
    }
    WK_EXIT_DBG(("Constructor"));
}

BrowserConfig::~BrowserConfig()
{
    WK_ENTRY_DBG(("Destructor"));
    WK_EXIT_DBG(("Destructor"));
}

QString BrowserConfig::getBrowserName()
{
    WK_DBG((" --> %s", WEBKIT_BROWSER_APP_NAME));
    return QLatin1String(WEBKIT_BROWSER_APP_NAME);
}

QString BrowserConfig::getDeviceName()
{
    WK_DBG((" --> %s", WEBKIT_BROWSER_DEVICE_NAME_FOR_USER_AGENT));
    return QLatin1String(WEBKIT_BROWSER_DEVICE_NAME_FOR_USER_AGENT);
}

QString BrowserConfig::getOrganizationName()
{
    WK_DBG((" --> %s", WEBKIT_BROWSER_ORGANIZATION_NAME));
    return QLatin1String(WEBKIT_BROWSER_ORGANIZATION_NAME);
}

QRect BrowserConfig::getGeometry() const
{
    unsigned int height = 0;
    unsigned int width = 0;

    WKGLUE_GetPlatformScreenResolution(&width, &height);
    WK_DBG((" --> x[%d], y[%d], w[%d], h[%d]", 0, 0, width, height));

    return QRect(0, 0, width, height);
}

bool BrowserConfig::isScrollbarEnabled()
{
    bool retVal = WEBKIT_BROWSER_ENABLE_SCROLL_BAR ? true : false;

    WK_DBG((" --> %d", retVal));
    return retVal;
}

bool BrowserConfig::isProgressIconEnabled()
{
    bool retVal = WEBKIT_BROWSER_ENABLE_PROGRESS_ICON ? true : false;

    WK_DBG((" --> %d", retVal));
    return retVal;
}

bool BrowserConfig::isBackgroundTransparent()
{
    bool retVal;

    const char * whiteBackground = getenv("QT_WHITE_BACKGROUND");
    if (whiteBackground) {
        retVal = whiteBackground[0] == '0' ? true: false;
    } else {
        /* AR: Get the background transparency info from AppManager
         * Currently, its not being supported by AppManager., later it
         * can be supported, AppManager can set transparent BG for iTV, EGP
         * or VOD applications, and set BG for other web pages.
         * Until that we launch all application in transparent mode, unless
         * it is not overidden by the QT_WHITE_BACKGROUND env variable
         */
        retVal = WEBKIT_BROWSER_TRANSPARENT_BACKGROUND ? true : false;
    }

    WK_DBG((" --> %d", retVal));
    return retVal;
}

QString BrowserConfig::getProgressIconUrl()
{
    return QLatin1String(WEBKIT_BROWSER_PROGRESS_ICON_URL);
}

QNetworkProxy BrowserConfig::getHttpProxy()
{
    QNetworkProxy proxy(QNetworkProxy::HttpProxy);
    const char* httpProxy = getenv("http_proxy");
    // For Qt setting http proxy handles both http:// & https://.
    if (!httpProxy) {
        // Handle the edge case,
        httpProxy = getenv("https_proxy");
    }

    if (httpProxy) {
        // Use QUrl to parse the value from http_proxy/https_proxy env. var.
        QUrl proxyUrl(QString::fromLatin1(httpProxy));
        proxy.setHostName(proxyUrl.host());
        proxy.setPort(proxyUrl.port());
    } else {
        // Developer didn't set any proxy, get from AppEngine.
        ENG_PROXY_SETTING proxy_setting = {{0},0,0};
        if (OK == ENGAPISystemGetProxyServerSetting(&proxy_setting)) {
            proxy.setHostName(QString::fromLatin1(reinterpret_cast<char*>(&proxy_setting.server_domain[0])));
            proxy.setPort(static_cast<quint16>(proxy_setting.port));
        } else {
            proxy = QNetworkProxy::NoProxy;
        }
    }

    WK_DBG((" --> Host[%s], port[%d]",
                                qPrintable(proxy.hostName()), proxy.port()));
    return proxy;
}

QString BrowserConfig::getDefaultStyleSheetUrl()
{
    WK_DBG((" --> %s", WEBKIT_BROWSER_DEFAULT_STYLE_SHEET));

    return QLatin1String(WEBKIT_BROWSER_DEFAULT_STYLE_SHEET);
}

QString BrowserConfig::getCookieFileName()
{
    WK_DBG((" --> %s", WEBKIT_BROWSER_COOKIE_FILE_NAME));

    return QLatin1String(WEBKIT_BROWSER_COOKIE_FILE_NAME);
}

int BrowserConfig::getMaximumNumOfDomainsForSavingCookie()
{
    WK_DBG((" --> %d", WEBKIT_BROWSER_MAX_NUM_OF_DOMAINS_FOR_SAVING_COOKIE));

    return WEBKIT_BROWSER_MAX_NUM_OF_DOMAINS_FOR_SAVING_COOKIE;
}

int BrowserConfig::getMaximumNumOfCookiesPerDomain()
{
    WK_DBG((" --> %d", WEBKIT_BROWSER_MAX_NUM_OF_COOKIE_PER_DOMAIN));

    return WEBKIT_BROWSER_MAX_NUM_OF_COOKIE_PER_DOMAIN;
}

int BrowserConfig::getCookieWriteInterval()
{
    WK_DBG((" --> %d", WEBKIT_BROWSER_COOKIE_WRITE_INTERVAL));

    return WEBKIT_BROWSER_COOKIE_WRITE_INTERVAL;
}

int BrowserConfig::getMaximumPagesToCache()
{
    WK_DBG((" --> %d", WEBKIT_BROWSER_MAX_PAGES_TO_CACHE));

    return WEBKIT_BROWSER_MAX_PAGES_TO_CACHE;
}

const QUrl& BrowserConfig::getErrorPageUrl()
{
    WK_DBG((" --> %s", WEBKIT_BROWSER_ERROR_PAGE_URL));

    if (m_errorPageUrl.isEmpty()) {
        m_errorPageUrl = QUrl(QLatin1String(WEBKIT_BROWSER_ERROR_PAGE_URL));
    }

    return m_errorPageUrl;
}


int BrowserConfig::getRemoteInspectorPort() const
{
    int port;
#if defined(WEBKIT_BROWSER_REMOTE_INSPECTOR_PORT) && WEBKIT_BROWSER_REMOTE_INSPECTOR_PORT
    port = WEBKIT_BROWSER_REMOTE_INSPECTOR_PORT;
#else
    port = 0;
#endif
    // Reusing the same env name from MiniBrowser!
    const char *var = getenv("QTWEBKIT_INSPECTOR_SERVER");
    if (var)
        port = atoi(var);

    WK_DBG((" --> %d", port));

    return port;
}

QUrl BrowserConfig::getVirtualKeyboardUrl() const
{
    const char* url = getenv("VIRTUAL_KEYBOARD_URL");

#ifdef WEBKIT_BROWSER_VIRTUAL_KEYBOARD_URL
    if (!url) {
        url = WEBKIT_BROWSER_VIRTUAL_KEYBOARD_URL;
    }
#endif /* WEBKIT_BROWSER_VIRTUAL_KEYBOARD_URL */

    if (!url) {
        // data url to show the error
        url = "data:text/html,<body onload='me.bounds={x:0,y:0,width:200,height:200};' bgcolor='white'>No Keyboard Url Specificed :(. Try to set the one using KEYBOARD_URL env variable</body>";
    }

    WK_DBG((" --> %s", url));
    return QUrl(QLatin1String(url));
}

QRect BrowserConfig::getVirtualKeyboardGeometry() const
{
    const char* geometryAsString = getenv("VIRTUAL_KEYBOARD_GEOMETRY");

#ifdef WEBKIT_BROWSER_VIRTUAL_KEYBOARD_GEOMETRY
    if (!geometryAsString) {
        geometryAsString = WEBKIT_BROWSER_VIRTUAL_KEYBOARD_GEOMETRY;
    }
#endif /* WEBKIT_BROWSER_VIRTUAL_KEYBOARD_GEOMETRY */

    QRect geometry;
    if (geometryAsString) {
        int x, y, width, height;
        int inputCount = sscanf(geometryAsString, "x=%d:y=%d:width=%d:height=%d", &x, &y, &width, &height);
        if (inputCount == 4) {
            geometry = QRect(x, y, width, height);
        } else {
            geometry = getGeometry(); //fallback to browser size
        }

    } else {
        geometry = getGeometry(); //fallback to browser size
    }

    WK_DBG((" --> (%d,%d %dx%d)", geometry.x(), geometry.y(), geometry.width(), geometry.height()));
    return geometry;
}

QString BrowserConfig::getSSLCertificatesPath() const
{
    int count  = 0;
    QString path (QLatin1String(WEBKIT_BROWSER_PERSISTENT_STORAGE_PATH));
    QString childDirPath (QLatin1String(WEBKIT_BROWSER_CERT_STORAGE_CHILD_DIR_NAME));
    path.append(childDirPath);
    QDir dir(path);
    if (!dir.exists()) {
        WK_DBG(("directory doesnt exist \n"));
        path = WEBKIT_BROWSER_SSL_CERTIFICATES_PATH;
    }
    else {
        /* Downloaded certificate path /mnt/flash/APPCERT/certs/*/
        dir.setFilter(QDir::Dirs | QDir::NoDot | QDir::NoDotDot);
        QDirIterator it(dir, QDirIterator::Subdirectories);
        while(it.hasNext()) {
             path = it.next();
             count++;
        }
        if(count > 0) {
             path.append("/*.*");
        }
        else {
             path = WEBKIT_BROWSER_SSL_CERTIFICATES_PATH;
        }
    }
    WK_DBG((" Cert path %s  \n",qPrintable(path)));
    return path;
}

/* To enable/disable timer based repainting */
bool BrowserConfig::isTimerBasedRepaint() const
{
    bool retVal;
    const char * timerBasedRepaint = getenv("QT_TIMER_BASED_REPAINT");
    if (timerBasedRepaint) {
        retVal = timerBasedRepaint[0] == '0' ? false: true;
    } else {
        retVal = WEBKIT_BROWSER_ENABLE_TIMER_BASED_REPAINT ? true : false;
    }

    WK_DBG((" --> %s", retVal ? "true" : "false"));
    return retVal;
}

QString BrowserConfig::getDefaultFontFamily() const
{
    const char* fontFamily = getenv("DEFAULT_FONT_FAMILY");

#ifdef WEBKIT_BROWSER_DEFAULT_FONT_FAMILY
    if (!fontFamily) {
        fontFamily = WEBKIT_BROWSER_DEFAULT_FONT_FAMILY;
    }
#endif /* WEBKIT_BROWSER_DEFAULT_FONT_FAMILY */

    WK_DBG((" --> %s", fontFamily));
    return QLatin1String(fontFamily);
}

bool BrowserConfig::isNativeLoadingIcon() const
{
    bool retVal;
    const char *nativeLoadingIcon = getenv("NATIVE_LOADING_ICON");

    if (nativeLoadingIcon) {
        retVal = nativeLoadingIcon[0] == '0' ? false : true;
    } else {
        retVal = WEBKIT_BROWSER_ENABLE_NATIVE_LOADING_ICON ? true : false;
    }

    WK_DBG((" --> %s", retVal ? "true" : "false"));
    return retVal;
}

bool BrowserConfig::isMemoryProfileEnabled() const
{
    bool retVal;
    const char *memInfo = getenv("QT_MEMORY_PROFILE_JSAPI");

    if (memInfo) {
        retVal = memInfo[0] == '0' ? false : true;
    } else {
        retVal = WEBKIT_BROWSER_ENABLE_MEMORY_PROFILE_JSAPI ? true : false;
    }

    WK_DBG((" --> %s", retVal ? "true" : "false"));
    return retVal;
}

bool BrowserConfig::isFileAllowedForDirectAccess(const QUrl &url)
{
    if (m_pathList.isEmpty()) {
        const char* pathList[] = WEBKIT_BROWSER_ALLOWED_DIRECT_ACCESS_PATHS;
        for(int i = 0; i < EVO_UTIL_ARRAY_SIZE(pathList); i++) {
            if (pathList[i]) {
                m_pathList.append(QUrl(QLatin1String(pathList[i])));
            }
        }
    }

    bool accessAllowed = false;
    for (int i = 0; i < m_pathList.size(); i++) {
        WK_DBG((" --> size(%u) index(%u) path(%s)", m_pathList.size(), i, qPrintable(m_pathList.at(i).toString())));
        if (url.path().startsWith(m_pathList.at(i).path())) {
            accessAllowed = true;
            break;
        }
    }

    return accessAllowed;
}

bool BrowserConfig::isDrawAtOnce() const
{
    bool retVal;
    const char *drawAtOnce = getenv("QT_DRAW_AT_ONCE");

    if (drawAtOnce) {
        retVal = drawAtOnce[0] == '0' ? false : true;
    } else {
        retVal = WEBKIT_BROWSER_ENABLE_DRAW_AT_ONCE ? true : false;
    }

    WK_DBG((" --> %s", retVal ? "true" : "false"));
    return retVal;
}

int BrowserConfig::getDrawAtOnceTimeout() const
{
    int retVal = qgetenv("QT_DRAW_AT_ONCE_TIMEOUT").toInt();

    if (retVal <= 0) {
        retVal = WEBKIT_BROWSER_DRAW_AT_ONCE_TIMEOUT;
    }

    WK_DBG((" --> %d", retVal));
    return retVal;
}

bool BrowserConfig::isGraphicsViewEnabled() const
{
    bool retVal = false;
#ifdef ENABLE_QT5
    retVal = true;
#else
    retVal = WEBKIT_BROWSER_USE_GRAPHICS_WEBVIEW? true : false;
#endif

    WK_DBG((" --> %s", retVal ? "true" : "false"));
    return retVal;
}

bool BrowserConfig::isMultiAppEnabled() const
{
    bool retVal = false;

#ifdef ENABLE_MULTIAPP
    retVal = true;
#endif

    return retVal;
}

bool BrowserConfig::isOfflineAppCacheEnabled() const
{
    const char *offlineAppCache = getenv("QT_OFFLINE_APP_CACHE");
    bool retVal = false;

    if (offlineAppCache) {
        retVal = offlineAppCache[0] == '1';
    } else {
        retVal = WEBKIT_BROWSER_ENABLE_OFFLINE_APP_CACHE == TRUE;
    }

    WK_DBG((" --> %s", retVal ? "true" : "false"));
    return retVal;
}

qint64 BrowserConfig::getOfflineAppCacheSize() const
{
    WK_DBG((" --> %lld", WEBKIT_BROWSER_OFFLINE_APP_CACHE_SIZE));

    return WEBKIT_BROWSER_OFFLINE_APP_CACHE_SIZE;
}

QString BrowserConfig::getPersistentStoragePath() const
{
    QString path (QLatin1String(WEBKIT_BROWSER_PERSISTENT_STORAGE_PATH));
    QString rootDirPath (QLatin1String(WEBKIT_BROWSER_PERSISTENT_STORAGE_ROOT_DIR_NAME));
    QString childDirPath (QLatin1String(WEBKIT_BROWSER_PERSISTENT_STORAGE_CHILD_DIR_NAME) + QLatin1String("/"));

    path.append(rootDirPath);

    if (!path.endsWith(QLatin1Char('/'))) {
        path.append(QLatin1Char('/'));
    }

    path.append(childDirPath);

    WK_DBG((" --> %s", qPrintable(path)));

    return path;
}

bool BrowserConfig::isUrlAllowedToAccess(const QUrl &url)
{
    bool accessAllowed = false;
    QString urlString = url.toString();

    if (m_whitelistUrls.isEmpty()) {
        return true;
    }

    for (int loopCounter = 0; loopCounter < m_whitelistUrls.size(); loopCounter++) {
        if (urlString.startsWith(m_whitelistUrls.at(loopCounter).toString(), Qt::CaseInsensitive)) {
            accessAllowed = true;
            break;
        }
    }
    if (!accessAllowed &&
        /* By default giving access for dvb://, dsmcc:// and file:/ */
        (urlString.startsWith(QLatin1String(DVB_LOWER_CASE_IDENTIFIER)) ||
        urlString.startsWith(QLatin1String(DSMCC_LOWER_CASE_IDENTIFIER)) ||
        url.isLocalFile())) {
        accessAllowed = true;
    }

#ifdef WEBDRIVER_ACTIVATE
    accessAllowed = true;
#endif /* WEBDRIVER_ACTIVATE */

    WK_DBG(("WHITELIST:: Given URL <%s> is %s to load", qPrintable(urlString),
        (accessAllowed ? "Allowed" : "Not Allowed")));

    return accessAllowed;
}

QString BrowserConfig::getCurrentISO639Language()
{
    ISO639 iso639Language;
    QString errorPageLang (QLatin1String(WEBKIT_ERROR_PAGE_DEFAULT_LANGUAGE));

    if (OK == APPMGRGetISO639Language(&iso639Language)) {
        errorPageLang[0] = QLatin1Char(iso639Language.lang[0]);
        errorPageLang[1] = QLatin1Char(iso639Language.lang[1]);
        errorPageLang[2] = QLatin1Char(iso639Language.lang[2]);

        WK_DBG(("Current Box ISO639 LANG<%s>", iso639Language.lang));
    }

    return errorPageLang;
}

QStringList BrowserConfig::getAdditionalMimeTypesSupported() const
{
    QString str(QLatin1String(WEBKIT_BROWSER_ADDITIONAL_MIME_TYPES_SUPPORTED));
    QStringList list;
    list = str.split(QRegExp("\\s+"));
    return list;
}

QStringList BrowserConfig::getAdditionalCodecsSupported() const
{
    QString str(QLatin1String(WEBKIT_BROWSER_ADDITIONAL_CODECS_SUPPORTED));
    QStringList list;
    list = str.split(QRegExp("\\s+"));
    return list;
}

bool BrowserConfig::isCursorKeyHandlingEnabled() const
{
    const char *cursorKeyHandling = getenv("QT_CURSOR_KEY_HANDING");
    bool retVal = false;

    if (cursorKeyHandling) {
        retVal = cursorKeyHandling[0] == '0' ? false : true;
    } else {
        retVal = WEBKIT_BROWSER_ENABLE_CURSOR_KEY_HANDING ? true : false;
    }

    WK_DBG((" --> %d", retVal));
    return retVal;
}

bool BrowserConfig::isKeyboardKeyHandlingEnabled() const
{
    const char *keyboardKeyHandling = getenv("QT_KEYBOARD_KEY_HANDING");
    bool retVal = false;

    if (keyboardKeyHandling) {
        retVal = keyboardKeyHandling[0] == '0' ? false : true;
    } else {
        retVal = WEBKIT_BROWSER_ENABLE_KEYBOARD_KEY_HANDING ? true : false;
    }

    WK_DBG((" --> %d", retVal));
    return retVal;
}

bool BrowserConfig::isLocalStorageEnabled() const
{
    const char *localStorage = getenv("QT_LOCAL_STORAGE");
    bool retVal = false;

    if (localStorage) {
        retVal = localStorage[0] != '0';
    } else {
        retVal = WEBKIT_BROWSER_ENABLE_LOCAL_STORAGE;
    }

    WK_DBG((" --> %d", retVal));
    return retVal;
}

bool BrowserConfig::isAcceleratedCompositionEnabled() const
{
    const char *acceleratedComposition = getenv("QT_ACCELERATED_COMPOSITION");
    bool retVal = false;

    if (acceleratedComposition) {
        retVal = acceleratedComposition[0] != '0';
    } else {
        retVal = WEBKIT_BROWSER_ACCELERATED_COMPOSITION;
    }

    WK_DBG((" --> %d", retVal));
    return retVal;
}

bool BrowserConfig::isFlashSyncWriteEnabled() const
{
    const char *syncWrite = getenv("QT_FLASH_SYNC_WRITE");
    bool retVal = false;

    if (syncWrite) {
        retVal = syncWrite[0] != '0';
    } else {
        retVal = WEBKIT_BROWSER_ENABLE_SYNC_WRITE_TO_FLASH;
    }

    WK_DBG((" --> %d", retVal));
    return retVal;
}

bool BrowserConfig::isVolumeControlAllowedByApps()
{
    bool retVal = WEBKIT_VOLUME_CONTROL_ALLOWED_BY_APPS ? true : false;

    WK_DBG((" --> %d", retVal));
    return retVal;
}


