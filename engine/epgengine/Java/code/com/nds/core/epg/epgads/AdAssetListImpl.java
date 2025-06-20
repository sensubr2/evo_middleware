/********************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  DynamicLite                                           	*
 *  Task/Module Name    :  com.nds.core.epg.epgads									*
 *  File Name           :  AdAssetListImpl.java             				            *
 *  Author              :  Venkata G	                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface for getting ad asset list infromation			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:     $$Date:                                   $ 	*
 *                                                                             	*
 ********************************************************************************/

//[FEATURE_EPG_ADS_START]//
package com.nds.core.epg.epgads;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.epgads.AdAssetList;
import com.nds.epg.epgads.AdException;

/**
 * AdAssetList is the basic list interface for list of AdAsset objects
 * corresponding to a zone id
 */
 public class AdAssetListImpl extends ListIteratorImpl implements AdAssetList {
 
     public AdAssetListImpl(final int zoneId) throws AdException {
 		int ret = JNI.ERROR;
		int numOfAds = 0;
		
		numOfAds = natGetNumofAdAssets(zoneId);

		if(numOfAds > 0) {
			for(int i = 0; i < numOfAds; i++) {
				this.add(new AdAssetImpl());
			}

			ret = natGetAdAssetList(zoneId,this.getListObjectArray(), 0, numOfAds);
		}

		if (ret <= JNI.ERROR) {
	            throw new AdException(AdException.NO_AD_AVAILABLE);
		}
		else {
			this.setCurrentIndex(0);
		}
    }

	private static native int natGetNumofAdAssets(int zoneId);
	
	private static native int natGetAdAssetList(int zoneId,Object obj[], int startIndex,int numItems);

}
//[FEATURE_EPG_ADS_END]//

