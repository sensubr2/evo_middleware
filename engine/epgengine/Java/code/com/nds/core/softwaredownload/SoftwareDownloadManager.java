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
 *  File Name           :  SoftwareDownloadManager.java
 *  Author              :  Kalyanasundaram G
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.softwaredownload;

import java.util.Vector;

/**
 * The <code>SoftwareDownload</code> interface provides to application for
 * trigger the software download in appropriate user selected state.
 */

public class SoftwareDownloadManager {
	/**
	 * Forced software download.
	 */
	public static final int FORCED_SW_DWLD = 0x00;
	/**
	 * Normal(non-forced) software download.
	 */
	public static final int NORMAL_SW_DWLD = 0x01;

	/**
	 * Software download state immediate.
	 */
	public static final int SW_DWLD_IMMEDIATE = 0x01;

	/**
	 * Software download state later.
	 */
	public static final int SW_DWLD_LATER = 0x02;

	/**
	 * Software download state reject.
	 */
	public static final int SW_DWLD_REJECT = 0x03;

	/* Constants used locally to map the OK code from JNI return */
    private static final int JNI_OK = 0;

	/**
	 * Private static instance of the SI manager.
	 */
	private static SoftwareDownloadManager _Instance = null;

	/**
	 * software download handler.
	 */
	private SoftwareDownloadHandler softwareDownloadHandler = null;

    protected SoftwareDownloadManager() {
    	/* Default constructor */    
    }
	/**
	 * Method returns Singleton SoftwareDownload handle to application.
	 * Application can perform the software download operation using this.
	 * 
	 * @return an Instance of the SoftwareDownload.
	 */
	public static SoftwareDownloadManager getInstance() {
		if (_Instance == null) {
			_Instance = new SoftwareDownloadManager();
		}
		return _Instance;
	}

	public void initiateSoftwareDownload(int downloadOption)
			throws IllegalArgumentException {
		int status = JNI_OK;

		status = natInitiateSoftwareDownload(downloadOption);

		if (status != JNI_OK) {
            throw new IllegalArgumentException("Invalid download option");
		}
	}
	
	public boolean isSoftwareDownloadAvailable(){
		return natIsSoftwareDownloadAvailable();
	}

	public int getSoftwareDownloadEventType(){
		return natGetSoftwareDownloadEventType();
	}
	class SoftwareDownloadHandler {
		private Vector notifySoftwareDownloadListenerList = null;

		/**
		 * Call back method for the native layer
		 *
		 * @param None
		 */
		public void notifySoftwareDownload(int downloadType) {

			for (int i = 0; i < notifySoftwareDownloadListenerList.size(); i++) {
				((SoftwareDownloadListener) notifySoftwareDownloadListenerList
						.elementAt(i)).downloadSoftware(downloadType);
			}
		}

		public SoftwareDownloadHandler() {
			notifySoftwareDownloadListenerList = new Vector(0, 1);
		}

		public void registerSoftwareDownloadListener(
				SoftwareDownloadListener softwareDownloadListener) {

			if (notifySoftwareDownloadListenerList.size() == 0) {
				natSetSoftwareDownloadCallback(softwareDownloadHandler);
			}

			if (!notifySoftwareDownloadListenerList
					.contains(softwareDownloadListener)) {
				notifySoftwareDownloadListenerList
						.addElement(softwareDownloadListener);
			}
		}

		public void deRegisterSoftwareDownloadListener(
				SoftwareDownloadListener softwareDownloadListener) {

			if (notifySoftwareDownloadListenerList.size() > 0) {

				notifySoftwareDownloadListenerList
						.removeElement(softwareDownloadListener);
				if (notifySoftwareDownloadListenerList.size() == 0) {
					natSetSoftwareDownloadCallback(null);
					softwareDownloadHandler = null;
				}
			}
		}
	}

	public void registerSoftwareDownloadListener(
			SoftwareDownloadListener softwareDownloadListener) {

		if (softwareDownloadHandler == null) {
			softwareDownloadHandler = new SoftwareDownloadHandler();
		}
		softwareDownloadHandler
				.registerSoftwareDownloadListener(softwareDownloadListener);
	}

	public void deRegisterSoftwareDownloadListener(
			SoftwareDownloadListener softwareDownloadListener) {
		if (softwareDownloadHandler != null) {
			softwareDownloadHandler
					.deRegisterSoftwareDownloadListener(softwareDownloadListener);
		}
	}

	private static native int natInitiateSoftwareDownload(int download_type);

	private static native boolean natIsSoftwareDownloadAvailable();

	private static native int natGetSoftwareDownloadEventType();
	
	private static native void natSetSoftwareDownloadCallback(
			SoftwareDownloadHandler softwareDownloadHandler);
}
