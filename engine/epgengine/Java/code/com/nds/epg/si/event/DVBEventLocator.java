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
 *  File Name           :  DVBEventLocator.java            						*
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
 *  $Revision:   1.3  $$Author:   ruchid  $$Date:   May 03 2007 17:02:02  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.event;

import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.service.ServiceLocator;

/**
 * <p>
 * <code>DVBEventLocator</code> provides an interface for the DVB Event
 * Locator.
 * </p>
 * 
 * <p>
 * It provides methods for the application to get the event locator id and the
 * service locator of the event.
 * </p>
 */
public interface DVBEventLocator extends EventLocator {

	/**
	 * Get the event id of the event.
	 * 
	 * @return event id 
	 */
	public int getEventId();

	/**
	 * Get the service locator of the event.
	 * 
	 * @return service locator Object of the event
	 */
	public ServiceLocator getServiceLocator() throws InvalidLocatorException;
}
