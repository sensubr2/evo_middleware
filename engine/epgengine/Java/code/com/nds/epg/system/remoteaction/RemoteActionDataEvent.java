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
 *  File Name           :  RemoteActionDataEvent.java    						*
 *  Author              :  Ashwin N	                                    	    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Object containing all the required                   *
 *  						remote action data which needs to be handled       *
 *                                                                            	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system.remoteaction;

/**
 * The <code>RemoteActionDataEvent</code>is the one that contains all
 * information about the action that needs to be performed by the application
 * whenever Panorama agent or Companion device request for. The same object
 * needs to be set back with Engine after the completion of remote action.
 *
 */
public interface RemoteActionDataEvent {

	/**
	 * Gets the source from which remote action has been initiated. The source
	 * can be {@link RemoteActionManager#SOURCE_PANORAMA_AGENT} or
	 * {@link RemoteActionManager#SOURCE_COMPANION_DEVICE}or
	 * {@link RemoteActionManager#SOURCE_EMMG}
	 */
	public int getSource();

	/**
	 * Gets the type of remote action requested by the Panorama agent or
	 * Companion device. The type will be one from {@link RemoteActionType}
	 */
	public int getType();

	/**
	 * Gets the object contains the value of the remote action to be set. It can
	 * be an object of type boolean, integer or string. Based on
	 * {@link #getSource()} and {@link #getType()}, appropriate object will be
	 * sent. Application has to typecast to the required object. Type of object
	 * the application will get is defined in {@link RemoteActionType}
	 */
	public Object getData();

}
