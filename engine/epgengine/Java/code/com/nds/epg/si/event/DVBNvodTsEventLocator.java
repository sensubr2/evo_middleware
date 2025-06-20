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
 *  Task/Module Name    :  com.nds.epg.si.event									*
 *  File Name           :  DVBNvodTsEventLocator.java      						*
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
 *  $Revision:   1.2  $$Author:   raghug  $$Date:   Apr 26 2006 18:35:38  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.event;

import com.nds.epg.appbase.InvalidLocatorException;

/**
 * <p>
 * <code>DVBNvodTsEventLocator</code> provides an interface to the DVB NVOD
 * Time shifted event locator.
 * </p>
 * 
 */
public interface DVBNvodTsEventLocator extends DVBEventLocator {

	/**
	 * Get the DVB Reference Event Locator of this DVB Nvod Time Shifted event.
	 * 
	 * @return An EventLocator Object that holds the DVB NVOD time shifted event
	 */
	public EventLocator getNvodRefEventLocator() throws InvalidLocatorException;
}
