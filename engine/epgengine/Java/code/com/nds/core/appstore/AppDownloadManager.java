//[FEATURE_APPSTORE_START]//
/*****************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Java Platform
 *  Task/Module Name    :  AppStore - Download Manager
 *  File Name           :  AppDownloadManager.java
 *  Author              :  Harsha Wardhana / Mazahir Andaleeb
 *  Originated          :  Harsha Wardhana / Mazahir Andaleeb
 *
 ******************************************************************************/

package com.nds.core.appstore;

import com.nds.core.appstore.appinfo.ApplicationInfo;

/**
 * <p>
 * <code>AppDownloadManager</code> This is a Singleton class that manages all
 * the applications that are downloaded onto the STB .
 * </p>
 * 
 */

public class AppDownloadManager {

	private ApplicationInfo[] downloadRequestList = null;
	private AppDownloadListener downloadListener = null;

	/*
	 * Error Codes - needs to be in sync with error codes defined in
	 * downloadmanager.h
	 */
	private static final short DOWNLOAD_MANAGER_ERROR_DOWNLOAD_IN_PROGRESS = 1;
	private static final short DOWNLOAD_MANAGER_ERROR_MAX_SIZE_EXCEEDED = 2;

	/**
	 * request for application deletion succeeded
	 */
	public static final int DELETE_SUCCESS = 0;

	/**
	 * application deletion failed
	 */
	public static final int DELETE_FAILED = 1;

	private void downloadStatusNotify(int status, int nativeRef) {
		if (downloadListener != null) {
			AppDownloadEvent event = null;
			if (nativeRef == 0 && downloadRequestList != null) {
				event = new AppDownloadEvent(status, downloadRequestList);
				downloadRequestList = null;
			} else {
				ApplicationInfo[] appInfos = null;
				appInfos = getApplicationInfos(nativeRef);
				event = new AppDownloadEvent(status, appInfos);
			}
			downloadListener.appDownloadEventReceived(event);
		}
	}

	private native void natSetDownloadCallback(boolean setCallBack);

	private native short natDownload(int nativeRef);

	private native short natDownloadApps(ApplicationInfo appInfos[],
			boolean transanctionMode);

	private native void natCancelDownload();

	private native void natClean();

	private native void natDeleteAll();

	private native int natGetLastDownloadTime();
	private native short natDelete(int nativeRef);
	
	private static AppDownloadManager manager = null;

	private native void natDownloadManagerFinalizer();
	
	private native int natGetAppInfoArraySize(int downloadListNatRef);
	
	private native  void  natGetAppInfos(int downloadListNatRef, int[] nativeAppInfo);

	/* finalize will be invoked automatically on standard Vm */
	protected void finalize() throws Throwable {
		natDownloadManagerFinalizer();
	}

	private AppDownloadManager() {
	}

	/**
	 * Method is used to get Instance of singleton class
	 * 
	 * @return Instance of storage Manager
	 */

	public static AppDownloadManager getInstance() {
		if (manager == null) {
			manager = new AppDownloadManager();
		}
		return manager;
	}

	/**
	 * Initiates the download of the specified set of applications. The previous
	 * version of the applications, if any, will be marked as invalid once the
	 * new version is successfully downloaded.If the transaction mode is
	 * enabled, the downloading of all the applications in the set should be
	 * successful, if any one or more application fails to download, the
	 * complete set will be considered invalid, and will rollback to previous
	 * version if any. The download status will be provided for the complete set
	 * than as individual application status.
	 * 
	 * @param appsToDownload
	 *            array of ApplicationInfo objects to download
	 * @param transanctionMode
	 *            transanctionMode
	 * @throws AppStoreException
	 * @throws IllegalArgumentException
	 *             if the ApplicationInfo array is null.
	 * @see com.nds.core.appstore.ApplicationInfo
	 * 
	 */

	public void download(ApplicationInfo[] appsToDownload,
			boolean transanctionMode) throws AppStoreException {
		if (appsToDownload != null) {
			short rc = 0;
			rc = natDownloadApps(appsToDownload, transanctionMode);
			if (rc == DOWNLOAD_MANAGER_ERROR_DOWNLOAD_IN_PROGRESS) {
				throw new AppStoreException(
						AppStoreException.ERROR_DOWNLOAD_IN_PROGRESS);
			} else if (rc == DOWNLOAD_MANAGER_ERROR_MAX_SIZE_EXCEEDED) {
				throw new AppStoreException(
						AppStoreException.ERROR_MAX_SIZE_EXCEEDED);
			} else if (rc > DOWNLOAD_MANAGER_ERROR_MAX_SIZE_EXCEEDED) {
				throw new AppStoreException(
						AppStoreException.UNKNOWN_ERROR);
			}
		} else {
			throw new IllegalArgumentException(
					"null object array passed for download.");
		}
	}

	/**
	 * Initiates the download of specific application. The previous version of
	 * the application, if any, will be marked as invalid once the new version
	 * is successfully downloaded.
	 * 
	 * @param appInfo
	 *            ApplicationInfo object pointing to application to be
	 *            downloaded.
	 * @throws AppStoreException
	 * @throws IllegalArgumentException
	 *             if the ApplicationInfo object is null.
	 * @see com.nds.core.appstore.ApplicationInfo
	 * 
	 */

