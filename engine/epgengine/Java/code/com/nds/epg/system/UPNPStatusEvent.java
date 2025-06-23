/* ******************************************************************************
 *           Copyright (c) 2014       : CISCO systems			                *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPG engine                                           *
 *  Task/Module Name    :  com.nds.epg.system        	                        *
 *  File Name           :  UPNPStatusEvent.java                                 *
 *  Author              :  Kunal Kishor                                         *
 *******************************************************************************/
package com.nds.epg.system;

/**
 * <p>
 * <code>UPNPStatusEvent</code> provides an interface to the application to get
 * the UPNP status.
 * </p>
 * 
 * <p>
 * The UPNP status can be changed depending on IP status notification. Since
 * Application does not get the actual IP status but it gets Return path status
 * <code>ReturnPathConnection </code>(i.e Ethernet is connected or disconnected)
 * . while UPNP components will depend on IP status.
 * </p>
 * 
 * </p> <NOTE>It is possible, Return path status
 * <code>ReturnPathConnection </code> is up and IP status is not running. (i.e
 * Ethernet is connected but box will not get IP. In this case, all the UPNP
 * related functionality will fails </NOTE>. </p>
 * 
 * <strong> Application should start the UPNP operation like discovery only if,
 * UPNP status is #UPNP_STATUS_RUNNING </strong>
 */
public interface UPNPStatusEvent {

	/**
	 * Constant indicates that status of UPNP stack is undefined or not
	 * initialized
	 */
	public static final int UPNP_STATUS_UNDEF = 0;

	/** Constant indicates that status of UPNP stack is running */
	public static final int UPNP_STATUS_RUNNING = 1;

	/** Constant indicates that status of UPNP stack is stopped */
	public static final int UPNP_STATUS_STOPPED = 2;

	/**
	 * Method to get the upnp status.
	 * 
	 * @return status status could #UPNP_STATUS_UNDEF , #UPNP_STATUS_RUNNING or
	 *         #UPNP_STATUS_STOPPED<br>
	 * */
	public int getStatus();
}
