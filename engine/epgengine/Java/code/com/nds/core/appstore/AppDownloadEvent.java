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
 *  Task/Module Name    :  AppStore - Download Event
 *  File Name           :  AppDownloadEvent.java
 *  Author              :  Harsha Wardhana / Mazahir Andaleeb
 *  Originated          :  Harsha Wardhana / Mazahir Andaleeb
 *
 ******************************************************************************/

/**
 * <p>
 * <code>AppDownloadEvent</code> This class gives information about success/failure
 * of download requests.
 * </p>
 */
package com.nds.core.appstore;

import com.nds.core.appstore.appinfo.*;

public class AppDownloadEvent {

	private int status;
	private ApplicationInfo[] appInfos = null;
	/**
	 * The requested download is complete.
	 */
	public static final int DOWNLOAD_COMPLETE = 1;

	/**
	 * The requested download has failed.
	 */
	public static final int DOWNLOAD_FAILED = 0;

	/**
	* Some of the requested downloads failed. 
	* Applicable only when AppDownloadManager.download(ApplicationInfo[] appInfos, boolean transactionMode) 
	* is used with transactionMode = 'false'. 
	*/
	public static final int DOWNLOAD_PARTIAL = 2;

	/**
	 * Method returns the status of download request.
	 * 
	 * @return staus code
	 */

	private AppDownloadEvent() {
	}

	AppDownloadEvent(int status, ApplicationInfo[] downloadRequestList) {
		this.status = status;
		if (downloadRequestList != null) {
			this.appInfos = downloadRequestList;
		} else {
			this.appInfos = null;
		}
	}

	public int getDownloadStatus() {
		return status;
	}

	/**
	 * Method returns the array of ApplicationInfo Objects downloaded/failed.
	 * 
	 * @return ApplicationInfo[] Objects downloaded/failed.
	 */
	public ApplicationInfo[] getAppInfos() {
		return appInfos;
	}
}

//[FEATURE_APPSTORE_END]//

