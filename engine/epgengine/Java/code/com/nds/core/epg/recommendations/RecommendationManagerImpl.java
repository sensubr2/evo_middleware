/* ******************************************************************************
 *           Copyright (c) 2019       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  Recommendations                                      *
 *  Task/Module Name    :  com.nds.epg.recommendations                          *
 *  File Name           :  RecommendationManagerImpl.java                       *
 *  Author              : Smitha B S                                            *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with one way recommendation        *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *                                                                              *
 ****************************************************************************** */

//[FEATURE_ONEWAY_RECOMMENDATIONS_START]//
package com.nds.core.epg.recommendations;

import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.recommendations.RecommendationManager;
import com.nds.epg.recommendations.SwimlaneList;
import com.nds.core.epg.recommendations.SwimlaneListImpl;
import com.nds.epg.recommendations.RecommendationException;

/**
 * <p>
 * <code>RecommendationManager</code> is the singleton class for managing the EPG
 * recommendations.
 * </p>
 *
 * <p>
 * <code>RecommendationManager</code> will provide the functionality to access the recommendation
 * and promotions data to be displayed.
 * <p>
  * <p>
 * The recommendations are curated as rows with similar content recommendations/ promotions 
 * in a single row with posters tiled horizontally is called Swimlanes.
 * <p>
 */
public class RecommendationManagerImpl extends RecommendationManager
{
    /**
     * This method returns list of possible Swimlanes with recommendation data.
     * Method returns the Swimlane List objects, which contains the list of swimlane
     * items which represent the rows of data.
     *
     * @return SwimlaneList
     *                  List of recommendation data and information. 
     * @throws RecommendationException
     *                  thrown if we are not able to recommendation List.
     */
    public SwimlaneList getSwimlaneList() throws RecommendationException {
        
        final SwimlaneList swimlaneList = new SwimlaneListImpl();

        return swimlaneList;
    }

	public byte[] getMostViewedGenres(int filterGenreValue, int numItems) throws RecommendationException {
		return getMostViewedGenres(filterGenreValue, numItems, true);
	}

	public byte[] getMostViewedGenres(int filterGenreValue, int numItems, boolean includeFilterGenreValue)
			throws RecommendationException {
		byte[] mvgGenreInfo = null;
		if (numItems > 0) {
			mvgGenreInfo = natGetMostViewedGenres(filterGenreValue, numItems, includeFilterGenreValue);
		}
		if (mvgGenreInfo == null) {
			throw new RecommendationException(RecommendationException.NO_INFO_AVAILABLE);
		}
		return mvgGenreInfo;
	}

	/* native function to Get retrieve Most viewed genres */
	private static native byte[] natGetMostViewedGenres(int filterGenreValue, int numItems,
			boolean includeFilterGenreValue);

}
//[FEATURE_ONEWAY_RECOMMENDATIONS_END]//

