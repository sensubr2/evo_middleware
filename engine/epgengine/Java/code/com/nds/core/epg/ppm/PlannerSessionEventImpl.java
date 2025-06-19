/* **************************************************************************
 *  Copyright (c) 2014  : CISCO 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  PPM
 *  Task/Module Name    :  com.nds.epg.ppm
 *  File Name           :  PlannerSessionEventImpl.java
 *  Author              :  Shrini
 *  Originated          :  Interface for the session event
 *  
 ******************************************************************************/
package com.nds.core.epg.ppm;

import com.nds.epg.appbase.Locator;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerSessionEvent;

/*
 *Impl for PlannerSessionEvent
 * 
 */
public class PlannerSessionEventImpl implements PlannerSessionEvent {
	private Locator loc;
	private int sessionType;
	private int sessionStatus;
	private int sessionLastError;
	private int sessionData1;
	private int sessionData2;

	/* Default constructor is not required */

	protected PlannerSessionEventImpl(final Locator loc, final int sessionType,
			final int sessionStatus, final int lastError,
			final int sessionData1, final int sessionData2) {
		this.loc = loc;
		this.sessionType = sessionType;
		this.sessionStatus = sessionStatus;
		this.sessionLastError = lastError;
		this.sessionData1 = sessionData1;
		this.sessionData2 = sessionData2;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerEvent#getLocator()
	 */
	public Locator getLocator() {
		return this.loc;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerSessionEvent#getSessionStatus()
	 */
	public int getSessionStatus() {
		return this.sessionStatus;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerSessionEvent#getSessionType()
	 */
	public int getSessionType() {
		return this.sessionType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerSessionEvent#getSessionData(int)
	 */
	public int getSessionData(final int dataType) {
		int dataParam = -1;
		switch (dataType) {

		case SESSION_DATA_TYPE_REASON:
			if ((sessionStatus == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_STOPPED)
					|| (sessionStatus == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_ERROR_OCCURED)
					|| (sessionStatus == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_WAITING_FOR_RETRY)
					|| (sessionStatus == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_RETRY_ATTEMPT)
					|| (sessionStatus == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_COMPLETED)
					|| (sessionStatus == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_DOWNLOAD_SESSIONS_DISABLED)
					|| (sessionStatus == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_REDIRECT_ATTEMPT)) {
				dataParam = sessionData1;
			}
			break;

		case SESSION_DATA_TYPE_TRANSFERRED_DATA_SIZE:
			if (sessionStatus == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_PROGRESS) {
				dataParam = sessionData1;
			}
			break;

		case SESSION_DATA_TYPE_TRANSFER_RATE:
			if (sessionStatus == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_PROGRESS) {
				dataParam = sessionData2;
			}
			break;

		default:
			throw new IllegalArgumentException();

		}
		return dataParam;
	}

	public int getSessionLastError() {
		return this.sessionLastError;
	}

}
