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
 *  Task/Module Name    :  com.nds.core.epg.xtvsi.rcm							*
 *  File Name           :  XtvConflictEventListImpl.java	               		*
 *  Author              :  Satish Ambati                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various XTVSI module         	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0.1.0  $$Author:   satisha  $$Date:   Apr 13 2007 19:33:22  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.xtvsi.rcm;

import com.nds.core.epg.xtvsi.XTVEventListImpl;
import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.xtvsi.rcm.ConflictException;

public class ConflictEventListImpl extends XTVEventListImpl {

	public ConflictEventListImpl() {
		/* Default Constructor */
	}

	public ConflictEventListImpl(final int conflictIdentifier, final int sessionHandle,
			final int queryType) throws ConflictException {

		// Create the conflict event Cache list.
		int ret = natCreateConflictEventListCache(conflictIdentifier,
				sessionHandle, queryType);

		if (ret > 0) {
			for (int i = 0; i < ret; i++) {
				try {
					this.add(new XTVEventLocatorImpl());
				} catch (Exception e) {
					ret = JNI.ERROR;
				}
			}
			// get the native data.
			ret = natGetConflictEventList(conflictIdentifier, sessionHandle,
					queryType, this.getListObjectArray(), 0, ret);
			try {
				this.setCurrentIndex(0);
			} catch (IndexOutOfBoundsException e) {
				ret = JNI.ERROR;
			}
		}

		natDestoryConflictEventListCache(conflictIdentifier, sessionHandle,
				queryType);

		if (ret < 0) {
			throw new ConflictException(ConflictException.LIST_CREATION_FALIED);
		}

	}

	private static  native int natCreateConflictEventListCache(
			int conflictIdentifier, int sessionHandle, int queryType);

	private static  native int natGetConflictEventList(
			int conflictIdentifier, int sessionHandle, int queryType,
			Object obj[], int startIndex, int numItems);

	private static  native int natDestoryConflictEventListCache(
			int conflictIdentifier, int sessionHandle, int queryType);
}
