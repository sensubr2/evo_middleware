/********************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  GirgitManager                                       	*
 *  Task/Module Name    :  com.nds.core.epg.girgitmanager						*
 *  File Name           :  LanguagePackCatalog.java           							*
 *  Author              :  Venkata G                                          	*
 *  Originated          :									                  	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     	$$Author:     	$$Date:    								$ 	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.core.epg.girgitmanager;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.appbase.JNI;

/**
 * LanguagePacks Catalog gives list of LanguagePack Info {@link com.nds.core.epg.girgitmanager.LanguagePackInfo} objects .
 */

public class LanguagePackCatalog extends ListIteratorImpl {

	LanguagePackCatalog(final int numOfLanguagePacks) throws GirgitException {

		int ret = JNI.ERROR;

		for(int i = 0; i < numOfLanguagePacks; i++) {
				this.add(new LanguagePackInfo());
		}

//[FEATURE_GIRGIT_MANAGER_START]//
		ret = natGetLanguagePackCatalog(this.getListObjectArray(), 0, numOfLanguagePacks);
//[FEATURE_GIRGIT_MANAGER_END]//

		if (ret <= JNI.ERROR) {
			throw new GirgitException();
		}
	}

	// implementation of native Event list methods.

//[FEATURE_GIRGIT_MANAGER_START]//
	private static native int natGetLanguagePackCatalog(
		Object obj[], int startIndex,int numItems);
//[FEATURE_GIRGIT_MANAGER_END]//

}

