/*****************************************************************************
*  Copyright (c) 2014  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  Cookies
*  File Name           :  qndsnetworkcookiejar.cpp
*  Author              :  prashanth
*
*  Description         : sets and saves cookies(persistent) to disk
*
******************************************************************************/
/* C Headers */
extern "C" {
#include "type.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "apitype.h"
#include "apigui.h"
#include "api_ffs.h"
#include "wkengine.h"
#include "wkcommon.h"
#include "wkglue.h"
#include "wkmemory.h"
#include "wkdebug.h"
#include "wkstrutil.h"
}
#include <unistd.h>
#include "EvoFile.h"
#include "qndsnetworkcookiejar.h"
#include "browserconfig.h"
#include "wkcfg.h"

#include "QtCore/qurl.h"
#include "QtCore/qdatetime.h"
#if QT_VERSION >= QT_VERSION_CHECK(5, 0, 0)
#include <QStandardPaths>
#else
#include <QDesktopServices>
#endif
#include <QDir>
#include <QTextStream>

#define WK_DBG(x) WK_COOKIE_DBG(x)

/* #define COOKIES_FFS_IMPL */
/* Default enabled the COOKIES_LINUX_FILE_IMPL as per security requirement */
#define COOKIES_LINUX_FILE_IMPL
//#define DEBUG_COOKIE_LOAD

/*Enable this to print all the cookies(session & persistent) present in the CookieMap
 #define WK_DBG_COOKIES
*/

#if defined(COOKIES_LINUX_FILE_IMPL) && defined(COOKIES_FFS_IMPL)
#error "COOKIES_LINUX_FILE_IMPL & COOKIES_FFS_IMPL should not be defined"
#endif
#if !defined(COOKIES_LINUX_FILE_IMPL) && !defined(COOKIES_FFS_IMPL)
#error "Any one of COOKIES_LINUX_FILE_IMPL or COOKIES_FFS_IMPL should be defined"
#endif

#define INCR_COOKIE_COUNT(cookie)                                       \
                    if (!cookie.isSessionCookie())                      \
                        m_cookiePersistCount[cookie.domain()] += 1;

#define DECR_COOKIE_COUNT(cookie)                                       \
                    if (!cookie.isSessionCookie())                      \
                        m_cookiePersistCount[cookie.domain()] -= 1;

extern bool qIsEffectiveTLD(const QString &domain);
static bool isValidCookie(const QUrl& url, QNetworkCookie& cookie, bool& isDeleteCookie);
static bool validateForParentPath(QString path, QString reference);
static bool validateForParentDomain(QString domain, QString reference);
static void getValidCookieListToSend(QList<QNetworkCookie>& cookieList,const QUrl& url,
                    const QMap<QString, QList<QNetworkCookie> >& cookieMap);
static bool isCookieExpired(const QNetworkCookie& cookie);

QNDSNetworkCookieJar::QNDSNetworkCookieJar(QObject* derivedParent)
    : QNetworkCookieJar(derivedParent)
    , m_storageEnabled(false)
    , m_autoSaveEnabled(false)
    , m_timer(NULL)
{
    int autoSaveTimer = BrowserConfig::shared().getCookieWriteInterval();

    WK_ENTRY_DBG();

    if (autoSaveTimer > 0)
        m_autoSaveEnabled = true;

    // We use a timer for the real disk write to avoid multiple IO
    // syscalls in sequence (when loading pages which set multiple cookies).

    if (m_autoSaveEnabled) {
        if (m_timer == NULL)
            m_timer = new QTimer();

        if (m_timer) {
            m_timer->setInterval(autoSaveTimer);
            m_timer->setSingleShot(true);
            connect(m_timer, SIGNAL(timeout()), this, SLOT(saveToDisk()));
        }
    }

#ifdef COOKIES_LINUX_FILE_IMPL
    QString path (BrowserConfig::shared().getPersistentStoragePath());

    m_file.setFileName(path + QLatin1String(WEBKIT_BROWSER_COOKIE_FILE_NAME));
    if (!m_file.exists()){
    QDir().mkpath(path);
/* TO DO */
#if 0
        if (!dirPath.isEmpty()){
            if (!QFile::setPermissions(path, QFile::ReadOwner|QFile::WriteOwner|QFile::ExeOwner)){
                WK_ERROR_DBG (("SET PERMISSION FAILED for path %s"
                    , qPrintable(path)));
            }
        }
#endif
        if (m_file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            if (!m_file.setPermissions(QFile::ReadOwner|QFile::WriteOwner)){
                WK_ERROR_DBG (( "SET PERMISSION FAILED for COOKIE FILE %s", qPrintable(m_file.fileName())));
            }
            m_file.close();
        } else {
            WK_ERROR_DBG(("file open failed %s", qPrintable(m_file.fileName())));
        }
    }
#endif

    WK_EXIT_DBG();
}

