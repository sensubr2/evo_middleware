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
 *  Task/Module Name    :  com.nds.core.epg.system.hd  				
 *  File Name           :  HDVideoModeListImpl.java           					*
 *  Author              :  Aditya A 	                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with HD VideoMode List           	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   adityaa  $$Date:   Jun 05 2007 17:03:14  $ 	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_HDSUPPORT_START]//
package com.nds.core.epg.system.hd;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.hd.HDException;
import com.nds.epg.system.hd.HDResInfoList;

/**
 * <p>
 * <code>HDResInfoListImpl</code> is the implementation class.
 * </p>
 * 
 * <p>
 * <code>HDResInfoListImpl</code> will implements the
 * <code>HDResInfoList</code> interface.
 * </p>
 */
public class HDResInfoListImpl extends ListIteratorImpl implements
		HDResInfoList {

	public HDResInfoListImpl(final byte portType) throws HDException {
		final int HD_EDID_BLOCK_READ_ERROR = 2;
		int ret = natGetNumSupportedVideoMode(portType);

		if (ret > JNI.OK) {
			for (int i = 0; i < ret; i++) {
				add(new HDResInfoImpl());
			}

			ret = natGetSupportedResolutions(portType, this
					.getListObjectArray(), ret);
		}

		if (ret == JNI.ERROR) {
			throw new HDException(HDException.LIST_CREATION_FAILED);
		} else if (ret == HD_EDID_BLOCK_READ_ERROR) {
			throw new HDException(HDException.HD_EDID_BLOCK_READ_ERROR);
		}

		try {
			this.setCurrentIndex(0);
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new HDException(HDException.LIST_CREATION_FAILED);
		}
	}

	public HDResInfoListImpl(final HDResInfoList list) throws HDException {
		super();
		for (int i = 0; i < list.size(); i++) {
			addElement(list.elementAt(i));
		}
		try {
			setCurrentIndex(0);
		} catch (IndexOutOfBoundsException e) {
			throw new HDException(HDException.LIST_CREATION_FAILED);
		}
	}

	public Object[] getElementData() {
		return getListObjectArray();
	}

	private  static native int natGetSupportedResolutions(
			byte port, Object[] supportedVideoMode, int length);

	private static  native int natGetNumSupportedVideoMode(byte port);
}
//[FEATURE_HDSUPPORT_END]//

