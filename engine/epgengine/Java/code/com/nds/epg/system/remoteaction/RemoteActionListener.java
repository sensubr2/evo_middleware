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
 *  File Name           :  RemoteActionListener.java    						*
 *  Author              :  Ashwin N	                                    	    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Listener object for application about the            * 
 *  						remote action which needs to be performed      		*
 *                                                                            	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system.remoteaction;

/**
 * The <code>RemoteActionListener</code> provides the application with a
 * listener for receiving the notifications whenever Panorama agent or Companion
 * Device requests for setting a remote action
 * 
 */
public interface RemoteActionListener {

	/**
	 * Notification sent to application whenever Panorama agent or Companion
	 * device requests to remote actions. After that action has done,
	 * application has to call
	 * {@link RemoteActionManager#updateRemoteActionStatus(RemoteActionDataEvent, int, int)}
	 * to inform the status of the remote action call.
	 * 
	 * @param remoteActionDataEvent
	 *            remoteActionDataEvent contains all the information related to
	 *            remote action requested by either Panorama agent or Companion
	 *            device. The same needs needs to be passed when application
	 *            calls
	 *            {@link RemoteActionManager#updateRemoteActionStatus(RemoteActionDataEvent, int, int)}
	 *            after completion of the remote action.
	 */
	public void remoteActionNotification(
			RemoteActionDataEvent remoteActionDataEvent);

}