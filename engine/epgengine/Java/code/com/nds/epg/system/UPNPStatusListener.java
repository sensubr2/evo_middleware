/* *****************************************************************************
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
 *  File Name           :  UPNPStatusListener.java                              *
 *  Author              :  Kunal Kishor                                         *
 *******************************************************************************/
package com.nds.epg.system;

/**
 * <p>
 * The notification will be sent to Application if there is change in UPNP
 * status. On this notification Application has to control UPNP action like
 * discovery.
 * </p>
 * Listener registration/ deregistration method are
 * {@link SystemManager#addApplicationMenuConfigListener(com.nds.epg.system.UPNPStatusListener)}
 * {@link SystemManager#registerUPNPStatusListener(com.nds.epg.system.UPNPStatusListener)}
 */
public interface UPNPStatusListener {
	/**
	 * Callback method which notifies the application about the change in UPNP
	 * status.
	 * 
	 * @see UPNPStatusEvent
	 * @param event
	 *            <code>UPNPStatusEvent</code> object
	 */
	public void notifyStatus(UPNPStatusEvent event);
}