QNDSNetworkCookieJar::~QNDSNetworkCookieJar()
{
    WK_ENTRY_DBG();

    if (m_storageEnabled) {
        extractRawCookies();
        saveToDisk();
    }

    WK_EXIT_DBG();
}

bool QNDSNetworkCookieJar::setCookiesFromUrl(const QList<QNetworkCookie>& cookieList, const QUrl& url)
{
    bool isCookieSavable = true;

    WK_ENTRY_DBG();

#ifdef WK_DBG
    foreach (const QNetworkCookie &cookie, cookieList) {
        if (!cookie.isSessionCookie())
            WK_DBG(("[%s] ", cookie.toRawForm().constData()));
    }
#endif

    foreach (QNetworkCookie cookie, cookieList) {
        bool isDeleteCookie = false; // indicates session/expired cookies
        bool valid = isValidCookie(url, cookie, isDeleteCookie);

        if (!valid)
            continue;

        // Check if Domain is alreay present
        if (m_cookieMap.contains(cookie.domain())) {
            // checks already cookie is present in map, if present deletes old one, soon
            // we are going to add new one to map
            for (int j = 0; j < m_cookieMap[cookie.domain()].size(); ++j) {
                const QNetworkCookie &current = m_cookieMap[cookie.domain()].at(j);
                if ((current.name() == cookie.name())
                    && (cookie.path() == current.path())) {
                    DECR_COOKIE_COUNT(current);
                    m_cookieMap[cookie.domain()].removeAt(j);
                    WK_DBG((" Cookie already present"));
                    break;
                }
            }

            if (!isDeleteCookie) {
                if ((m_cookiePersistCount[cookie.domain()] >= BrowserConfig::shared().getMaximumNumOfCookiesPerDomain())
                    && (!cookie.isSessionCookie())) {
                    WK_DBG((" Per domain cookie size exceeded deleting older cookie"));
                    // Applicable only for persistent cookies
                    for (int j = 0; j < m_cookieMap[cookie.domain()].size(); ++j) {
                        if (!m_cookieMap[cookie.domain()].at(j).isSessionCookie()) {
                            DECR_COOKIE_COUNT(m_cookieMap[cookie.domain()].at(j));
                            m_cookieMap[cookie.domain()].removeAt(j);
                            break;
                        }
                    }
                }

                INCR_COOKIE_COUNT(cookie);
                m_cookieMap[cookie.domain()].append(cookie);
            }
        } else if (!isDeleteCookie) {
            if (m_cookieMap.size() < BrowserConfig::shared().getMaximumNumOfDomainsForSavingCookie()) {
                QList<QNetworkCookie> newList;
                newList.append(cookie);
                m_cookieMap.insert(cookie.domain(), newList);
                INCR_COOKIE_COUNT(cookie);

            } else {
                WK_DBG((" Number of domain exceeded, Cookie will not be saved!"));
                //TODO : if domain size > MAX_NUMBER_OF_DOMAIN
                isCookieSavable = false;

            }
        }
    }

    if (isCookieSavable && m_storageEnabled)
        scheduleSaveToDisk();

    WK_EXIT_DBG();

    return isCookieSavable;
}

QList<QNetworkCookie> QNDSNetworkCookieJar::cookiesForUrl(const QUrl &url) const
{
    QList<QNetworkCookie> cookieList;

    WK_ENTRY_DBG();
	
    getValidCookieListToSend(cookieList, url, m_cookieMap);

    WK_EXIT_DBG();

    return cookieList;
}

void QNDSNetworkCookieJar::printAllCookies()
{
#ifdef WK_DBG_COOKIES
    QMap<QString , QList <QNetworkCookie> > ::iterator m_iterator;
    QList<QNetworkCookie> cookieList;

    WK_ENTRY_DBG();

    for (m_iterator = m_cookieMap.begin(); m_iterator != m_cookieMap.end(); m_iterator++) {
        cookieList = m_iterator.value();
        if (cookieList.size() > 0) {
            foreach (const QNetworkCookie &cookie, cookieList) {
                WK_DBG(("[%s] ", cookie.toRawForm().constData()));
            }
        }
    }

    WK_EXIT_DBG();
#endif
}


