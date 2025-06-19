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
 *  File Name           :  GridSIDataListImpl.java                   			*
 *  Author              :  Dipankar Dey                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Data Structure for Grid		    					*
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


import com.nds.core.epg.si.service.DVBServiceImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceLocator;


/**
 * This class is internal to VM. It has the data structure to accomodate single
 * Grid and fills the data structure from Native. Latter this Object is used to
 * get the service and event information for each cell in the Grid.
 */
public class GridSIDataListImpl {
	private GridEntry[] gridEntry = null;

	public GridSIDataListImpl(final int queryHandle) throws DataNotAvailableException {
		int status = JNI.ERROR;
		final int ret[] = natCreateGridSIDataListCache(queryHandle);

		if (null != ret && ret.length > 0) {
			gridEntry = new GridEntry[ret.length];
			for (int i = 0; i < gridEntry.length; i++) {
				gridEntry[i] = new GridEntry(new DVBServiceImpl(),
						new DVBEventListImpl(ret[i]));
			}
			status = natFillGridSIDataListCache(queryHandle, gridEntry);
		}
		natDestroyGridSIDataListCache(queryHandle);
		if (status == JNI.ERROR) {
			throw new DataNotAvailableException(0,
			"Unable to retrive GRID information");
		}
	}

	public Service[] getServiceArray() {
		Service svcList[] = new DVBServiceImpl[gridEntry.length];
		for (int i = 0; i < gridEntry.length; i++) {
			try {
				svcList[i] = gridEntry[i].svc;
			} catch (Exception e) {
				e.printStackTrace();
			}
		}
		return svcList;
	}

	public EventList getEventList(final ServiceLocator svcLoc)
	throws InvalidLocatorException, DataNotAvailableException {
		EventList evtList = null;

		for (int i = 0; i < this.gridEntry.length; i++) {
			if (null != (evtList = this.gridEntry[i].get(svcLoc))) {
				((DVBEventListImpl)evtList).setService(this.gridEntry[i].svc);
				return evtList;
			}
		}
		throw new DataNotAvailableException(0, "Event list not found");
	}

	private native int[] natCreateGridSIDataListCache(int queryHandle);

	private native int natFillGridSIDataListCache(int queryHandle,
			Object[] gridEntry);

	private native int natDestroyGridSIDataListCache(int queryHandle);
}
