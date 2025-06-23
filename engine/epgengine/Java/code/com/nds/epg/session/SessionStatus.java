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
 *  File Name           :  SessionStatus.java
 *  Author              :  Jharana Vasavada
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sushovans  $$Date:   Nov 09 2005 13:50:30  $
 *
 ******************************************************************************/

package com.nds.epg.session;

import com.nds.epg.si.event.EventLocator;

/**
 * The <code>SessionStatus</code> provides information on status of the
 * download session. This interface provides information about session: status:
 * start, stop, progress and others; and the xtv event locator of the event
 * corresponding to the session.
 *
 */

public interface SessionStatus {

	/**
	 * Session in pending state
	 * Session data for this reason is not available/required
	 * and the data will be returned as -1
	 */
	public static final int PENDING = 0;

	/**
	 * Session in started state
	 * Session data for this reason is not available/required
	 * and the data will be returned as -1
	 */
	public static final int STARTED = 1;

	/**
	 * Session in stopped state
	 * Session data for this reason is SUSPEND REASON
	 * Explained in <CODE> SessionInfo</CODE>
	 * Data is retrieved by the type SESSION_REASON_DATA
	 */
	public static final int STOPPED = 2;

	/**
	 * Session in download progressive state
	 * Session data for this reason is PROGRESS details
	 * The session data are size and rate of transfer
	 * Data is retrieved by SESSION_DATA_SIZE and SESSION_TRANSFER_RATE
	 */
	public static final int DOWNLOAD_PROGRESS = 3;

	/**
	 * Session in error state
	 * Session data for this reason is error code
	 * Explained in <CODE> SessionLastError </CODE>
	 * Data is retrieved by the type SESSION_REASON_DATA
	 */
	public static final int ERROR_OCCURED = 4;

	/**
	 * Session is currently in waiting prior to retry
	 * Session data for this reason is time interval
	 * Data is retrieved by the type SESSION_REASON_DATA
	 */
	public static final int WAITING_FOR_RETRY = 5;

	/**
	 * Session retry is attempted
	 * Session data for this reason is number of retry attempt
	 * Data is retrieved by the type SESSION_REASON_DATA
	 */
	public static final int RETRY_ATTEMPT = 6;

	/**
	 * Session in fully downloaded state
	 * Session data for this reason is either error code or completed status
	 * Explained in <CODE> RecordReasonCode </CODE>
	 * Data is retrieved by the type SESSION_REASON_DATA
	 */
	public static final int TRANSFER_COMPLETED = 7;

	/**
	 * Session in destroyed state
	 * Session data for this reason is not available/required
	 * and the data will be returned as -1
	 */
	public static final int DESTROYED = 8;

	/**
	 * Session is started with redirected URL
	 * Session data for this reason is number of redirect attempt
	 * Data is retrieved by the type SESSION_REASON_DATA
	 */
	public static final int REDIRECT_ATTEMPT = 9;

	/**
	 * TRANSFER_SUMMARY session status comes after session is in Completed or Stopped state.
	 * Session data for this reason is content size, transfer speed,
	 * number of retry attempts, number of redirections.
	 * Data is retrieved by below data types
	 * {@link #SESSION_TRANSFERRED_DATA_SIZE}
	 * {@link #SESSION_TRANSFER_RATE}
	 * {@link #SESSION_TRANSFER_RETRY_COUNT}
	 * {@link #SESSION_TRANSFER_REDIRECT_COUNT}
	 */
	public static final int TRANSFER_SUMMARY = 11;
	
	/**
	 * Downloads disabled.
	 * Session data for this reason is disable reason
	 * Explained in <CODE> DownloadDisableReason </CODE>
	 * Data is retrieved by the type SESSION_REASON_DATA
	 */
	public static final int SESSIONS_DISABLED = 50;

	/**
	 * Downloads enabled.
	 * Session data for this reason is not available/required
	 * and the data will be returned as -1
	 */
	public static final int SESSIONS_ENABLED = 51;

	/**
	 * Data Type parameter for the method {@link #getSessionData(int dataType)}
	 * for the notified session status. This should be used for the below reason
	 * codes only
	 * {@link STOPPED}
	 * {@link ERROR_OCCURED}
	 * {@link TRANSFER_COMPLETED}
	 * {@link SESSIONS_DISABLED}
	 * Session data is integer code
	 */
	public static final int SESSION_REASON_DATA = 0;

	/**
	 * Data Type parameter for the method {@link #getSessionData(int dataType)}
	 * for the notified session status. This should be used for the below reason
	 * code only
	 * {@link DOWNLOAD_PROGRESS}
	 * {@link #TRANSFER_SUMMARY}
	 * Session data is the integer specifying number of bytes tranferred in KB
	 */
	public static final int SESSION_TRANSFERRED_DATA_SIZE = 1;

	/**
	 * Data Type parameter for the method {@link #getSessionData(int dataType)}
	 * for the notified session status. This should be used for the below reason
	 * code only
	 * {@link DOWNLOAD_PROGRESS}
	 * {@link #TRANSFER_SUMMARY}
	 * Session data is the integer specifying the current transfer rate in KBps.
	 */
	public static final int SESSION_TRANSFER_RATE = 2;
	
	/**
	 * Data Type parameter for the method {@link #getSessionData(int dataType)}
	 * for the notified session status. This should be used for the below reason
	 * code only
	 * {@link #TRANSFER_SUMMARY}
	 * Session data is the integer specifying number of retry attempts.
	 */
	public static final int SESSION_TRANSFER_RETRY_COUNT = 3;
	
	/**
	 * Data Type parameter for the method {@link #getSessionData(int dataType)}
	 * for the notified session status. This should be used for the below reason
	 * code only
	 * {@link #TRANSFER_SUMMARY}
	 * Session data is the integer specifying number of redirections.
	 */
	public static final int SESSION_TRANSFER_REDIRECT_COUNT = 4;
	
	/**
	 * Get the status of this session.
	 *
	 * @return - int status of the session.
	 */
	public int getSessionStatus();

	/**
	 * Gets the data information for the notified reason code.
	 *
	 * EPG need not to query {@link SessionInfo} class to get the session data
	 * and have to get the data by using this method to change the state. This
	 * will avoid native MSP call and avoid the changed/wrong MSP values to EPG
	 * The input data type is either of the below one:
	 * {@link SESSION_REASON_DATA}
	 * {@link SESSION_TRANSFERRED_DATA_SIZE}
	 * {@link SESSION_TRANSFER_RATE}
	 * {@link #SESSION_TRANSFER_RETRY_COUNT}
	 * {@link #SESSION_TRANSFER_REDIRECT_COUNT}
	 *
	 * @param - int type of the data to retrieve
	 * @return - int data of the session.
	 */
	public int getSessionData(int dataType);


	/**
	 * Get the XTV event locator of the event corresponding to this session. One
	 * of the uses of this method is when
	 * {@link SessionStatus#TRANSFER_COMPLETED} notification is received. At
	 * this time if {@link Session#getSessionInfo(){@link #getEventLocator()}}
	 * is used, then the value returned may be invalid, as by the time the event
	 * locator is received the session may have been destroyed in the system,
	 * this will result in invalid scenario. This method can be used with all
	 * notification reason codes received and can be subsituted for
	 * {@link Session#getSessionInfo(){@link #getEventLocator()}} call.
	 *
	 * @return EventLocator - The XTV Event locator of the event related to the
	 *         download session.
	 */
	public EventLocator getEventLocator();
}
//[FEATURE_IP_PDL_END]//
