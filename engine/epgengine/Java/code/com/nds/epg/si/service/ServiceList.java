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
 *  File Name           :  ServiceList.java    									*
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
 *  $Revision:   1.5  $$Author:   ruchid  $$Date:   Apr 30 2007 12:28:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.service;

import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.ListIterator;

/**
 * <p>
 * <code>ServiceList</code> is the basic list interface for list of services
 * retrieved from the SI database.
 * </p>
 * 
 * <p>
 * <code>ServiceList</code> is extended by the <code>DVBServiceList</code>
 * that is specific to the DVB Services.
 * </p>
 */
public interface ServiceList extends ListIterator {
	/**
	 * Method is used to get the index of the specified service (locator) in the
	 * list.
	 * 
	 * @param svcLoc
	 *            ServiceLocator to be searched in the list.
	 * @return the index of the element found on the locator search.
	 * @throws InvalidLocatorException
	 *             if the ServiceLocator passed is invalid
	 * @throws ServiceNotFoundException
	 *             if the Service with the given Locator is not found
	 */
	public int findService(ServiceLocator svcLoc)
			throws InvalidLocatorException, ServiceNotFoundException;

	/**
	 * Method is used to get the index of the specified service (channel number)
	 * in the list.
	 * 
	 * @param channelNumber
	 *            channel number which will be searched in the list.
	 * @return the index of the element found on the search.
	 * @throws ServiceNotFoundException
	 *             if the service is not found in the service list
	 */
	public int findService(int channelNumber) throws ServiceNotFoundException;

	/**
	 * Method is used to get the <code>ServiceLocator</code> from the index
	 * passed.
	 * 
	 * @param index
	 *            index of the search object in the list.
	 * @return ServiceLocator retrieved for the given index from the current
	 *         iterator.
	 * @throws IndexOutOfBoundsException
	 *             if the index passed is out of bounds.
	 */
	public ServiceLocator getServiceLocatorAt(int index)
			throws IndexOutOfBoundsException, InvalidParameterException;

}
