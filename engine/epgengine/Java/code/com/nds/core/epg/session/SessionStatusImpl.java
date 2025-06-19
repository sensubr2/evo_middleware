//[FEATURE_IP_PDL_START]//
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
 *  Project Name        :  IP Progressive Download
 *  Task/Module Name    :  Session
 *  File Name           :  SessionStatusImpl.java
 *  Author              :  Jharana Vasavada
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sushovans  $$Date:   Nov 09 2005 13:50:30  $
 *
 ******************************************************************************/

package com.nds.core.epg.session;

import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.epg.session.SessionStatus;
import com.nds.epg.si.event.EventLocator;

/**
 * The <code>SessionStatusImpl</code> is the implementation class of
 * <code>SessionStatus</code> interface. It provides information on status of
 * the download session. This interface provides information about session:
 * status: start, stop, progress and others; and the xtv event locator of the
 * event corresponding to the session.
 * 
 */

public class SessionStatusImpl implements SessionStatus {

	int xtvProgramID = -1;

	int sessionStatus;

	int dataParam1 = -1;
	int dataParam2 = -1;
	int dataParam3 = -1;
	int dataParam4 = -1;

	public SessionStatusImpl(final int xtvProgramID, final int sessionStatus, final int dataParam1, final int dataParam2,
								final int dataParam3, final int dataParam4) {
		this.xtvProgramID = xtvProgramID;
		this.sessionStatus = sessionStatus;
		this.dataParam1 = dataParam1;
		this.dataParam2 = dataParam2;
		this.dataParam3 = dataParam3;
		this.dataParam4 = dataParam4;
	}

	/**
	 * Get the status of this session.
	 * 
	 * @return - int status of the session.
	 */
	public int getSessionStatus() {
		return sessionStatus;
	}

	/**
	 * Get the data information for the notified reason code.
	 *
	 * @param int type of the data to retrieve
	 * @return - int data of the session.
	 */
	public int getSessionData(final int dataType) {
		int dataParam = -1;
		switch (dataType) {

		case SESSION_REASON_DATA:
			if ((sessionStatus == STOPPED)
 					|| (sessionStatus == ERROR_OCCURED)
					|| (sessionStatus == WAITING_FOR_RETRY)
					|| (sessionStatus == RETRY_ATTEMPT)
					|| (sessionStatus == TRANSFER_COMPLETED)
					|| (sessionStatus == SESSIONS_DISABLED)
					|| (sessionStatus == REDIRECT_ATTEMPT)) {
				dataParam = dataParam1;
			}
			break;

		case SESSION_TRANSFERRED_DATA_SIZE:
			if ((sessionStatus == DOWNLOAD_PROGRESS)
					||(sessionStatus == TRANSFER_SUMMARY)){
				dataParam = dataParam1;
			}
			break;

		case SESSION_TRANSFER_RATE:
			if ((sessionStatus == DOWNLOAD_PROGRESS)
					||(sessionStatus == TRANSFER_SUMMARY)){
				dataParam = dataParam2;
			}
			break;

		case SESSION_TRANSFER_RETRY_COUNT:
			if (sessionStatus == TRANSFER_SUMMARY){
				dataParam = dataParam3;
			}
			break;
			
		case SESSION_TRANSFER_REDIRECT_COUNT:
			if (sessionStatus == TRANSFER_SUMMARY){
				dataParam = dataParam4;
			}
			break;
			
		default:
			break;
		}
		return dataParam;
 	}

	/**
	 * Get the XTV event locator of the event corresponding to this session.
	 * 
	 * @return EventLocator - The XTV Event locator of the event related to the
	 *         download session.
	 */
	public EventLocator getEventLocator() {
		return new XTVEventLocatorImpl(xtvProgramID);
	}
}
//[FEATURE_IP_PDL_END]//
