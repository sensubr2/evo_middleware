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
 *  Task/Module Name    :  com.nds.epg.gateway        	                        *
 *  File Name           :  GatewayStatusListener.java                      		*
 *  Author              :  Surendra Singh                                       *
 *******************************************************************************/
package com.nds.epg.gateway;

/**
 * <p>
 * The notification will be sent to Application if there is change in Gateway
 * status. On this notification Application has to take action like on Gateway
 * Available tune to service if Service list Available in IPC and on Not
 * Available display OSD.
 * </p>
 * Listener registration/ deregistration method are
 * {@link com.nds.epg.GatewayManager#addGatewayStatusListener(GatewayStatusListener)}
 * {@link com.nds.epg.GatewayManager#removeGatewayStatusListener(GatewayStatusListener)}
 */
public interface GatewayStatusListener {
	/**
	 * Callback method which notifies the application about the Gateway status.
	 * 
	 * @param event
	 *            {@link com.nds.epg.gateway.GatewayStatusEvent}
	 */
	public void notifyStatus(GatewayStatusEvent event);
}
