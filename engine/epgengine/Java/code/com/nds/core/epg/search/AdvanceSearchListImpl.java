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
 *  Task/Module Name    :  com.nds.epg.search									*
 *  File Name           :  AdvancesearchListImpl.java          						*
 *  Author              :  Mohan T					                            *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to get list of advance search results         	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

//[FEATURE_ADVANCE_SEARCH_START]//

package com.nds.core.epg.search;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.core.epg.si.event.DVBEventImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.search.AdvanceSearchList;
import com.nds.epg.search.SearchException;

public class AdvanceSearchListImpl extends ListIteratorImpl implements
		AdvanceSearchList {

	/**
	 * Constructor. Creates the advance search result list.
	 * 
	 * @param offset
	 */

	public AdvanceSearchListImpl(final int offset) throws SearchException {
		int ret = JNI.ERROR;
		int size = 0;

		size = natCreateAdvanceSearchResListCache(offset);
		if (size <= 0) {
			throw new SearchException(
					SearchException.RESULT_LIST_CREATION_FAILED,
					"List creation exception");
		}

		for (int i = 0; i < size; i++) {
			// the search result will be given as DVBEvent to the EPG
			this.add(new DVBEventImpl());
		}
		ret = natGetAdvanceSearchResList(this.getListObjectArray(), size);
		if (ret <= JNI.ERROR) {
			throw new SearchException(
					SearchException.RESULT_LIST_CREATION_FAILED,
					"failed to get search results ");
		}
		this.setCurrentIndex(0);

	}

	private static native int natCreateAdvanceSearchResListCache(int offset);

	private static native int natGetAdvanceSearchResList(Object list[], int size);

}
//[FEATURE_ADVANCE_SEARCH_END]//

