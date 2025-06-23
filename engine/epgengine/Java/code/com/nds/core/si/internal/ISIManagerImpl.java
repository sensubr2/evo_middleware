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
 *  Task/Module Name    :  com.nds.core.si.internal								*
 *  File Name           :  ISIManagerImpl.java            						*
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
package com.nds.core.si.internal;



import com.nds.core.si.event.IEvent;
import com.nds.core.si.event.IEventLocator;
import com.nds.core.si.event.IEventNotFoundException;
import com.nds.core.si.event.internal.IDVBEventImpl;
import com.nds.core.si.event.internal.IDVBEventLocatorImpl;
import com.nds.core.si.ISIManager;
import com.nds.core.si.service.IServiceLocator;
import com.nds.core.si.service.IServiceNotFoundException;
import com.nds.core.si.service.internal.IDVBServiceLocatorImpl;
import com.nds.core.util.InvalidLocatorException;
import com.nds.core.util.Locator;
import com.nds.core.util.internal.IJNI;

public class ISIManagerImpl extends ISIManager {
	public IServiceLocator getServiceLocator(final int pseudoChNum, final  int srcType)
			throws IServiceNotFoundException {
		if (srcType != ISIManager.SOURCE_BROADCASTER) {
			throw new IllegalArgumentException();
		}
		final IDVBServiceLocatorImpl dvbServLoc = new IDVBServiceLocatorImpl();
		final int ret = natGetServLoc(pseudoChNum, srcType, dvbServLoc);
		if (ret == IJNI.OK) {
			return dvbServLoc;
		} else {
			throw new IServiceNotFoundException(ret);
		}
	}

	public IEventLocator getEventLocator(final int evtId, final IServiceLocator servLoc)
			throws InvalidLocatorException {
		if (servLoc == null) {
			throw new IllegalArgumentException();
		}
		if (servLoc.getType() != Locator.LOCATOR_TYPE_DVB_SERVICE) {
			throw new InvalidLocatorException(0);
		}
		 
		final IDVBServiceLocatorImpl dvbServLoc = (IDVBServiceLocatorImpl)servLoc;
		return new IDVBEventLocatorImpl(Locator.LOCATOR_TYPE_DVB_EVENT, evtId,
				dvbServLoc.getServiceId(), dvbServLoc.getTransportStreamId(),
				dvbServLoc.getOriginalNetworkId());
	}

	public IEvent getEvent(final IEventLocator evtLoc)
			throws InvalidLocatorException, IEventNotFoundException {
	return new IDVBEventImpl(evtLoc);
	}

	private static native int natGetServLoc(int chNum, int srcType,
			IDVBServiceLocatorImpl dvbServLoc);
}
//[FEATURE_IXTV_END]//
