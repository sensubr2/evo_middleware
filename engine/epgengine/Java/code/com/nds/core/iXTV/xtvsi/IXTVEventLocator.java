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
 *  Task/Module Name    :  com.nds.core.iXTV.xtvsi									*
 *  File Name           :  iXTVEventLocator.java            						*
 *  Author              :                                         	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface for XTV Event locator         	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   satisha  $$Date:   Apr 27 2007 17:35:04  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.iXTV.xtvsi;

//[FEATURE_IXTV_START]//
import com.nds.core.si.event.IEventLocator;
import com.nds.core.util.InvalidLocatorException;
import com.nds.core.util.Locator;

/**
 * <p>
 * <code>IXTVEventLocator</code> provides an interface for the XTV Event
 * Locator.
 * </p>
 *
 * <p>
 * It provides methods for the application to get the xtv event locator id and
 * the event locator corresponding to the scheduler event.
 * </p>
 */
public interface IXTVEventLocator extends IEventLocator {

	/**
	 * Get the event id(xtv program id) of the xtv event.
	 *
	 * @return integer id of the event
	 */
	public int getXTVEventId();

	/**
	 * Get the event locator of the xtv event.
	 *
	 * @return Locator Object of the event.
	 *
	 * @throws InvalidLocatorException in case of error.
	 *             
	 */
	public Locator getEventLocator() throws InvalidLocatorException;

}
//[FEATURE_IXTV_END]//