void QNDSNetworkCookieJar::setDiskStorageEnabled(bool enabled)
{
    WK_ENTRY_DBG();

    WK_DBG(("disk storage enabled : [%s]", enabled?"true":"false"));
    m_storageEnabled = enabled;

    if (enabled && m_cookieMap.isEmpty())
        loadFromDisk();

    // When disabling, save current cookies.
    if (!enabled && !m_cookieMap.isEmpty())
        scheduleSaveToDisk();

    WK_EXIT_DBG();
}

void QNDSNetworkCookieJar::scheduleSaveToDisk()
{
    WK_ENTRY_DBG();

    if (m_autoSaveEnabled) {
        // We extract the raw cookies here because the user may
        // enable/disable/clear cookies while the timer is running.
        extractRawCookies();
        if (m_timer)
            m_timer->start();
    }

    WK_EXIT_DBG();
}

void QNDSNetworkCookieJar::extractRawCookies()
{
    QMap<QString , QList <QNetworkCookie> > ::iterator mapIterator;
    QList<QNetworkCookie > domainCookieList;
    QList<QNetworkCookie > :: iterator listIterator;

    WK_ENTRY_DBG();

    m_rawCookies.clear();
    for (mapIterator = m_cookieMap.begin(); mapIterator !=
                            m_cookieMap.end(); ++mapIterator) {
        domainCookieList = mapIterator.value();

        if (domainCookieList.size() > 0 ) {
            for (listIterator = domainCookieList.begin(); listIterator !=
                            domainCookieList.end(); ++listIterator) {
                if (!(listIterator->isSessionCookie()) && !isCookieExpired(*listIterator)) {
                    m_rawCookies.append(listIterator->toRawForm());
                }
            }
        }
    }

    WK_EXIT_DBG();
}

void QNDSNetworkCookieJar::saveToDisk()
{
    WK_ENTRY_DBG();

    if ((m_autoSaveEnabled) && (m_timer))
        m_timer->stop();

    printAllCookies();

#ifdef COOKIES_LINUX_FILE_IMPL
    if (m_file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&m_file);
        foreach (const QByteArray &cookie, m_rawCookies)
            out << cookie + "\n";
        if (QTextStream::Ok != out.status()) {
            WK_ERROR_DBG(("saveToDisk: Cookie Write Error %d", out.status()));
        }
        if (BrowserConfig::shared().isFlashSyncWriteEnabled()) {
            out.flush();
            if (0 != fsync(m_file.handle())) {
                WK_ERROR_DBG(("saveToDisk: Cookie Write Sync Error"));
            }
        }
        m_file.close();
    } else {
        WK_ERROR_DBG(("file open failed %s", qPrintable(m_file.fileName())));
    }
#endif /* COOKIES_LINUX_FILE_IMPL */

