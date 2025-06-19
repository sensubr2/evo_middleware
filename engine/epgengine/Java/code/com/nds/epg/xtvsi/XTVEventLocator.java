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
 *  File Name           :  XTVEventLocator.java            						*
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
 *  $Revision:   1.1  $$Author:   satisha  $$Date:   Apr 27 2007 17:35:04  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.EventLocator;

/**
 * <p>
 * <code>XTVEventLocator</code> provides an interface for the XTV Event
 * Locator.
 * </p>
 * 
 * <p>
 * It provides methods for the application to get the xtv event locator id and
 * the event locator corresponding to the scheduler event.
 * </p>
 */
public interface XTVEventLocator extends EventLocator {

	/**
	 * Get the event id(xtv program id) of the xtv event.
	 * 
	 * @return integer id of the event
	 */
	public int getXTVEventId();

	/**
	 * Get the DVB/IP event locator of the xtv event.
	 * 
	 * @return Locator Object of the dvb event.
	 * 
	 * @throws InvalidLocatorException
	 *             IF LOCATOR is not LOCATOR_TYPE_XTV_EVENT
	 */
	public Locator getEventLocator() throws InvalidLocatorException;

	/**
	 * Get the dvb service locator of the xtv event.
	 * 
	 * @return Locator Object of the dvb event.
	 * 
	 * @throws InvalidLocatorException
	 *             if Locator is not LOCATOR_TYPE_XTV_EVENT
	 */
	public Locator getServiceLocator() throws InvalidLocatorException;
}
