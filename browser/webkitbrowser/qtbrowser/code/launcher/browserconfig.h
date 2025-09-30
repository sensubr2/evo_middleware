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
*  Task/Module Name    :  QT Browser Configuration
*  File Name           :  Browserconfig.h
*  Author              :
*
*  Description         :  QT Browser Configuration
*
******************************************************************************/
#ifndef __BROWSERCONFIG_H__
#define __BROWSERCONFIG_H__

#include <QtNetwork/QNetworkProxy>
#include <QtCore/qrect.h>
#include <QUrl>
#include <QString>
#include <QStringList>
#include <QtGlobal>
#include <QDir>
#include <QDirIterator>

class BrowserConfig {
public:
    static BrowserConfig& shared();
    /* Retrieves the Browser name, which can be used in User-Agent string */
    QString getBrowserName();
    /* Retrieves the Device name, which can be used in User-Agent string */
    QString getDeviceName();
    /* Retrieves the Organization name  */
    QString getOrganizationName();
    /* Gets the location and size of the browser window */
    QRect getGeometry() const;
    /* Returns 'true' if the scroll bar is enabled, otherwise 'false' */
    bool isScrollbarEnabled();
    /* Returns 'true' if the progress icon is enabled, otherwise 'false' */
    bool isProgressIconEnabled();
    /* Returns 'true' if BG transparency is required for the
    * currently launchet application, otherwise 'false'
    */
    bool isBackgroundTransparent();
    /* Gets the progress icon url */
    QString getProgressIconUrl();
    /* Gets the http proxy info */
    QNetworkProxy getHttpProxy();
    /* Gets the default style sheet url */
    QString getDefaultStyleSheetUrl();
    /* Gets maximum number of pages to be cached in memory */
    int getMaximumPagesToCache();
    /* Gets the cookie file name */
    QString getCookieFileName();
    /* Gets the maximum number of cookies to be stored in the cookie file */
    int getMaximumNumOfDomainsForSavingCookie();
    /* Gets the maximum number of cookies alloted per domain */
    int getMaximumNumOfCookiesPerDomain();
    /* Gets the cookie file write time out period in the flash memory */
    int getCookieWriteInterval();
    /* Gets the error page url */
    const QUrl& getErrorPageUrl();
    /* Return the Port number to be used for Web Remote Inspector. Returns 0 if Web Remote Inspector is disabled*/
    int getRemoteInspectorPort() const;
    /* Return the url of the Virtual Keyboard*/
    QUrl getVirtualKeyboardUrl() const;
    /* Returns the geometry for the virtual keyboard */
    QRect getVirtualKeyboardGeometry() const;
    /* Return the ssl certificates path */
    QString getSSLCertificatesPath() const;
    /* To enable/disable timer based repainting */
    bool isTimerBasedRepaint() const;
    /* Returns the default font family name */
    QString getDefaultFontFamily() const;
    /* To enable/disable native loading icon */
    bool isNativeLoadingIcon() const;
    /* Returns 'true' if the memory profile is enabled in js, otherwise 'false' */
    bool isMemoryProfileEnabled() const;
    /* To test given file path is accessible from web app or not */
    bool isFileAllowedForDirectAccess(const QUrl &url);
    /* To enable/disable Draw At Once */
    bool isDrawAtOnce() const;
    /* To get Draw At Once timeout */
    int getDrawAtOnceTimeout() const;
    /* To use GraphicsWebview */
    bool isGraphicsViewEnabled() const;
    /* Return 'true' if MultiWebView is enabled or else 'false' */
    bool isMultiAppEnabled() const;
    /* Return 'true' if HTML5 AppCache feature is enabled or else 'false' */
    bool isOfflineAppCacheEnabled() const;
    /* To get HTML5 AppCache storage size */
    qint64 getOfflineAppCacheSize() const;
    /* To get Persistent Storage path */
    QString getPersistentStoragePath() const;
    /* Return 'true' if Requested URL is present in WhiteList otherwise 'false' */
    bool isUrlAllowedToAccess(const QUrl &url);
    /* Return current box language */
    QString getCurrentISO639Language();
    /* Return list of supported mime types */
    QStringList getAdditionalMimeTypesSupported() const;
    /* Return list of supported codecs */
    QStringList getAdditionalCodecsSupported() const;
    /* Returns 'true' if the cursor key handling is enabled, otherwise 'false' */
    bool isCursorKeyHandlingEnabled() const;
    /* Returns 'true' if the keyboard key handling is enabled, otherwise 'false' */
    bool isKeyboardKeyHandlingEnabled() const;
    /* Returns 'true' if the Local Storage is enabled, otherwise 'false' */
    bool isLocalStorageEnabled() const;
    /* Returns 'true' if the CSS Accelerated Composion is enabled, otherwise 'false' */
    bool isAcceleratedCompositionEnabled() const;
    /* Returns 'true' cookie data is to be written to flash immediately after
       write call, otherwise 'false' */
    bool isFlashSyncWriteEnabled() const;
    /* Returns 'true' if volume is allowed control by apps 
    * otherwise 'false'
    */
    bool isVolumeControlAllowedByApps();


private:
    BrowserConfig();
    ~BrowserConfig();
    QList<QUrl> m_pathList;
    QList<QUrl> m_whitelistUrls;
    QUrl m_errorPageUrl;
};
#endif /* __BROWSERCONFIG_H__ */