#ifdef COOKIES_FFS_IMPL
    WKFILE_HANDLE fileHandle = -1;
    unsigned char* cookieBuffer = NULL;
    int cookieLength = 0;
    STATUS status = ERROR;
    WKFILE_STATUS fileStatus = WKFILE_ERROR;
    WKFILE_OPEN_PARAMS params;
    int writenBytes = 0;

    if (m_rawCookies.empty()) {
        // in case all cookies present in file have expired, will delete cookie file itself
        fileStatus = WKFILE_Delete(COOKIE_SAVE_FILE_NAME);

        if ((fileStatus != WKFILE_FILE_NOT_FOUND) && (fileStatus != WKFILE_OK)) {
            WK_ERROR_DBG(("WKFILE_Delete failed - fileStatus[%d]", fileStatus));
        }
    }

    do {
        foreach (const QByteArray &cookie, m_rawCookies) {
            USHORT length = 0;
            status = WKSTRUTIL_APIStrLen((const UBYTE*)cookie.data(), &length);
            if (status == OK) {
                cookieLength += (length + 2);
            } else {
                WK_ERROR_DBG(("QNDSNetworkCookieJar::saveToDisk: WKSTRUTIL_APIStrLen - status[0x%x]", status));
                break;
            }
        }

        if ((status != OK) || (cookieLength == 0)) {
            WK_DBG(("Cookies not Available status[0x%x] cookieLength[%d]",
                status, cookieLength));
            break;
        }

        cookieLength += 2; // NULL
        cookieBuffer = (unsigned char *)WKMEMORY_Malloc(cookieLength);
        if (cookieBuffer == NULL) {
            WK_DBG(("Unable to alloate memory of size[%d]", cookieLength));
            break;
        }

        memset(cookieBuffer, 0, cookieLength);

        foreach (const QByteArray &cookie, m_rawCookies) {
            status = WKSTRUTIL_APIStrCat(cookieBuffer, (const UBYTE*)cookie.data());
            status |= WKSTRUTIL_APIStrCat(cookieBuffer, (const UBYTE*)"\n");
            if (status != OK) {
                WK_ERROR_DBG((" APIStrLen - status[0x%x]", status));
                break;
            }
        }

        if (status != OK) {
            WK_ERROR_DBG((" Copy to buffer failed - status[0x%x]", status));
            break;
        }
        // Check if the content is same in the file
        void* storedCookieBuffer = NULL;
        int storedCookieBufferLen = 0;

        storedCookieBuffer = readCookieFile(&storedCookieBufferLen);
        if ((storedCookieBuffer != NULL) && (cookieBuffer != NULL)) {
            if (storedCookieBufferLen == cookieLength) {
                int compareResult = memcmp(storedCookieBuffer, cookieBuffer, cookieLength);
                if (compareResult == 0) {
                    WK_DBG((" Data is same - no need to write"));
                    status = OK;
                    WKMEMORY_Free(storedCookieBuffer);
                    storedCookieBuffer = NULL;
                    break;
                }
            }
        }

        // Free only if allocated
        if (storedCookieBuffer) {
            WKMEMORY_Free(storedCookieBuffer);
            storedCookieBuffer = NULL;
        }

        fileStatus = WKFILE_Delete(COOKIE_SAVE_FILE_NAME);
        if ((fileStatus != WKFILE_FILE_NOT_FOUND) && (fileStatus != WKFILE_OK)) {
            WK_ERROR_DBG((" WKFILE_Delete failed - fileStatus[%d]", fileStatus));
            break;
        }

        // Calculate the string length and create file
        cookieLength = strlen((const char*)cookieBuffer);

        params.fileName = COOKIE_SAVE_FILE_NAME;
        params.openMode = (WKFILE_MODE) (WKFILE_MODE_RDWR | WKFILE_MODE_CREATE);
        params.fileSize = cookieLength;
        params.callBack = NULL;
        params.data = NULL;

        fileStatus = WKFILE_ERROR;

        fileStatus = WKFILE_Open(&params, &fileHandle);
        if (fileStatus != WKFILE_OK) {
            WK_ERROR_DBG((" WKFILE_Open failed - fileStatus[%d]", fileStatus));
            break;
        }

        fileStatus = WKFILE_Write(fileHandle, cookieBuffer, cookieLength, &writenBytes);
        if (fileStatus != WKFILE_OK) {
            WK_ERROR_DBG((" WKFILE_Write failed - fileStatus[%d]", fileStatus));
            break;
        }

    } while (0);

    if (static_cast<int >(fileHandle) != -1)
        WKFILE_Close(fileHandle);

    // Free only if allocated
    if (cookieBuffer) {
        WKMEMORY_Free(cookieBuffer);
        cookieBuffer = NULL;
    }

    m_rawCookies.clear();

#endif /* COOKIES_FFS_IMPL */

    WK_EXIT_DBG();
}

void QNDSNetworkCookieJar::loadFromDisk()
{
    WK_ENTRY_DBG();

    WK_DBG((" Cookie File Mode (LinuxFile or EvolutionCore) - [%s]",
#ifdef COOKIES_LINUX_FILE_IMPL
        "LinuxFile"
#endif
#ifdef COOKIES_FFS_IMPL
        "EvolutionCore"
#endif
        ));

#ifdef COOKIES_LINUX_FILE_IMPL
    if (m_file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&m_file);
        while (!in.atEnd()) {
            const QList<QNetworkCookie>& cookies = QNetworkCookie::parseCookies(in.readLine().toUtf8());
            loadCookieMap(cookies);
        }
        m_file.close();
    } else {
        WK_ERROR_DBG(("file open failed %s", qPrintable(m_file.fileName())));
    }
#endif /* COOKIES_LINUX_FILE_IMPL */

