//[FEATURE_IXTV_START]//
/* ******************************************************************************
 *           Copyright (c) 2014       : CISCO 						           	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.si.service								*
 *  File Name           :  IDVBServiceLocator.java            						*
 *  Author              :  Sunil h                                     			*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.si.service;

/**
 * <p>
 * <code>IDVBServiceLocator</code> is the Locator interface to represent the
 * DVB Service.
 * </p>
 * 
 * <p>
 * Locator represents DVB Service and it consists of the Native DVB triplet.
 * i.e. Service ID, Transport Stream ID and Network ID.
 * </p>
 */
public interface IDVBServiceLocator extends IServiceLocator {
	/**
	 * Get the service id of this DVB service Locator.
	 * 
	 * @return service id of the DVB service Locator.
	 */
	public int getServiceId();

	/**
	 * Get the transport stream id of this DVB service Locator.
	 * 
	 * @return transport stream id of the DVB service Locator
	 */
	public int getTransportStreamId();

	/**
	 * Get the Original network id of this DVB service Locator.
	 * 
	 * @return Original network id of the DVB service Locator
	 */
	public int getOriginalNetworkId();
}
//[FEATURE_IXTV_END]//