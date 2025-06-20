/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                           	*
 *  Task/Module Name    :  com.nds.core.epg.stream								*
 *  File Name           :  StreamMonitorImpl.java    								*
 *  Author              :  Latish G		                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various Stream module	        *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.stream;

import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamMonitor;

/**
 * Implementation of the StreamMonitor interface
 */
public class StreamMonitorImpl implements StreamMonitor {

	private int monitorID;

	protected static final int INVALID_MONITOR_ID = -1;
	
	
	public boolean equal(final int monitorId) throws InvalidLocatorException {
		boolean isEqual = false;

		// validate the monitorId is not null.
		if (monitorId == 0) {
			throw new InvalidLocatorException(0, "MonitorId is Zero");
		}

		if (this.monitorID == monitorId) {
			isEqual = true;
		}
		return isEqual;
	}

	public StreamMonitorImpl(final int monitorID) {
		this.monitorID = monitorID;
	}

	public int getMonitorID() {
		return monitorID;
	}

	public void setMonitorID(final int monitorID) {
		this.monitorID = monitorID;
	}
	
	public int getTimeForReadyToPlayback() throws StreamException {
		final Integer timeToPlay = new Integer(0);

		if (this.monitorID != INVALID_MONITOR_ID) {
			final int retValue = natGetTimeForReadyToPlayback(this.monitorID,
					timeToPlay);
			throwExceptionFromRetVal(retValue);
		} else {
			throw new StreamException(StreamException.INVALID_DATA);
		}
		return timeToPlay.intValue();
	}
	
	private void throwExceptionFromRetVal(final int retVal) throws StreamException {
		switch (retVal) {
		case JNI.OK:
			break;
		case StreamManagerImpl.INVALID_HANDLE:
			throw new StreamException(StreamException.INVALID_DATA);

		case StreamManagerImpl.DATA_NOT_AVAILABLE:
			throw new StreamException(StreamException.DATA_NOT_AVAILABLE);

		default:
			throw new StreamException(StreamException.GET_FAILED);
		}
	}
	
	private static native int natGetTimeForReadyToPlayback(int monitorID,
			Object timeToPlay);
}