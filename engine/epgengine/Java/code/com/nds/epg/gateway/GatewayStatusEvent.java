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
 *  File Name           :  GatewayStatusEvent.java                        		*
 *  Author              :  Surendra Singh                                       *
 *******************************************************************************/
package com.nds.epg.gateway;

/**
 * <p>
 * <code>GatewayStatusEvent</code> Interface gives the information about Gateway
 * status change.
 * </p>
 */
public interface GatewayStatusEvent {
	/**
	 * Constant for Gateway Not Available Status.
	 */
	public static final int STATUS_NOT_AVAILABLE = 1;

	/**
	 * Constant for Gateway Available Status.
	 */
	public static final int STATUS_AVAILABLE = 2;

	/**
	 * Constant for Gateway Not Available due to Reason Service List time out.
	 */
	public static final int REASON_SERVICE_LIST_TIME_OUT = 1;

	/**
	 * Method to get Gateway Status.
	 * 
	 * @see {@link com.nds.epg.gateway.GatewayStatusListener}
	 * 
	 * @return status
	 *         {@link com.nds.epg.gateway.GatewayStatusEvent#STATUS_NOT_AVAILABLE}
	 *         {@link com.nds.epg.gateway.GatewayStatusEvent#STATUS_AVAILABLE}
	 */
	public int getStatus();

	/**
	 * Method to get Gateway not available Reason. This method shall be called
	 * if status is STATUS_NOT_AVAILABLE
	 * {@link com.nds.epg.gateway.GatewayStatusEvent#STATUS_NOT_AVAILABLE}
	 * 
	 * @see com.nds.epg.gateway.GatewayStatusListener
	 * 
	 * @return status
	 *         {@link com.nds.epg.gateway.GatewayStatusEvent#REASON_SERVICE_LIST_TIME_OUT}
	 */
	public int getReason();
}