#ifdef COOKIES_FFS_IMPL
    void* cookieBuffer = NULL;
    int cookieBufferLen = 0;

    cookieBuffer = readCookieFile(&cookieBufferLen);

    if (cookieBuffer != NULL) {
        char* cookieBufferSavedPtr = 0;
        UBYTE* strToken = NULL;
        strToken = (UBYTE*)strtok_r((char*)cookieBuffer, "\n", &cookieBufferSavedPtr);
        while (strToken != NULL) {
            WK_DBG(("CookieStr[%s]", strToken));
            const QList<QNetworkCookie>& cookies = QNetworkCookie::parseCookies((const char*)strToken);
            loadCookieMap(cookies);
            strToken = (UBYTE*)strtok_r(NULL, "\n",&cookieBufferSavedPtr);
        }
        WKMEMORY_Free(cookieBuffer);
    }
#endif /* COOKIES_FFS_IMPL */

    //setAllCookies(cookies);

#ifdef DEBUG_COOKIE_LOAD
    QList<QNetworkCookie> newCookies = allCookies();

    WK_DBG((" Cookies after loading "));
    foreach (const QNetworkCookie &cookie, newCookies) {
        if (!cookie.isSessionCookie())
            WK_DBG(("[%s] ", cookie.toRawForm().constData()));
    }
#endif

    WK_EXIT_DBG();
}

void QNDSNetworkCookieJar::loadCookieMap(QList<QNetworkCookie> cookies)
{
    const QNetworkCookie &current = cookies.at(0);

    WK_ENTRY_DBG();

    if (cookies.isEmpty()) {
        WK_ERROR_DBG(("loadCookieMap: Cookie Parse Error"));
        return;
    }

    if (!isCookieExpired(current)) {
        if (m_cookieMap.contains(current.domain())) {
            m_cookieMap[current.domain()].append(current);
            m_cookiePersistCount[current.domain()]++;
        } else {
            QList<QNetworkCookie> list;
            list.append(current);
            m_cookieMap.insert(current.domain(), list);
            m_cookiePersistCount[current.domain()] = 1;
        }
    }

    WK_EXIT_DBG();
}

void* QNDSNetworkCookieJar::readCookieFile(int* cookieBufferLen)
{
    WKFILE_HANDLE fileHandle = -1;
    unsigned int fileSize = 0;
    unsigned char * cookieBuffer = NULL;
    WKFILE_STATUS fileStatus = WKFILE_ERROR;
    WKFILE_OPEN_PARAMS params;
    int readBytes = 0;

    WK_ENTRY_DBG();

    do {
        params.fileName = COOKIE_SAVE_FILE_NAME;
        params.openMode = WKFILE_MODE_RD;
        params.fileSize = 0;
        params.callBack = NULL;
        params.data = NULL;

        fileStatus = WKFILE_Open(&params, &fileHandle);
        if (fileStatus != WKFILE_OK) {
            WK_ERROR_DBG((" WKFILE_Open - fileStatus[%d]", fileStatus));
            break;
        }

        fileStatus = WKFILE_GetSize(fileHandle, &fileSize);
        if ((fileStatus != WKFILE_OK) || (fileSize == 0)) {
            WK_ERROR_DBG((" WKFILE_GetSize - fileStatus[%d] fileSize[%d]",
                fileStatus, fileSize));
            break;
        }

        *cookieBufferLen = static_cast<int>(fileSize);

        cookieBuffer = static_cast<unsigned char*>(WKMEMORY_Malloc(fileSize + 2));
        if (cookieBuffer == NULL) {
            WK_ERROR_DBG((" Unable to alloate memory of size[%d]", fileSize));
            break;
        }

        memset(cookieBuffer, 0, fileSize + 2);

        fileStatus = WKFILE_Read(fileHandle, cookieBuffer, fileSize, &readBytes);
        if ((fileStatus != WKFILE_OK) || (readBytes == 0)) {
            WK_ERROR_DBG((" fileStatus[%d] fileSize[%d]", fileStatus, fileSize));
            WKMEMORY_Free(cookieBuffer);
            cookieBuffer = NULL;
            break;
        }

    } while (0);

    if (static_cast<int >(fileHandle) != -1)
        WKFILE_Close(fileHandle);

    WK_EXIT_DBG();

    return cookieBuffer;
}

