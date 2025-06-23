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
*  Project Name        :  VOD over IP
*  Task/Module Name    :  Session
*  File Name           :  SessionEvent.java
*  Author              :  Debashish Chatterjee
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   sushovans  $$Date:   Nov 09 2005 13:49:26  $
*
******************************************************************************/

package com.nds.core.vod;

/**
 * <P>The <CODE>SessionEvent</CODE> object is passed into all the callback methods
 * of the <CODE>SessionListener </CODE> to convey further details of the session status.
 * The object can be used to mark the event as consumed. This is to provide a simple way
 * or conveying the fact that the event has been handled when the same object is passed
 * acrossed multiple handlers.
 * When the <CODE>SessionEvent</CODE> is conveyed with <CODE>SessionError()</CODE> or
 * unexpected <CODE>SessionEnded()</CODE> then the <CODE>getErrorCode()</CODE> can be invoked
 * to get the reason of the error.
 * </P>
 * For more information see {@link com.nds.core.vod.Session}.
 */

public class SessionEvent {

	/* TODO: check for the correct values for these error codes */

	/**
	 * Code to indicate that there is no error. For ex when the <CODE>
	 * getErrorCode() </CODE> is invoked from an object that was passed with
	 * <CODE> SessionListener.sessionCreated() </CODE> then this code would be
	 * returned.
	 */
	public static final int SESSION_ERROR_NONE = 0;

	/**
	 * An error code to signal that a VOD session failed to be created
	 */
	public static final int SESSION_ERROR_CREATE_FAILED = 1;

	/**
	 * An error code to signal that a VOD session failed to be destroyed
	 */
	public static final int SESSION_ERROR_DESTROY_FAILED = 2;

	/**
	 * An error code to signal that an unknown session error has occured
	 */
	public static final int SESSION_ERROR_UNKNOWN = 3;

	/**
	 * The SRM is unable to accept new calls.
	 */
	public static final int SESSION_ERROR_NO_CALLS = 4;

	/**
	 * SRM rejected session setup.
	 */
	public static final int SESSION_ERROR_REJECTED = 5;

	/**
	 * The asset requested by the user does not exist.
	 */
	public static final int SESSION_ERROR_NO_ASSET = 6;

	/**
	 * There is no resource available to create the session.
	 */
	public static final int SESSION_ERROR_NO_RESOURCE = 7;

	/**
	 * A timeout occued while communicating with the SRM.
	 */
	public static final int SESSION_ERROR_SRM_TIMEOUT = 8;

	/**
	 * Session event type to indicate session creation is success.
	 */
	public static final int SESSION_CREATE_SUCESS = 9;

	/**
	 * Session event type to indicate session destroy is success.
	 */
	public static final int SESSION_DESTROY_SUCESS = 10;

	// /////////////////////////////////////////
	// private members of the class ////
	// /////////////////////////////////////////

	private boolean prv_consumed = false;

	private Session prv_session = null;

	private int prv_errorGroupCode = 0;

	private int eventType = 0;

	/**
	 * Constructor
	 * 
	 * @param session
	 *            The session for which this event is being created
	 */
	protected SessionEvent(Session session, int type) {
		prv_session = session;
		prv_errorGroupCode = SESSION_ERROR_NONE;
		this.eventType = type;
	}

    /**
     * Constructor
     *
     * @param   session     The session for which this event is being created
     * @param   errorGroup   error grpcode that has happened on this session.
     */
	protected SessionEvent(Session session, int errorGroupCode, int type) {
		prv_session = session;
		prv_errorGroupCode = errorGroupCode;
		this.eventType = type;
	}

	/**
	 * Marks the Session event as being consumed. This can be used for event
	 * handling when the object is passed across multiple handlers.The handler
	 * which has consumed the event can mark it as consumed and other handlers
	 * can then know that this event is already consumed.
	 * 
	 */
	public void consume() {
		prv_consumed = true;
	}

	/**
	 * Determines whether the session event has been consumed perviously by a
	 * handler.
	 * 
	 * @return a boolean that to indicate if the event has been consumed.
	 */
	public boolean isConsumed() {
		return prv_consumed;
	}

	/**
	 * Used to retrieve the error groupcode assosiated with this Session event.
	 * 
	 * @return int - error group code. Returned Error group codes can be any one
	 *         of the following:
	 *         </P>
	 *         OCT_ACQUISITION = 0,
	 *         </P>
	 *         CONF_DOC_ACQUISITION = 1,
	 *         </P>
	 *         LOCALISATION = 2,
	 *         </P>
	 *         OIG =3 ,
	 *         </P>
	 *         SERVICE_GROUP_ID_ACQUISITION = 4,
	 *         </P>
	 *         SGW_COMM = 5,
	 *         </P>
	 *         XTVS_COMM = 6 ,
	 *         </P>
	 *         SRM_COMM = 7,
	 *         </P>
	 *         VOD_SERVER_COMM =8,
	 *         </P>
	 *         VOD_GENERAL = 9,
	 *         </P>
	 *         NETWORK_COMM = 10
	 *         </P>
	 *         Returns -1 if the error code couldn't be categorized.
	 *         </P>
	 *         These error codes reflect the assigned group codes in middleware
	 *         header file.
	 */
	public int getErrorCode() {
		return prv_errorGroupCode;
	}

	/**
	 * Gets the session to which this SessionEvent is associated with.
	 * 
	 * @return Session - the session object
	 */
	public Session getSource() {
		return prv_session;
	}

	/**
	 * Get the type for session event.i.e. CREATE/DESTROY sucess or failure.
	 * 
	 * @return {@link #SESSION_ERROR_CREATE_FAILED}or{@link #SESSION_ERROR_DESTROY_FAILED}or
	 *         {@link #SESSION_CREATE_SUCESS}or {@link #SESSION_DESTROY_SUCESS}
	 * 
	 */
	public int getType() {
		return eventType;
	}
}

/****************************************************************************
 ********************* END OF Flle ******************************************
 ****************************************************************************/

