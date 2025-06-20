/* *******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	 *
 *                                                                             	 *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	 *
 *********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	 *
 * without whose prior written permission its contents must not be published,  	 *
 * adapted or reproduced in any form or disclosed or issued to any third party.	 *
 *********************************************************************************
 *                                                                             	 *
 *  Project Name        :  EPGEngine                                             *
 *  Task/Module Name    :  com.nds.core.epg.diagnostics							 *
 *  File Name           :  CMDCServerDiagnosticsImpl							     *
 *  Author              :  Vijay Prakash                         *
 *  Originated          :									                  	 *
 *                                                                             	 *
 *  Description         :  This files contains the API's related to CMDC Server *
 *							diagnostics like Server Health status etc   *
 *                                                                             	 *
 *********************************************************************************/

//[FEATURE_IP_CMDC_CLIENT_START]//
package com.nds.core.epg.diagnostics;

import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.ServerDiagnostics;
import com.nds.epg.diagnostics.ServerStatusListener;
import com.nds.epg.diagnostics.ServerStatus;
import com.nds.epg.diagnostics.DiagnosticsException;


public class CMDCServerDiagnosticsImpl implements ServerDiagnostics {

	private ServerStatusListener statusListener;

	private CMDCServerStatusHandler handler;

	private int activeReqHandle;

	public CMDCServerDiagnosticsImpl() {
		this.statusListener = null;
		this.handler = new CMDCServerStatusHandler();
		this.activeReqHandle = ServerDiagnostics.INVALID_REQ_HANDLE;
	}

	public int requestServerStatus(ServerStatusListener statusListener) throws DiagnosticsException {
		if (statusListener == null) {
			throw new IllegalArgumentException();
		}

		if (this.activeReqHandle != ServerDiagnostics.INVALID_REQ_HANDLE) {
			/* Cancel the active request. */
			cancelServerStatusRequest(this.activeReqHandle);
		}

		if (natRequestCMDCServerStatus() != JNI.OK) {
			throw new DiagnosticsException(DiagnosticsException.OPERATION_FAILED);
		}

		this.statusListener = statusListener;
		return this.activeReqHandle;
	}
	
	public void cancelServerStatusRequest(int reqHandle) {
		if (reqHandle == this.activeReqHandle) {
			natCancelCMDCServerStatusRequest();
			this.activeReqHandle = ServerDiagnostics.INVALID_REQ_HANDLE;
			this.statusListener = null;
		}
	}

	private class CMDCServerStatusHandler {

		public void handleStatus(byte status) {

			final ServerStatus serverStatus = new ServerStatus(status);

			if (statusListener != null) {
				statusListener.notifyServerStatus(serverStatus);
				activeReqHandle = ServerDiagnostics.INVALID_REQ_HANDLE;
				statusListener = null;
			}
		}

		protected CMDCServerStatusHandler() {
			/* Default constructor */
		}
	}

	/* native functions */
	private native int natRequestCMDCServerStatus();

	private native int natCancelCMDCServerStatusRequest();
}

//[FEATURE_IP_CMDC_CLIENT_END]//
