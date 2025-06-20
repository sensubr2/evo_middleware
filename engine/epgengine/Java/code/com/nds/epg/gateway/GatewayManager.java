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
 *  Task/Module Name    :  com.nds.epg.gateway        	                    	*
 *  File Name           :  GatewayManager.java                     				*
 *  Author              :  Surendra Singh                                       *
 *******************************************************************************/
package com.nds.epg.gateway;

import com.nds.core.epg.gateway.GatewayManagerImpl;

public abstract class GatewayManager {
	/**
	 * Instance of GatewayManagerImpl class.
	 */
	private static GatewayManager _instance = null;

	/**
	 * This method creates an instance of the Gateway Manager.
	 * 
	 * @return An Instance of the Gateway Manager - subsequent calls to this
	 *         method will return the same instance
	 */
	public static GatewayManager getInstance() {
		if (_instance == null) {
			_instance = new GatewayManagerImpl();
		}
		return _instance;
	}

	/**
	 * Method to add Gateway Status Listener. Gives notification to registered
	 * listeners on Gateway status changes.Application needs to call below
	 * Method to connect to Media Gateway and shall wait for status notification
	 * before proceeding further.
	 * 
	 * @see com.nds.epg.system.SystemManager#connectToMediaGateway().
	 * 
	 * @param listener
	 *            {@link com.nds.epg.gateway.GatewayStatusListener}
	 * 
	 * @throws IllegalArgumentException
	 *             : if listener is null.
	 */
	public abstract void addGatewayStatusListener(GatewayStatusListener listener);

	/**
	 * Method to remove Gateway status Listener.
	 * 
	 * @see com.nds.epg.system.SystemManager#connectToMediaGateway().
	 * 
	 * @param listener
	 *            {@link com.nds.epg.gateway.GatewayStatusListener}
	 * 
	 * @throws IllegalArgumentException
	 *             : if listener is null.
	 */
	public abstract void removeGatewayStatusListener(
			GatewayStatusListener listener);
}