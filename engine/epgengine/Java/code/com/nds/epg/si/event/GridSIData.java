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
 *  File Name           :  GridSIData.java                   					*
 *  Author              :  Dipankar Dey                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Holds the single Grid data							*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 * 																				*
 * 																				*
 *  																			*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.si.event;

import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceLocator;

/**
 * This interface provides the single Grid information, which includes services
 * and list of events for each services. Object of this type can be retrive by
 * making call to sendSIQuery of SIManager
 * 
 * @see com.nds.epg.si.SIManager#sendSIQuery(SIQueryRequest)
 * 
 */
public interface GridSIData {

	/**
	 * 
	 * Method will return the array of Services which were filtered on service
	 * filter passed.
	 * 
	 * @return returns the dvb service Array created after applying the filter.
	 * 
	 * @see DVBService
	 */

	public Service[] getServiceArray();

	/**
	 * Method returns the event list from the service(located by service ) which
	 * was filtered on event filter.
	 * 
	 * @param dvbSvc is the service passed to get the event list.
	 * 
	 * @return an Event list from the service and after applying the filter.
	 *	
	 *	@throws InvalidLocatorException
	 *             thrown if Locator Object is invalid.
	 * @throws DataNotAvailableException
	 *             thrown if data is not accuired completly 

	 */

	public EventList getServiceEventList(Service dvbSvc)
			throws InvalidLocatorException, DataNotAvailableException;

	/**
	 * @deprecated replaced by {@link #getServiceEventList(Service dvbSvc)}
	 *             <p>
	 *             Since Epg Service list is used for the future
	 *             </p>
	 *             Method returns the event list from the service(located by
	 *             service locator) which was filtered on event filter.
	 * 
	 * @param svcLoc
	 *            is the locator of the service.
	 * @param filter
	 *            for the event list creation
	 * @return an Event list from the service and after applying the filter.
	 * @throws InvalidLocatorException
	 *             thrown if Locator Object is invalid.
	 * @throws InvalidEventFilterException
	 *             thrown if event filter is invalid
	 */
	public EventList getServiceEventList(ServiceLocator svcLoc)
			throws InvalidLocatorException, DataNotAvailableException;
}
