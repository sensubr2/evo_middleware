//[FEATURE_IP_PDL_START]//
/****************************************************************************
 *  Copyright (c) 2007  : NDS Ltd.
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
 *  File Name           :  SessionInfoImpl.java
 *  Author              :  Latish Gianchandani
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sushovans  $$Date:   Nov 09 2005 13:46:30  $
 *
 ******************************************************************************/

package com.nds.core.epg.session;

import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.session.SessionException;
import com.nds.epg.session.SessionInfo;
import com.nds.epg.xtvsi.XTVEventLocator;

public class SessionInfoImpl implements SessionInfo {

	private int sessionID;

	private int programID;

	private int sessionType;

	/*
	 * Constants for Session properties. These values must be same as those
	 * defined in msptypes.h, for SESION_PROPERTY.
	 */

	private static final int SESSION_PROPERTY_SESSION_STATE = 2;

	private static final int SESSION_PROPERTY_SUSPEND_REASON = 5;

	private static final int SESSION_PROPERTY_LAST_ERROR = 7;

	private static final int SESSION_PROPERTY_BYTES_TRANSFERED = 8;

	private static final int SESION_PROPERTY_TRANSFER_RATE = 9;

	public SessionInfoImpl(final int sessionID) throws InvalidParameterException,
			SessionException {
		if (sessionID == 0) {
			throw new InvalidParameterException(0, "Invalid session ID");
		}
		this.sessionID = sessionID;
		final int status = natGetSessionInfo(this);
		if (status != JNI.OK) {
			throw new SessionException(SessionException.SESSION_ERR,
					"Unable to get session information");
		}
	}

	public int getBytesTransferred() throws SessionException {
		final int bytesTransferred = natGetSessionProperty(sessionID,
				SESSION_PROPERTY_BYTES_TRANSFERED);

		if (bytesTransferred == JNI.ERROR) {
			throw new SessionException(SessionException.SESSION_ERR,
					"Unable to get bytes transferred");
		}
		return bytesTransferred;
	}

	public int getCurrentTransferRate() throws SessionException {
		final int transferRate = natGetSessionProperty(sessionID,
				SESION_PROPERTY_TRANSFER_RATE);

		if (transferRate == JNI.ERROR) {
			throw new SessionException(SessionException.SESSION_ERR,
					"Unable to get current transfer rate");
		}
		return transferRate;
	}

	public int getLastError() throws SessionException {
		final int lastError = natGetSessionProperty(sessionID,
				SESSION_PROPERTY_LAST_ERROR);

		if (lastError == JNI.ERROR) {
			throw new SessionException(SessionException.SESSION_ERR,
					"Unable to get last error");
		}
		return lastError;
	}

	public XTVEventLocator getXTVEventLocator() {
		return new XTVEventLocatorImpl(programID);
	}

	public int getSessionState() throws SessionException {
		final int sessionState = natGetSessionProperty(sessionID,
				SESSION_PROPERTY_SESSION_STATE);

		if (sessionState == JNI.ERROR) {
			throw new SessionException(SessionException.SESSION_ERR,
					"Unable to get Sesion State");
		}
		return sessionState;
	}

	public int getSessionType() {
		return sessionType;
	}

	public int getSuspendReason() throws SessionException {
		final int suspendReason = natGetSessionProperty(sessionID,
				SESSION_PROPERTY_SUSPEND_REASON);

		if (suspendReason == JNI.ERROR) {
			throw new SessionException(SessionException.SESSION_ERR,
					"Unable to get Suspend reason");
		}
		return suspendReason;
	}

	private native static int natGetSessionInfo(SessionInfoImpl sessionInfo);

	private native static int natGetSessionProperty(int sessionID,
			int propertyID);
}
//[FEATURE_IP_PDL_END]//
