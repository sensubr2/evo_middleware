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
 *  Task/Module Name    :  com.nds.core.epg.si.event							*
 *  File Name           :  GridSIDataImpl.java                   				*
 *  Author              :  Dipankar Dey                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Implementer of GridSIData    						*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 * 																				*
 * 																				*
 *  																			*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.si.event;

import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.GridSIData;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceLocator;

/**
 * This class provides the implementation for the interface of GridSIData.
 * 
 */
public class GridSIDataImpl implements GridSIData {

	private GridSIDataListImpl list = null;

	public GridSIDataImpl(final int queryHandle) throws DataNotAvailableException {
		this.list = new GridSIDataListImpl(queryHandle);
	}

	public Service[] getServiceArray() {
		return this.list.getServiceArray();
	}

	public EventList getServiceEventList(final Service dvbSvc)
			throws InvalidLocatorException, DataNotAvailableException {
		return this.list.getEventList(dvbSvc.getServiceLocator());
	}

	public EventList getServiceEventList(final ServiceLocator svcLoc)
			throws InvalidLocatorException, DataNotAvailableException {
		return this.list.getEventList(svcLoc);
	}
}
