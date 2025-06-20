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
 *  Task/Module Name    :  com.nds.core.si										*
 *  File Name           :  com.nds.core.si.java            						*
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
package com.nds.core.si;

import com.nds.core.si.event.IEvent;
import com.nds.core.si.event.IEventLocator;
import com.nds.core.si.event.IEventNotFoundException;
import com.nds.core.si.internal.ISIManagerImpl;
import com.nds.core.si.service.IServiceLocator;
import com.nds.core.si.service.IServiceNotFoundException;
import com.nds.core.util.InvalidLocatorException;

public abstract class ISIManager {
	/**
	 * For services in BAT database.
	 */
	public static final int SOURCE_BROADCASTER = 2;

	/**
	 * Private static instance of the ISI manager.
	 */
	private static ISIManager _Instance = null;

	/**
	 * Method returns Singleton ISIManager handle for the ITV applications.
	 * 
	 * @return an Instance of the ISI Manager.
	 */
	public static ISIManager getInstance() {
		if (_Instance == null) {
			_Instance = new ISIManagerImpl();
		}
		return _Instance;
	}

	/**
	 * Method will return the {@link com.nds.core.si.service.IDVBServiceLocator}
	 * Object corresponding to the passed pseudo channel number from
	 * corresponding source database.
	 * 
	 * @param pseudoChannelNumber
	 *            Pseudo Channel number of the service.
	 * @param sourceType
	 *            Source database type. Supported values
	 *            {@link ISIManager#SOURCE_BROADCASTER}
	 * 
	 * @return returns IServiceLocator {@link com.nds.core.si.service.IServiceLocator} object
	 *         corresponding to this event.
	 * 
	 * @throws IllegalArgumentException
	 *             For invalid sourceType
	 * @throws IServiceNotFoundException
	 *             If Service is not found
	 */
	public abstract IServiceLocator getServiceLocator(int pseudoChannelNumber,
			int sourceType) throws IServiceNotFoundException;

	/**
	 * Method will return the {@link com.nds.core.si.event.IDVBEventLocator}
	 * Object corresponding to the passed event id and IServiceLocator
	 * {@link com.nds.core.si.service.IDVBServiceLocator}.
	 * 
	 * @param evtId
	 *            Event identifier.
	 * @param servLoc
	 *            Service Locator of type
	 *            {@link com.nds.core.si.service.IDVBServiceLocator}
	 * 
	 * @return returns IEventLocator  {@link com.nds.core.si.event.IEventLocator} object
	 *         corresponding to this event.
	 * 
	 * @throws IllegalArgumentException
	 *             if the servLoc is null
	 * @throws IEventNotFoundException
	 *             If event is not found
	 * @throws InvalidLocatorException
	 *             If the locator is other than
	 *             {@link com.nds.core.si.service.IDVBServiceLocator}
	 */
	public abstract IEventLocator getEventLocator(int evtId,
			IServiceLocator servLoc) throws IEventNotFoundException,
			InvalidLocatorException;

/**
	 * Method will return the IEvent Object corresponding to the passed event
	 * locator.
	 * 
	 * @param evtLoc
	 *            {@link com.nds.core.si.event.IDVBEventLocator} object corresponding to this event
	 * 
	 * @return returns IEvent object {@link com.nds.core.si.event.IEvent} corresponding to this event.
	 * 
	 * @throws IllegalArgumentException
	 *             if evtLoc is null
	 * @throws IEventNotFoundException
	 *             If Event not found
	 * @throws InvalidLocatorException
	 *             If the locator is other than {@link com.nds.core.si.event.IDVBEventLocator}
	 */
	public abstract IEvent getEvent(IEventLocator evtLoc)
			throws InvalidLocatorException, IEventNotFoundException;
}
//[FEATURE_IXTV_END]//