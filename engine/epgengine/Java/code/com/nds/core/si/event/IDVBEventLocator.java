//[FEATURE_IXTV_START]//
/* ******************************************************************************
 *           Copyright (c) 2014      : CISCO					            	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  NDS Core EPG Engine                                               	*
 *  Task/Module Name    :  com.nds.core.si.event								*
 *  File Name           :  IDVBEventLocator.java              					*
 *  Author              :  Sunil H                                      	*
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
package com.nds.core.si.event;

import com.nds.core.si.service.IServiceLocator;
import com.nds.core.util.InvalidLocatorException;


/**
 * <p>
 * <code>IDVBEventLocator</code> provides an interface for the DVB Event
 * Locator.
 * </p>
 * 
 * <p>
 * It provides methods for the application to get the event locator id and the
 * service locator of the event.
 * </p>
 */
public interface IDVBEventLocator extends IEventLocator {
	/**
	 * Get the event id of the event.
	 * 
	 * @return event id
	 */
	public int getEventId();

	/**
	 * Get the service locator of the event.
	 * 
	 * @return service locator Object {@link com.nds.core.si.service.IDVBServiceLocator} of the event
	 */
	public IServiceLocator getServiceLocator() throws InvalidLocatorException;
}
//[FEATURE_IXTV_END]//
