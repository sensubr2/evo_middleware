/* ***************************************************************************
*  Copyright (c) 2009  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  VMEngine
*  Task/Module Name    :  com.nds.core.softwaredownload
*  File Name           :  SoftwareDownloadListener.java
*  Author              :  Kalyanasundaram G
*  Originated          :
*  Description         :  Interface to handle software downloads.
*
******************************************************************************/

package com.nds.core.softwaredownload;

/**
 * <p><CODE>SoftwareDownloadListener</CODE> interface for handling changes related to software
 * downloads. This interface must be registered using <CODE>SoftwareDownloadManager.java</CODE></p>
 */
public interface SoftwareDownloadListener {
	/**
	 * This is the callback method by which EPG will get notified
	 * whenever there is a download available. User can 
	 * proceed to download the software now, later(In standby) or cancel the download.
	 *  
	 * @param downloadState
	 * <p>
	 * 	NORMAL_SW_DWLD - Non forced software download event notification.
	 * </p>
	 * <p>
	 *	FORCED_SW_DWLD - Forced software download event notification.
	 * </p>
	 */
	public void downloadSoftware(int downloadType);
}

