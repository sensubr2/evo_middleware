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
 *  Task/Module Name    :  com.nds.core.epg.si.service							*
 *  File Name           :  ServiceListImpl.java    								*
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
 *  $Revision:   1.6  $$Author:   sujaln  $$Date:   Jan 09 2007 15:10:24  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.si.service;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;

/**
 * <p>
 * <code>ServiceListImpl</code> is the implementation class.
 * </p>
 * 
 * <p>
 * <code>ServiceListImpl</code> will implements the <code>ServiceList</code>
 * interface.
 * </p>
 */
public class ServiceListImpl extends ListIteratorImpl implements ServiceList {

	/**
	 * @see ServiceList <code>ServiceList</code> for more information.
	 */
	public int findService(final ServiceLocator svcLoc)
			throws InvalidLocatorException, ServiceNotFoundException {
		int i = 0;
		final int sz = super.size();
		boolean found = false;
		ServiceLocator indexedSvcloc = null;
		try {
			while (i < sz) {
				indexedSvcloc = (ServiceLocator) (super.elementAt(i));
				found = indexedSvcloc.compareLocator(svcLoc);
				if (found == true) {
					break;
				}
				i++;
			}
		} catch (IndexOutOfBoundsException e) {
			throw new ServiceNotFoundException(0, "Service not found exception");
		}

		if (found == false) {
			throw new ServiceNotFoundException(0, "Service not found exception");
		}
		return i;
	}

	/**
	 * @see ServiceList <code>ServiceList</code> for more information.
	 */
	public int findService(final int channelNumber) throws ServiceNotFoundException {
		int index = -1;
		ServiceLocator svcLoc = null;
		try {
			svcLoc = (ServiceLocator) (SIManager.getInstance()
					.getServiceLocator(channelNumber));
			index = this.findService(svcLoc);
		} catch (InvalidParameterException e) {
			throw new ServiceNotFoundException(0, "Service not found");
		} catch (InvalidLocatorException e) {
			throw new ServiceNotFoundException(0, "Service not found");
		}

		return index;
	}

	/**
	 * @see ServiceList <code>ServiceList</code> for more information.
	 */
	public ServiceLocator getServiceLocatorAt(final int index)
			throws IndexOutOfBoundsException, InvalidParameterException  {
		return ((ServiceLocator) (super.elementAt(index)));
	}

}
