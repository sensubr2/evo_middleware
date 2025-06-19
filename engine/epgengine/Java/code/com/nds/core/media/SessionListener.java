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
 *  File Name           :  SessionListener.java                     			*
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
 * This interface is used to handle session events that are triggered to
 * indicate the status of the session. Successful creation of a <CODE> Session
 * </CODE> object does not necessarily mean that a session has been really
 * created with the server. Creation of a session is an asyhnchronous activity.
 * Once the actual session creation is successful a notfication is issued via
 * this interface. The application should attempt to tune to the stream only
 * when <CODE>sessionCreated</CODE> is invoked.
 * </P>
 */

public interface SessionListener {

	/**
	 * Invoked when a new session is created. This method should be used as a
	 * trigger to call the com.nds.core.media.Session.tune() method to tune to
	 * the stream that is being used by the active session.
	 * 
	 * @param event
	 *            details of the event that caused the method to be called
	 * 
	 */
	public void sessionCreated(SessionEvent event);

	/**
	 * Invoked when the current session is stopped. This method will be called
	 * if the com.nds.core.media.Session.stopSession() method is called OR if
	 * the server unexpectedly stops play out for some other reason e.g. server
	 * failure.
	 * 
	 * @param event
	 *            details of the event that caused the method to be called
	 * 
	 */
	public void sessionEnded(SessionEvent event);

	/**
	 * Invoked when the current session error occurs. This method will be passed
	 * an error code that can be used to determine the type of error
	 * 
	 * @param event
	 *            details of the event that caused the method to be called
	 * 
	 */
	public void sessionError(SessionEvent event);

}
