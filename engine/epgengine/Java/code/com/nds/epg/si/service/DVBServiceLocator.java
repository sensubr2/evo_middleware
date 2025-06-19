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
 *  Task/Module Name    :  com.nds.epg.si.service								*
 *  File Name           :  DVBServiceLocator.java             					*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   ruchid  $$Date:   Apr 30 2007 12:28:16  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.service;

import java.net.URL;

/**
 * <p>
 * <code>DVBServiceLocator</code> is the Locator interface to represent the
 * DVB Service.
 * </p>
 * 
 * <p>
 * Locator represents DVB Service and it consists of the Native DVB triplet.
 * i.e. Service ID, Transport Stream ID and Network ID.
 * </p>
 */
public interface DVBServiceLocator extends ServiceLocator {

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
	
	/**
	 * Converts DVB service Locator to DVB URL
	 * object.[i.e.:-"dvb://NetworkID.TSID.SRVID"]
	 * 
	 * @return DVB URL {@link java.net.URL}.
	 */
	public URL toURL();
	
}
