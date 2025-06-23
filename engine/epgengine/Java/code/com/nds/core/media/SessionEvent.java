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
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.media									*
 *  File Name           :  SessionEvent.java                     				*
 *  Author              :  Vijay Prakash  	                                    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :                										*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification                      										*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   vijayp  $$Date:     						$ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.media;

/**
 * <P>
 * The <CODE>SessionEvent</CODE> object is passed into all the callback
 * methods of the <CODE>SessionListener </CODE> to convey further details of
 * the session status. The object can be used to mark the event as consumed.
 * This is to provide a simple way or conveying the fact that the event has been
 * handled when the same object is passed acrossed multiple handlers. When the
 * <CODE>SessionEvent</CODE> is conveyed with <CODE>SessionError()</CODE> or
 * unexpected <CODE>SessionEnded()</CODE> then the <CODE>getErrorCode()</CODE>
 * can be invoked to get the reason of the error.
 * </P>
 */

public class SessionEvent {
	/**
	 * Code to indicate that there is no error. For ex when the <CODE>
	 * getErrorCode() </CODE> is invoked from an object that was passed with
	 * <CODE> SessionListener.sessionCreated() </CODE> then this code would be
	 * returned.
	 */
	public static final int SESSION_ERROR_NONE = 0;

	/**
	 * An error code to signal that a session failed to be created
	 */
	public static final int SESSION_ERROR_CREATE_FAILED = 1;

	/**
	 * An error code to signal that a session failed to be destroyed
	 */
	public static final int SESSION_ERROR_DESTROY_FAILED = 2;

	/**
	 * An error code to signal that an unknown session error has occured
	 */
	public static final int SESSION_ERROR_UNKNOWN = 3;

	/**
	 * The asset requested by the user does not exist.
	 */
	public static final int SESSION_ERROR_NO_ASSET = 4;

	/**
	 * There is no resource available to create the session.
	 */
	public static final int SESSION_ERROR_NO_RESOURCE = 5;

	/**
	 * A timeout occued while communicating with the Server.
	 */
	public static final int SESSION_ERROR_SERVER_TIMEOUT = 6;

	// /////////////////////////////////////////
	// private members of the class ////
	// /////////////////////////////////////////

	private boolean prv_consumed = false;

	private Session prv_session = null;

	private int prv_errorCode = 0;

	/**
	 * Constructor
	 * 
	 * @param session
	 *            The session for which this event is being created
	 */
	protected SessionEvent(Session session) {
		prv_session = session;
		prv_errorCode = SESSION_ERROR_NONE;
	}

	/**
	 * Constructor
	 * 
	 * @param session
	 *            The session for which this event is being created.
	 * @param errorCode
	 *            Error that has happened on this session.
	 */
	protected SessionEvent(Session session, int errorCode) {
		prv_session = session;
		prv_errorCode = errorCode;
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
	 * Used to retrieve the error code assosiated with this Session event.
	 * 
	 * @return int - error group code. Returned Error group codes reflect the
	 *         assigned group codes in middleware header file.
	 */
	public int getErrorCode() {
		return prv_errorCode;
	}

	/**
	 * Gets the session to which this SessionEvent is associated with.
	 * 
	 * @return Session - the session object
	 */
	public Session getSource() {
		return prv_session;
	}
}