	public void download(ApplicationInfo appInfo) throws AppStoreException {
		if (appInfo != null) {
			short rc = 0;
			rc = natDownload(appInfo.getAppHandle());
			if (rc == DOWNLOAD_MANAGER_ERROR_DOWNLOAD_IN_PROGRESS) {
				throw new AppStoreException(
						AppStoreException.ERROR_DOWNLOAD_IN_PROGRESS);
			} else if (rc == DOWNLOAD_MANAGER_ERROR_MAX_SIZE_EXCEEDED) {
				throw new AppStoreException(
						AppStoreException.ERROR_MAX_SIZE_EXCEEDED);
			} else if (rc > DOWNLOAD_MANAGER_ERROR_MAX_SIZE_EXCEEDED) {
				throw new AppStoreException(
						AppStoreException.UNKNOWN_ERROR);
			}
		} else {
			throw new IllegalArgumentException(
					"null object passed for download.");
		}
	}

	/**
	 * Method is used to download all the applications that are marked for
	 * download in the catalog
	 * 
	 * @param source
	 *            catalog object which contains apps marked for download
	 * @see com.nds.core.appstore.AppCatalog
	 * 
	 */

	/*
	 * public void download(AppCatalog source) {
	 * 
	 * }
	 */
	/**
	 * Method is used to get a Catalog object for all the applications
	 * downloaded. All of downloaded applications can be accessed as a catalog.
	 * 
	 * @return Catalog object
	 * 
	 */

	public AppCatalog getCatalog() {
		return (new AppCatalog("file:///"));
	}

	/**
	 * Method is used to remove a downloaded application based on Application ID
	 * and Organisation ID
	 * 
	 * @param AppID
	 *            Applicatio ID
	 * @param OrgID
	 *            Organisation ID
	 */

	/*
	 * public void remove(ApplicationInfo appInfo) {
	 * 
	 * }
	 */

	/**
	 * Cancels the current download and all the downloads in download queue.
	 */
	public void cancelAllDownloads() {
		natCancelDownload();
	}

	/**
	 * Installs listener that will be called to inform the status of each
	 * download. Installing a new listener will replace the previously set
	 * listener.
	 * 
	 * @param listener
	 *            Application listener for download status notification
	 */
	public void installDownloadListener(AppDownloadListener listener) {
		if ((downloadListener == null) && (listener != null)) {
			natSetDownloadCallback(true);
		} else if (listener == null) {
			natSetDownloadCallback(false);
		}
		downloadListener = listener;
	}

	/**
	 * Removes the invalid application and entries from data base
	 */
	public void clean() {
		natClean();
	}

	/**
	 * Removes all application and entries from data base and last saved copy of
	 * transient pait.
	 */
	public void deleteAll() {
		natDeleteAll();
	}


	/**
	 * Removes a downloaded application from filesystem and updates database entries
	 * 
	 * @param appInfo
	 *            ApplicationInfo object pointing to application to be
	 *            deleted.
        *
	 * @return {@link com.nds.core.appstore.AppDownloadManager.DELETE_SUCCESS} or 
	 *             {@link com.nds.core.appstore.AppDownloadManager.DELETE_FAILED}
	 *
	 * @see com.nds.core.appstore.appinfo.ApplicationInfo
	 * 
	 */
	public int delete(ApplicationInfo appInfo)
	{
		if(appInfo != null)
		{
			short rc = DELETE_SUCCESS;

			if(natDelete(appInfo.getAppHandle()) != 0)
			{
				rc = DELETE_FAILED;
			}

			return rc;
		}
		else
		{
			throw new IllegalArgumentException("null object passed for delete.");
		}
	}


	/**
	 * This method can be used to get last succesful download time.
	 * 
	 * @return Last time at download was performed. (Seconds from 1.1.1970)
	 */
	public int getLastDownloadTime() throws AppStoreException {
		int downloadTime = 0;

		downloadTime = natGetLastDownloadTime();

		if (downloadTime > 0) {
			return downloadTime;
		} else {
			throw new AppStoreException(AppStoreException.ERROR_DIAGNOSTICS);
		}
	}

	private ApplicationInfo[] getApplicationInfos(int downloadListNatRef) {
		final int size = natGetAppInfoArraySize(downloadListNatRef);
		ApplicationInfo[] appInfos = null;
		int[] nativeAppInfo = null;
		int length = 0;

		if(size > 0)
		{
			nativeAppInfo = new int[size];
			natGetAppInfos(downloadListNatRef, nativeAppInfo);

			for (int i = 0; i < nativeAppInfo.length; i++) {
				if (nativeAppInfo[i] != 0) {
					length++;
				}
			}
			appInfos = new ApplicationInfo[length];
			for (int i = 0; i < length; i++) {
				appInfos[i] = new ApplicationInfo(nativeAppInfo[i]);
			}
		}
		return appInfos;
	}
	
}

//[FEATURE_APPSTORE_END]//

