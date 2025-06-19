/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.system.remoteAction						*
 *  File Name           :  RemoteActionResponseEvent.java    					*
 *  Author              :  Anoop Samar                                    	   	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Object contains remote action response data       	*
 *                                                                            	*
 ****************************************************************************** */

package com.nds.epg.system.remoteaction;

import com.nds.core.epg.system.remoteaction.RemoteActionResponseEventImpl;
import com.nds.epg.appbase.Locator;

/**
 * The <code>RemoteActionResponseEvent</code> class used to set the response of
 * a remote action requested by the Panorama agent or Companion device. The
 * Response object contains the status, reason, request action object and
 * Response locator object.
 * 
 */
public abstract class RemoteActionResponseEvent {

	/**
	 * Method to create a <code>RemoteActionResponseEvent</code> object with
	 * default values.
	 * 
	 * @return <code>RemoteActionResponseEvent</code> object.
	 * 
	 */
	static public RemoteActionResponseEvent getRemoteActionResponseEvent() {
		return new RemoteActionResponseEventImpl();
	}

	/**
	 * Method to get the remote action status.
	 * 
	 * @return status {@link RemoteActionManager}
	 */
	public abstract int getStatus();

	/**
	 * Method to set the remote action status.
	 * 
	 * @param status
	 *            {@link RemoteActionManager#STATUS_SUCCESS} or
	 *            {@link RemoteActionManager#STATUS_ACCEPTED} or
	 *            {@link RemoteActionManager#STATUS_FAILURE}
	 * 
	 * @throws IllegalArgumentException
	 *             If wrong parameter is passed.
	 */
	public abstract void setStatus(int status);

	/**
	 * Method to get reason of remote action failure.
	 * 
	 * @return reason {@link RemoteActionManager}
	 */
	public abstract int getReason();

	/**
	 * Method to set reason of remote action failure.
	 * 
	 * <strong>NOTE:</strong> If the action status is success
	 * {@link RemoteActionManager#STATUS_SUCCESS} then failure reason will be
	 * none {@link RemoteActionManager# FAILURE_REASON_NONE}.
	 * 
	 * @param reason
	 *            {@link RemoteActionManager}
	 * 
	 * @throws IllegalArgumentException
	 *             If wrong parameter is passed.
	 */
	public abstract void setReason(int reason);

	/**
	 * Method to get the remote action data event object.
	 * 
	 * @return (@link RemoteActionDataEvent}
	 */
	public abstract RemoteActionDataEvent getRemoteActionDataEvent();

	/**
	 * Method to set the remote action data event object which has been received
	 * by application with remote action notification
	 * {@link RemoteActionListener#remoteActionNotification()}.
	 * 
	 * @param remoteActionDataEvent
	 *            {@link RemoteActionDataEvent}
	 * 
	 * @throws IllegalArgumentException
	 *             if remoteActionDataEvent object is null.
	 */
	public abstract void setRemoteActionDataEvent(
			RemoteActionDataEvent remoteActionDataEvent);

	/**
	 * Method to get response locator object.
	 * 
	 * @return Locator
	 */
	public abstract Locator getResponseLocator();

	/**
	 * Method to set response locator object.
	 * 
	 * @param locator
	 * 
	 * @throws IllegalArgumentException
	 *             If locator is null or not an XTV event locator
	 *             {@link com.nds.epg.xtvsi.XTVEventLocator}.
	 */
	public abstract void setResponseLocator(Locator locator);
	
	/**
	 * Method to set data requested in response to a remote action
	 * 
	 * @param object The type of the object depends on the request 
	 *               (eg: {@link com.nds.epg.system.remoteaction.RemoteActionUIDialogData})
	 * 
	 * @throws IllegalArgumentException
	 *             If object is null.
	 */
	public abstract void setResponseData(Object object);
}