void QNDSNetworkCookieJar::reset()
{
    WK_ENTRY_DBG();

    m_cookieMap.clear();
    m_cookiePersistCount.clear();

    if (m_storageEnabled)
        scheduleSaveToDisk();

    WK_EXIT_DBG();
}

#ifdef ENABLE_DMSCD_TEMP_FIX
void QNDSNetworkCookieJar::deleteDMSessionCookies()
{
    foreach (const QNetworkCookie &cookie, m_cookieMap[QString(".dailymotion.com")]) {
        if (cookie.isSessionCookie()) {
            m_cookieMap[QString(".dailymotion.com")].removeOne(cookie);
        }
    }
}
#endif

static bool validateForParentPath(QString path, QString reference)
{
    if (path.data()[path.length()-1] != QLatin1Char('/'))
        path.append(QLatin1Char('/'));
    if (reference.data()[reference.length()-1] != QLatin1Char('/'))
        reference.append(QLatin1Char('/'));
    return path.startsWith(reference);
}

static bool validateForParentDomain(QString domain, QString reference)
{
    bool retVal = false;

    if (reference.data()[0] != QLatin1Char('.'))
        retVal = (domain == reference);
    else
        retVal = (domain.endsWith(reference) || domain == reference.mid(1));

    return retVal;
}

static bool isCookieExpired(const QNetworkCookie& cookie)
{
    QDateTime currentTime;
    unsigned int utcTime = 0;
    unsigned int timeInUsec = 0;

    WKGLUE_BrowserGetCurrentTime(&utcTime, &timeInUsec);
    currentTime.setTime_t(utcTime);

    return (cookie.expirationDate() < currentTime);
}

static bool isValidCookie(const QUrl& url, QNetworkCookie& currentCookie, bool& isDeleteCookie)
{
    bool retVal = true;

    QString defaultCookiePath = url.path().left(url.path().lastIndexOf(QLatin1Char('/'))+1);

    if (!defaultCookiePath.size())
        defaultCookiePath += QLatin1Char('/');

    //check whether cookie is session cookie and already expired
    if (!currentCookie.isSessionCookie() && isCookieExpired(currentCookie))
        isDeleteCookie = true;

    if (!currentCookie.path().size())
        currentCookie.setPath(defaultCookiePath);

    if (!currentCookie.domain().size()) {
        currentCookie.setDomain(url.host());
    } else {
        if (currentCookie.domain().data()[0] != QLatin1Char('.'))
            currentCookie.domain().prepend(QLatin1Char('.'));

        if (!(validateForParentDomain(currentCookie.domain(), url.host())
            || validateForParentDomain(url.host(), currentCookie.domain())))
            retVal = false;

        if (qIsEffectiveTLD(currentCookie.domain().right(2)))
            retVal = false;
    }

    return retVal;
}

static void getValidCookieListToSend(QList<QNetworkCookie>& cookieList, const QUrl& url,
                            const QMap<QString, QList<QNetworkCookie> >& cookieMap)
{
    bool isEncrypted = false;
    QMapIterator<QString , QList <QNetworkCookie> > cookieMapIterator = cookieMap;

    if (url.scheme().toLower() == QLatin1String("https"))
        isEncrypted = true;
	/*some sites ex.facebook,gmail needs cookies from subdomain as well, 
	so iterating through the entire cookie list returning the cookie list which are matched*/
	while (cookieMapIterator.hasNext()) {
		cookieMapIterator.next();
		for (int j = 0; j < cookieMapIterator.value().size(); ++j) {
		    const QNetworkCookie& currentCookie = cookieMapIterator.value().at(j);

		    if (!validateForParentDomain(url.host(), currentCookie.domain()))
		        continue;
		    if (!validateForParentPath(url.path(), currentCookie.path()))
		        continue;
		    if (!currentCookie.isSessionCookie() && isCookieExpired(currentCookie))
		        continue;
		    if (currentCookie.isSecure() && !isEncrypted)
		        continue;

		    QList<QNetworkCookie> :: iterator listIterator;
		    for (listIterator = cookieList.begin(); listIterator != cookieList.end(); listIterator++) {
		        if (listIterator->path().length() < currentCookie.path().length()) {
		            // insert here
		            listIterator = cookieList.insert(listIterator, currentCookie);
		            break;
		        }
		    }

		    // this is the shortest path yet, just append
		    if (listIterator == cookieList.end())
		        cookieList += currentCookie;
		}
	}
}
#include "moc_qndsnetworkcookiejar.cpp"

