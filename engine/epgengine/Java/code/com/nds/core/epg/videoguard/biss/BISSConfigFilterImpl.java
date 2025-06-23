/*******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.core.epg.biss										*
 *  File Name           :  BISSConfigFilterImpl.java      						*
 *  Author              :  Roshini Hegde            							*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Deals with BISS Filters          		          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   roshinih  $$Date:  Feb 25      15:28:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_BISS_START]//
package com.nds.core.epg.videoguard.biss;

import com.nds.epg.videoguard.biss.BISSConfig;
import com.nds.epg.videoguard.biss.BISSConfigFilter;

/*
 * Class Deals with BISS Filters. As of now, Biss filters is applied based on
 * Biss Key Type.
 */
public class BISSConfigFilterImpl extends BISSConfigFilter {

	private int bissKeyTypeMask = BISSConfig.BISS_KEY_TYPE_BROADCASTED;

	public void setBissKeyTypeMask(final int keyTypeMask) {
		if ((keyTypeMask < BISSConfig.BISS_KEY_TYPE_BROADCASTED)
				|| (keyTypeMask > (BISSConfig.BISS_KEY_TYPE_BROADCASTED | BISSConfig.BISS_KEY_TYPE_USER_EDITED))) {
			throw new IllegalArgumentException();
		}
		this.bissKeyTypeMask = keyTypeMask;
	}

	public int getBissKeyTypeMask() {
		return this.bissKeyTypeMask;
	}
}
//[FEATURE_BISS_END]//

