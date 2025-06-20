/* **************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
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
 *  File Name           :  PlannerSessionEvent.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface for the session event
 *  
 ******************************************************************************/
package com.nds.epg.ppm;

/**
 * <code>PlannerSessionEvent</code> is used to notify the session notifications
 * to application.
 * <p>
 * This interface provides application to get the session notification reason
 * </p>
 * 
 * @see PlannerManager#addPlannerEventListener(int, PlannerEventListener)
 * @see PlannerEventListener#onPlannerEvent(PlannerEvent)
 */
public interface PlannerSessionEvent extends PlannerEvent {
	/**
	 * Data Type parameter for the method {@link #getSessionData(int)} for the
	 * notified session status. <br>
	 * This should be used for the below reason codes only <br>
	 * {@link PlannerParam.SessionParam.SessionStatus#SESSION_STATUS_STOPPED}
	 * {@link PlannerParam.SessionParam.SessionStatus#SESSION_STATUS_PROGRESS}
	 * {@link PlannerParam.SessionParam.SessionStatus#SESSION_STATUS_ERROR_OCCURED}
	 * {@link PlannerParam.SessionParam.SessionStatus#SESSION_STATUS_WAITING_FOR_RETRY}
	 * {@link PlannerParam.SessionParam.SessionStatus#SESSION_STATUS_RETRY_ATTEMPT}
	 * {@link PlannerParam.SessionParam.SessionStatus#SESSION_STATUS_COMPLETED}
	 * {@link PlannerParam.SessionParam.SessionStatus#SESSION_STATUS_REDIRECT_ATTEMPT}
	 * {@link PlannerParam.SessionParam.SessionStatus#SESSION_STATUS_DOWNLOAD_SESSIONS_DISABLED}
	 * Session data is integer code.
	 */
	public static final int SESSION_DATA_TYPE_REASON = 0;

	/**
	 * Data Type parameter for the method {@link #getSessionData(int)} for the
	 * notified session status. This should be used for the reason code
	 * {@link PlannerParam.SessionParam.SessionStatus#SESSION_STATUS_PROGRESS}
	 * only. Session data is the integer specifying number of bytes transferred
	 * in KB
	 */
	public static final int SESSION_DATA_TYPE_TRANSFERRED_DATA_SIZE = 1;

	/**
	 * Data Type parameter for the method {@link #getSessionData(int)} for the
	 * notified session status. This should be used for the reason code
	 * {@link PlannerParam.SessionParam.SessionStatus#SESSION_STATUS_PROGRESS}
	 * only. Session data is the integer specifying the current transfer rate in
	 * KBps.
	 */
	public static final int SESSION_DATA_TYPE_TRANSFER_RATE = 2;

	/**
	 * Gets the Download/Transcode/Transfer session notification status
	 * 
	 * @return The session status
	 * @see PlannerParam.SessionParam.SessionStatus
	 */
	public int getSessionStatus();

	/**
	 * Gets the session type for which the session event was generated
	 * 
	 * @return Session type, which will be one from
	 *         {@link PlannerParam.SessionParam.SessionType}
	 */
	public int getSessionType();

	/*
	 * Below API returns data1 & data2 given from MSP during session status
	 * payload.
	 */

	/**
	 * Gets the data information for the notified session status via
	 * {@link #getSessionStatus()}. <br>
	 * Application need not to get the session data only for below session
	 * status: <br>
	 * 
	 * 1.{@link PlannerParam.SessionParam.SessionStatus#SESSION_STATUS_STOPPED}
	 * 2.{@link PlannerParam.SessionParam.SessionStatus#SESSION_STATUS_PROGRESS}
	 * 3.
	 * {@link PlannerParam.SessionParam.SessionStatus#SESSION_STATUS_ERROR_OCCURED}
	 * 4.
	 * {@link PlannerParam.SessionParam.SessionStatus#SESSION_STATUS_WAITING_FOR_RETRY}
	 * 5.
	 * {@link PlannerParam.SessionParam.SessionStatus#SESSION_STATUS_RETRY_ATTEMPT}
	 * 6.
	 * {@link PlannerParam.SessionParam.SessionStatus#SESSION_STATUS_COMPLETED}
	 * 7.
	 * {@link PlannerParam.SessionParam.SessionStatus#SESSION_STATUS_REDIRECT_ATTEMPT}
	 * 8.
	 * {@link PlannerParam.SessionParam.SessionStatus#SESSION_STATUS_DOWNLOAD_SESSIONS_DISABLED}
	 * 
	 * @param dataType
	 *            : Integer type of the data to retrieve : The input data type
	 *            is either of the below one: <br>{@link #SESSION_DATA_TYPE_REASON}
	 *            {@link #SESSION_DATA_TYPE_TRANSFERRED_DATA_SIZE}
	 *            {@link #SESSION_DATA_TYPE_TRANSFER_RATE}
	 * 
	 * @return - Integer data of the session.
	 * @throws IllegalArgumentException
	 *             : if input is other than expected.
	 * @see PlannerParam.SessionParam.SessionSuspendReason
	 * @see PlannerParam.SessionParam.SessionError
	 * @see PlannerParam.SessionParam.SessionDisbaleReason
	 */
	public int getSessionData(int dataType);

	/**
	 * Used to retrieve the last error code.
	 * 
	 * @return int - Error code. Value will be one defined from
	 *         {@link PlannerParam.SessionParam.SessionError}
	 */
	public int getSessionLastError();
}
