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
 *  Task/Module Name    :  com.nds.core.xtvsi       							*
 *  File Name           :  HistoryInfoListImpl.java           					*
 *  Author              :  SHIV KEDIA                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with PPV Histoy Info from NVRAM   	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.xtvsi;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.HistoryInfoFilter;
import com.nds.epg.xtvsi.HistoryInfoList;

/**
 * <p>
 * <code>HistoryInfoListImpl</code> is the implementation class.
 * </p>
 * 
 * <p>
 * <code>HistoryInfoListImpl</code> will implements the
 * <code>HistoryInfoList</code> interface.
 * </p>
 */
public class HistoryInfoListImpl extends ListIteratorImpl implements
		HistoryInfoList {

	/**
	 * Constructor of the History Info list implementation.
	 * 
	 */
	public HistoryInfoListImpl() {
		/* Default Constructor */
	}

	/**
	 * 
	 * @param filter
	 * @throws InvalidParameterException
	 * @throws BookingException
	 */
	public HistoryInfoListImpl(final HistoryInfoFilter filter, final int sortType)
			throws BookingException, InvalidParameterException {

		/* Create the History Info Cache list. */
		int ret = natCreateHistoryInfoListCache((HistoryInfoFilterImpl) filter,
				sortType);
		if (ret > 0) {
			for (int i = 0; i < ret; i++) {
				try {
					this.add(new HistoryInfoImpl());
				} catch (Exception e1) {
					ret = JNI.ERROR;
					break;
				}
			}
			/* get the native data. */
			ret = natGetHistoryInfoList((HistoryInfoFilterImpl) filter,
					sortType, this.getListObjectArray(), 0, ret);
			try {
				this.setCurrentIndex(0);
			} catch (IndexOutOfBoundsException e2) {
				ret = JNI.ERROR;
			}
		}
		natDestoryHistoryInfoListCache((HistoryInfoFilterImpl) filter, sortType);

		if (ret <= JNI.ERROR) {
			throw new BookingException(BookingException.LIST_CREATION_FALIED);
		}
	}

	// implementation of native History Info list methods.
	private static native int natCreateHistoryInfoListCache(
			HistoryInfoFilterImpl filter, int sortType);

	private static native int natGetHistoryInfoList(
			HistoryInfoFilterImpl filter, int sortType, Object obj[],
			int startIndex, int numItems);

	private static native int natDestoryHistoryInfoListCache(
			HistoryInfoFilterImpl filter, int sortType);
}
