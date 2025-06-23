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
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.biss										*
 *  File Name           :  BISSConfigFilter      								*
 *  Author              :  Roshini Hegde										*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with BISS filters		          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard.biss;

import com.nds.core.FeatureNotSupportedException;
//[FEATURE_BISS_START]//
import com.nds.core.epg.videoguard.biss.BISSConfigFilterImpl;
//[FEATURE_BISS_END]//

/**
 * <code>BISSConfigFilter</code> class allows you to configure the Biss Filter
 * while querying for BissConfig Objects.
 */
public abstract class BISSConfigFilter {

	/**
	 * Gets the <code>BISSConfigFilter</code> Filter object.
	 *
	 * @return BISSConfigFilter object
	 */
	public static BISSConfigFilter createInstance() {
		//[FEATURE_BISS_START]//
				if (FeatureNotSupportedException.featureEnabled) {
					return new BISSConfigFilterImpl();
				} else
		//[FEATURE_BISS_END]//
				{
					throw new FeatureNotSupportedException(
							FeatureNotSupportedException.FEATURE_BISS);
				}
	}

	/**
	 * Method sets the BissKey type Mask. EPG can set the BISS key type as a filter
	 * while querying for the BISSConfig Objects.
	 *
	 * @param keyTypeMask
	 * {@link BISSConfig#BISS_KEY_TYPE_BROADCASTED},
	 * {@link BISSConfig#BISS_KEY_TYPE_USER_EDITED}
	 *
	 * @throws IllegalArgumentException
	 * 		If Invalid Biss Keytype mask is set.
	 */
	public abstract void setBissKeyTypeMask(final int keyTypeMask);

	/**
	 * Method gets the BissKey type Mask which was set by EPG.
	 *
	 * @return Keytype Mask.
	 * {@link BISSConfig#BISS_KEY_TYPE_BROADCASTED},
	 * {@link BISSConfig#BISS_KEY_TYPE_USER_EDITED}
	 */
	public abstract int getBissKeyTypeMask();
}