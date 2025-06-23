//[FEATURE_IP_PDL_START]//
/* ***************************************************************************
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
 *  File Name           :  SessionInfo.java
 *  Author              :  Latish Gianchandani
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sushovans  $$Date:   Nov 09 2005 13:46:30  $
 *
 ******************************************************************************/

package com.nds.epg.session;

import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * <P>
 * The <CODE>SessionInfo</CODE> is an interface used to get Session Information.
 * </P>
 * <P>
 * The session information is associated with session properties. These are:<br>
 * SessionType: CDL.</br><br>
 * SessionState: active, suspended and others.</br><br>
 * XTVEventLocator: XTV event Locator corresponding to the download
 * request.</br><br>
 * ListPosition: List position of session.</br><br>
 * SuspendReason: Suspend reason (Paused by user, Retry failed and others).</br>
 * <br>
 * LastError: Last error occured. </br> <br>
 * BytesTransferred: Total bytes transferred until now in KB.</br> <br>
 * CurrentTransferRate: Current transfer rate in KBps.</br>
 * </P>
 *
 * <P>
 * If any of the session information is unavailable then we throw an exception
 * <CODE> SessionException</CODE>
 * </P>
 */
public interface SessionInfo {

	/**
	 * Session Type is undefined.
	 */
	public static final int SESSION_TYPE_UNDEFINED = 0;

	/**
	 * Session Type is Content dounload.
	 */
	public static final int SESSION_TYPE_CDL = 1;

	/**
	 * Initial Session State.
	 */
	public static final int SESSION_STATE_UNDEF = 0;

	/**
	 * Session in Queued state.
	 */
	public static final int SESSION_STATE_QUEUED = 1;

	/**
	 * Session in Active - Download is in progress state.
	 */
	public static final int SESSION_STATE_ACTIVE = 2;

	/**
	 * Session in Suspended - Retry Failed / Paused by User state.
	 */
	public static final int SESSION_STATE_SUSPENDED = 3;

	/**
	 * Session in scheduled to start at particular time state. Currently not
	 * supported.
	 */
	public static final int SESSION_STATE_SCHEDULED = 4;

	/**
	 * Session in completed - Either failed / downloaded completely state.
	 */
	public static final int SESSION_STATE_COMPLETED = 5;

	/**
	 * Suspend Reason is unknown
	 */
	public static final int SUSPEND_REASON_UNKNOWN = 0;

	/**
	 * Suspend reason is stopped by user etc.
	 */
	public static final int SUSPEND_REASON_STOPPED_BY_USER = 1;

	/**
	 * Suspend reason is stopped because of fatal error.
	 */
	public static final int SUSPEND_REASON_NON_RETRYABLE_ERROR = 2;

	/**
	 * Suspend reason is stopped because retry failed.
	 */
	public static final int SUSPEND_REASON_STOPPED_RETRY_FAILED = 3;

	/**
	 * Suspend reason when session is stoped for deletion.
	 */
	public static final int SUSPEND_REASON_STOPPED_FOR_DELETION = 4;

	/**
	 * Suspend reason is deferred.
	 */
	public static final int SUSPEND_REASON_DEFERRED = 5;

	/**
	 * Suspend the session as credit is insufficient.
	 */
	public static final int SUSPEND_REASON_INSUFFICIENT_CREDIT_LIMIT = 7;

    /**
    * Suspend the session as IPPV slots in the Smart card is full.
    */
    public static final int SUSPEND_REASON_IPPV_SLOT_FULL = 8;

	/**
	 * This is called to get the Session type - CDL.
	 *
	 * @return int - The integer specifying sessionType.
	 */
	public int getSessionType();

	/**
	 * This is called to get the Session State.
	 *
	 * @return int - The integer specifying Session State. See
	 *         {@link SessionInfo#SESSION_STATE_ACTIVE},
	 *         {@link SessionInfo#SESSION_STATE_COMPLETED},
	 *         {@link SessionInfo#SESSION_STATE_QUEUED},
	 *         {@link SessionInfo#SESSION_STATE_SCHEDULED},
	 *         {@link SessionInfo#SESSION_STATE_SUSPENDED},
	 *         {@link SessionInfo#SESSION_STATE_UNDEF}
	 *
	 * @throws SessionException
	 *             - if unable to get Session State.
	 */
	public int getSessionState() throws SessionException;

	/**
	 * This is called to get the Session XTV Event Locator corresponding to the
	 * download request.
	 *
	 * @return XTVEventLocator - the XTV Event Locator.
	 */
	public XTVEventLocator getXTVEventLocator();

	/**
	 * This is called to get the session suspend reason.
	 *
	 * @return int - The integer specifying Suspend reason. Suspend Reason can
	 *         be: Paused by user, Retry failed and others.
	 *
	 * @throws SessionException
	 *             - if unable to find suspend reason.
	 */
	public int getSuspendReason() throws SessionException;

	/**
	 * This is called to get the last error.
	 *
	 * @return int - The integer specifying last error occured.
	 *
	 * @throws SessionException
	 *             - if unable to find the reason for the last error.
	 */
	public int getLastError() throws SessionException;

	/**
	 * Gets the number of bytes transferred.
	 *
	 * @return int - The integer specifying the number of bytes tranferred in
	 *         KB.
	 *
	 * @throws SessionException
	 *             - if unable to find number of bytes transferred.
	 */
	public int getBytesTransferred() throws SessionException;

	/**
	 * Gets the current tranfer rate in KBps.
	 *
	 * @return int - The integer specifying the current transfer rate in KBps.
	 *
	 * @throws SessionException
	 *             - if unable to find the current transfer rate.
	 */
	public int getCurrentTransferRate() throws SessionException;
}
//[FEATURE_IP_PDL_END]//
