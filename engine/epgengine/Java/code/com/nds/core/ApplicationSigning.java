/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :
 *  Task/Module Name    :  com.nds.core.ApplicationSigningListener interface
 *  File Name           :  ApplicationSigning.java
 *  Author              :  Vinod Mishra
 *  Originated          :  Vinod Mishra
 *
 ******************************************************************************/

package com.nds.core;

/**
 * This class provides interfaces for registering interest in application
 * signing related events.
 */
public class ApplicationSigning {
	private AppsignStatus appStatus = null;
	private static ApplicationSigningListener appSignListener = null;

	private native static void setAppSignStatusCallBack(Object callBackobject);

	/**
	 * Indicates that the interactive application was not successfully
	 * validated, and could not be launched.
	 */
	public static final int APP_SIGNING_ERROR_INVALID_APP = 1;

	/**
	 * Install a listener to application signing related events. This will
	 * handle start of file and end of file events during video clip playback.
	 * 
	 * @param listener
	 *            Listener to install
	 */
	public void installApplicationSigningListener(
			ApplicationSigningListener listener) {
		if (appStatus == null) {
			appStatus = new AppsignStatus();
		}
		appSignListener = listener;
		setAppSignStatusCallBack(appStatus);
	}

	/**
	 * Uninstall the application signing listener.
	 */
	public void uninstallApplicationSigningListener() {
		appStatus = null;
		appSignListener = null;
		setAppSignStatusCallBack(appStatus);
	}

	private class AppsignStatus {
		private void AppSignStatusNotification(int code) {
			if (appSignListener != null) {
				appSignListener.invalidApplication(code);
			}
		}

		private AppsignStatus() {
		}
	}

}
