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

import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.core.epg.si.service.DVBServiceImpl;

class GridEntry {
	private Object[] evtObject;

	public DVBEventListImpl evtList;
	
	public DVBServiceImpl svc;
	
	GridEntry(final DVBServiceImpl svc, final DVBEventListImpl evtList) {
		this.svc = svc;
		this.evtList = evtList;
		this.evtObject = evtList.getListObjectArray();
	}

	EventList get(final ServiceLocator key) throws InvalidLocatorException {
		return key.equal(this.svc.getServiceLocator())?evtList:null;
	}	
}
