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
 *  Task/Module Name    :  com.nds.core.epg.si.event   							*
 *  File Name           :  DVBEventRepeatInfoListImpl.java           					*
 *  Author              :  Saravanaa                                       		*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with re-telecast details for		* 
 *  						DVB events   										*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification DVBEventRepeatInfo)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_EVENT_REPEAT_INFO_START]//
package com.nds.core.epg.si.event;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.si.event.DVBEventRepeatInfoList;
import com.nds.epg.si.event.EventLocator;

/**
 * <p>
 * <code>DVBEventRepeatInfoListImpl</code> is the implementation class.
 * </p>
 * 
 * <p>
 * <code>DVBEventRepeatInfoListImpl</code> will implements the
 * <code>DVBEventRepeatInfoList</code> interface.
 * </p>
 */
public class DVBEventRepeatInfoListImpl extends ListIteratorImpl implements
		DVBEventRepeatInfoList {

	/**
	 * Constructor of the DVBEventRepeat Info list implementation.
	 * 
	 */
	public DVBEventRepeatInfoListImpl() {
		/* Default Constructor */
	}

	/**
	 * @throws InvalidLocatorException
	 */
	public DVBEventRepeatInfoListImpl(final EventLocator evtLoc)
			throws InvalidLocatorException {

		/* Create the DVBEventRepeat Info Cache list. */
		int ret = natCreateDVBEventRepeatInfoListCache(evtLoc);
		if (ret > 0) {
			for (int i = 0; i < ret; i++) {
				try {
					this.add(new DVBEventRepeatInfoImpl());
				} catch (Exception e1) {
					ret = JNI.ERROR;
					break;
				}
			}
			/* get the native data. */
			ret = natGetDVBEventRepeatInfoList(evtLoc,
					this.getListObjectArray(), 0, ret);
			try {
				this.setCurrentIndex(0);
			} catch (IndexOutOfBoundsException e2) {
				ret = JNI.ERROR;
			}
		}

		if (ret <= JNI.ERROR) {
			throw new InvalidLocatorException(0, "List creation exception");
		}
	}

	// implementation of native DVBEventRepeat Info list methods.
	private static native int natCreateDVBEventRepeatInfoListCache(
			EventLocator evtLoc);

	private static native int natGetDVBEventRepeatInfoList(EventLocator evtLoc,
			Object[] listObjectArray, int i, int ret);

}
//[FEATURE_EVENT_REPEAT_INFO_END]//

